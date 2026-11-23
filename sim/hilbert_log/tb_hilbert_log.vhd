-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- tb_hilbert_log - cocotb harness for the post-DAS chain.
--
--          hilbert_linebuf -> (bank rotation) -> hilbert_fir -> envelope
--          -> log2_lut
--
-- One instance of the real chain plus four probes, so a failure can be
-- attributed to a stage instead of only to the stream:
--
--   u_linebuf / u_fir / u_env / u_log   the chain, every boundary exposed
--   u_d_fir                             din/valid driven by cocotb
--   u_d_env                             i/q/valid driven by cocotb
--   u_d_log                             mag/valid, raw 18-bit reference
--   u_compat_log                        default generics (16-bit UQ4.12 ref)
--
-- The bank rotation is the Phase-1 sequencer's job in silicon: after the write
-- of row r, bank (r-j) mod 16 holds x[r-j] and `bypass` holds x[r], so
--   din(j) = x[n+7-j]  with r = n+7, din(0) = bypass, din(14) = x[n-7].
-- rot_row is r mod 16, presented one cycle after the write (like rd_col).
--
-- All buses are std_logic_vector here; cocotb converts, and the signed
-- interpretation stays in the test. This keeps the harness independent of how
-- a simulator flattens a VHDL array record.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity tb_hilbert_log is
    port (
        clk   : in std_logic;
        rst_n : in std_logic;

        -------------------------------------------------------------------
        -- Line-buffer write port and read address.
        -------------------------------------------------------------------
        wr_en       : in  std_logic;
        wr_row      : in  std_logic_vector(3 downto 0);
        wr_col      : in  std_logic_vector(7 downto 0);
        wr_data     : in  std_logic_vector(31 downto 0);
        rd_col      : in  std_logic_vector(7 downto 0);
        rot_row     : in  std_logic_vector(3 downto 0);
        chain_valid : in  std_logic;

        rd_flat : out std_logic_vector(C_HILB_ROWS*32-1 downto 0);
        bypass  : out std_logic_vector(31 downto 0);

        -------------------------------------------------------------------
        -- Controls.
        -------------------------------------------------------------------
        gain_shift : in std_logic_vector(4 downto 0);
        ref_peak   : in std_logic_vector(17 downto 0);   -- raw Q0, 18-bit
        ref16      : in std_logic_vector(15 downto 0);   -- compat UQ4.12
        debug_x2   : in std_logic;

        -------------------------------------------------------------------
        -- Chain taps.
        -------------------------------------------------------------------
        fir_i     : out std_logic_vector(31 downto 0);
        fir_q     : out std_logic_vector(31 downto 0);
        fir_valid : out std_logic;

        env_mag   : out std_logic_vector(C_ENV_MAG_BITS-1 downto 0);
        env_valid : out std_logic;

        pix_code  : out std_logic_vector(C_PIXEL_BITS-1 downto 0);
        pix_valid : out std_logic;

        -------------------------------------------------------------------
        -- Direct probes.
        -------------------------------------------------------------------
        d_din          : in  std_logic_vector(C_HILB_ROWS*32-1 downto 0);
        d_fir_valid_in : in  std_logic;
        d_fir_i        : out std_logic_vector(31 downto 0);
        d_fir_q        : out std_logic_vector(31 downto 0);
        d_fir_valid    : out std_logic;

        d_env_i        : in  std_logic_vector(31 downto 0);
        d_env_q        : in  std_logic_vector(31 downto 0);
        d_env_valid_in : in  std_logic;
        d_env_mag      : out std_logic_vector(C_ENV_MAG_BITS-1 downto 0);
        d_env_valid    : out std_logic;

        d_mag          : in  std_logic_vector(C_ENV_MAG_BITS-1 downto 0);
        d_log_valid_in : in  std_logic;
        d_code         : out std_logic_vector(C_PIXEL_BITS-1 downto 0);
        d_log_valid    : out std_logic;

        -------------------------------------------------------------------
        -- Compatibility probe: the default generics (16-bit UQ4.12 ref), so
        -- cpcw_top's instantiation is exercised unchanged. It is used to
        -- prove that a 16-bit reference cannot reach this frame's peak.
        -------------------------------------------------------------------
        compat_mag      : in  std_logic_vector(C_ENV_MAG_BITS-1 downto 0);
        compat_valid_in : in  std_logic;
        compat_code     : out std_logic_vector(C_PIXEL_BITS-1 downto 0);
        compat_valid    : out std_logic
    );
end entity tb_hilbert_log;

architecture harness of tb_hilbert_log is

    function flat_to_arr (v : std_logic_vector(C_HILB_ROWS*32-1 downto 0))
        return t_hilb_arr
    is
        variable r : t_hilb_arr;
    begin
        for i in 0 to C_HILB_ROWS-1 loop
            r(i) := signed(v(32*i+31 downto 32*i));
        end loop;
        return r;
    end function;

    function arr_to_flat (a : t_hilb_arr)
        return std_logic_vector
    is
        variable v : std_logic_vector(C_HILB_ROWS*32-1 downto 0);
    begin
        for i in 0 to C_HILB_ROWS-1 loop
            v(32*i+31 downto 32*i) := std_logic_vector(a(i));
        end loop;
        return v;
    end function;

    signal rd_data   : t_hilb_arr;
    signal bp        : t_hilb;
    signal chain_din : t_hilb_arr;
    signal d_din_arr : t_hilb_arr;

    -- Output ports are std_logic_vector for cocotb; the entity outputs are
    -- t_hilb / unsigned, so each gets an internal signal and a cast.
    signal fir_i_s     : t_hilb;
    signal fir_q_s     : t_hilb;
    signal env_mag_s   : unsigned(C_ENV_MAG_BITS-1 downto 0);
    signal pix_code_s  : unsigned(C_PIXEL_BITS-1 downto 0);
    signal d_fir_i_s   : t_hilb;
    signal d_fir_q_s   : t_hilb;
    signal d_env_mag_s : unsigned(C_ENV_MAG_BITS-1 downto 0);
    signal d_code_s    : unsigned(C_PIXEL_BITS-1 downto 0);
    signal compat_code_s : unsigned(C_PIXEL_BITS-1 downto 0);

begin

    ---------------------------------------------------------------------------
    -- The line buffer, exactly as cpcw_top drives it.
    ---------------------------------------------------------------------------
    u_linebuf : entity work.hilbert_linebuf
        port map (
            clk     => clk,
            wr_en   => wr_en,
            wr_row  => unsigned(wr_row),
            wr_col  => unsigned(wr_col),
            wr_data => signed(wr_data),
            rd_col  => unsigned(rd_col),
            rd_data => rd_data,
            bypass  => bp
        );

    rd_flat <= arr_to_flat(rd_data);
    bypass  <= std_logic_vector(bp);

    ---------------------------------------------------------------------------
    -- Bank rotation. din(j) = bank (rot_row - j) mod 16 for j >= 1; din(0) is
    -- the just-written row from the bypass register.
    ---------------------------------------------------------------------------
    process (all)
        variable b : natural;
    begin
        chain_din(0) <= bp;
        for j in 1 to C_HILB_ROWS-1 loop
            b := (to_integer(unsigned(rot_row)) - j) mod C_HILB_ROWS;
            chain_din(j) <= rd_data(b);
        end loop;
    end process;

    ---------------------------------------------------------------------------
    -- Chain.
    ---------------------------------------------------------------------------
    u_fir : entity work.hilbert_fir
        port map (
            clk     => clk,
            rst_n   => rst_n,
            din     => chain_din,
            valid   => chain_valid,
            i_out   => fir_i_s,
            q_out   => fir_q_s,
            q_valid => fir_valid
        );

    u_env : entity work.envelope
        port map (
            clk        => clk,
            rst_n      => rst_n,
            i_in       => fir_i_s,
            q_in       => fir_q_s,
            valid_in   => fir_valid,
            gain_shift => unsigned(gain_shift),
            mag        => env_mag_s,
            mag_valid  => env_valid
        );

    u_log : entity work.log2_lut
        generic map (
            C_REF_BITS   => 18,
            C_REF_IS_RAW => true
        )
        port map (
            clk       => clk,
            rst_n     => rst_n,
            mag       => env_mag_s,
            valid_in  => env_valid,
            ref_log2  => unsigned(ref_peak),
            debug_x2  => debug_x2,
            pixel     => pix_code_s,
            pix_valid => pix_valid
        );

    fir_i    <= std_logic_vector(fir_i_s);
    fir_q    <= std_logic_vector(fir_q_s);
    env_mag  <= std_logic_vector(env_mag_s);
    pix_code <= std_logic_vector(pix_code_s);

    ---------------------------------------------------------------------------
    -- Direct stage probes: one instance each, no chain in between.
    ---------------------------------------------------------------------------
    d_din_arr <= flat_to_arr(d_din);

    u_d_fir : entity work.hilbert_fir
        port map (
            clk     => clk,
            rst_n   => rst_n,
            din     => d_din_arr,
            valid   => d_fir_valid_in,
            i_out   => d_fir_i_s,
            q_out   => d_fir_q_s,
            q_valid => d_fir_valid
        );

    u_d_env : entity work.envelope
        port map (
            clk        => clk,
            rst_n      => rst_n,
            i_in       => signed(d_env_i),
            q_in       => signed(d_env_q),
            valid_in   => d_env_valid_in,
            gain_shift => unsigned(gain_shift),
            mag        => d_env_mag_s,
            mag_valid  => d_env_valid
        );

    u_d_log : entity work.log2_lut
        generic map (
            C_REF_BITS   => 18,
            C_REF_IS_RAW => true
        )
        port map (
            clk       => clk,
            rst_n     => rst_n,
            mag       => unsigned(d_mag),
            valid_in  => d_log_valid_in,
            ref_log2  => unsigned(ref_peak),
            debug_x2  => debug_x2,
            pixel     => d_code_s,
            pix_valid => d_log_valid
        );

    -- Default generics on purpose: this is the cpcw_top-compatible instance.
    u_compat_log : entity work.log2_lut
        port map (
            clk       => clk,
            rst_n     => rst_n,
            mag       => unsigned(compat_mag),
            valid_in  => compat_valid_in,
            ref_log2  => unsigned(ref16),
            debug_x2  => debug_x2,
            pixel     => compat_code_s,
            pix_valid => compat_valid
        );

    d_fir_i  <= std_logic_vector(d_fir_i_s);
    d_fir_q  <= std_logic_vector(d_fir_q_s);
    d_env_mag <= std_logic_vector(d_env_mag_s);
    d_code   <= std_logic_vector(d_code_s);
    compat_code <= std_logic_vector(compat_code_s);

end architecture harness;
