-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- das_array - the 16-lane delay-and-sum array.
--
-- Owns the channel counter, the per-lane element geometry and the 16-to-1
-- combined 8-clock pixel accumulator. Every lane sees the same pixel (x_p, z)
-- and the same channel index; lane L processes channel L*8 + ch, so eight
-- clocks cover all 128 channels (AGENTS.md invariant 4).
--
-- Element position: x_e[L, ch] = x_first[L] + ch * pitch, with `pitch` a CSR
-- register and `x_first[L]` the lateral position of lane L's first element.
-- ch*pitch is computed once for all 16 lanes (a 3-bit x 16-bit shift-add), not
-- once per lane.
--
-- z^2 is also a row constant: it is computed here, once, and broadcast, so the
-- per-lane multiplier count stays at the five in cpcw-datapath.md.
--
-- `tx_q6` arrives from tx_steer, which is C_TX_STEER_LAT (4) clocks deep:
-- tx(t) is the transmit leg of the pixel whose xp was presented at t-4. The
-- lane contract is that xp_q6 and tx_q6 describe the same pixel in the same
-- cycle, so whoever drives xp must launch it four clocks before the 8-clock
-- channel group it belongs to (or delay the group by the same four clocks).
-- This is not done here yet because xp_q6 is a CSR register in the current
-- skeleton: it does not change per pixel, so the skew is invisible. It is a
-- hard requirement for the Phase-1 sequencer; tb/tb_das_lane proves the lane
-- side of the contract with coherent xp/tx, and quartus/README.md records the
-- exact cycle relation. Delaying xp alone here would *not* fix it -- it would
-- move the geometry relative to the ch=0..7 group and the pixel accumulator.
-- The row constants (z, pitch, x_first, inv_z, two_fnum) change at row rate
-- and are stable across those clocks by construction; the channel counter is
-- generated per cycle and is not part of the pixel.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity das_array is
    port (
        clk         : in  std_logic;
        rst_n       : in  std_logic;

        -- Row / pixel geometry, CSR-programmed per row.
        xp_q6       : in  t_x_q6;      -- Q9.6 pixel lateral position
        z_q6        : in  t_z_q6;      -- UQ10.6 pixel depth
        pitch_q6    : in  t_x_q6;      -- Q9.6 element pitch
        x_first     : in  t_x_arr;     -- Q9.6 first element of each lane
        inv_z       : in  t_inv_z;     -- 2^22 / z_q6
        two_fnum    : in  t_two_fnum;  -- 2*F# in 1/64 sample units
        tx_q6       : in  t_tx_q6;     -- Q11.6 pixel transmit leg

        -- RF ring, one 8-channel bank per lane.
        rd_tap      : out t_tap_arr;
        rd_ch       : out t_charr;
        rd_a        : in  t_rf_arr;
        rd_b        : in  t_rf_arr;

        -- Per-lane apodisation shadow LUTs.
        apod_ndx    : out t_ndx_arr;
        apod_data   : in  t_apod_arr;

        -- Beamformed pixel, Q26.6, one per 8 clocks.
        pixel_acc   : out t_acc;
        pixel_valid : out std_logic
    );
end entity das_array;

architecture rtl of das_array is

    signal ch_cnt  : unsigned(C_CH_AW-1 downto 0) := (others => '0');
    signal ch_last : std_logic;

    signal z2_q12  : t_radicand;
    signal ch_pitch : signed(18 downto 0);
    signal x_e     : t_x_arr;

    signal lane_acc   : t_acc_arr;
    signal lane_valid : std_logic_vector(C_LANES-1 downto 0);

begin

    ---------------------------------------------------------------------------
    -- Channel counter: 0..7, one channel per lane per clock, then repeat.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                ch_cnt <= (others => '0');
            else
                ch_cnt <= ch_cnt + 1;
            end if;
        end if;
    end process;

    ch_last <= '1' when ch_cnt = C_CH_PER_LANE-1 else '0';

    ---------------------------------------------------------------------------
    -- Row constants: z^2 in UQ21.12, and the shared ch*pitch product.
    -- 896^2 * 4096 = 3.29e9 < 2^32, so 33 bits hold it with room to add dx^2.
    ---------------------------------------------------------------------------
    process (clk)
        variable cp : signed(19 downto 0);
    begin
        if rising_edge(clk) then
            -- z_q6 is already 1/64 sample, so z_q6 * z_q6 is UQ21.12 as is.
            z2_q12 <= resize(z_q6 * z_q6, 33);

            cp := signed('0' & ch_cnt) * pitch_q6;   -- 4 x 16 signed
            ch_pitch <= resize(cp, 19);
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Per-lane element position. 16 adders, no multiplier.
    ---------------------------------------------------------------------------
    gen_xe : for l in 0 to C_LANES-1 generate
        x_e(l) <= resize(resize(x_first(l), 19) + ch_pitch, 16);
    end generate gen_xe;

    ---------------------------------------------------------------------------
    -- 16 lanes.
    ---------------------------------------------------------------------------
    gen_lanes : for l in 0 to C_LANES-1 generate
        u_lane : entity work.das_lane
            generic map (
                c_delay_len => C_LANE_DELAY
            )
            port map (
                clk       => clk,
                rst_n     => rst_n,
                xp_q6     => xp_q6,
                x_e_q6    => x_e(l),
                z2_q12    => z2_q12,
                inv_z     => inv_z,
                two_fnum  => two_fnum,
                tx_q6     => tx_q6,
                ch_in     => ch_cnt,
                rd_tap    => rd_tap(l),
                rd_ch     => rd_ch(l),
                rd_a      => rd_a(l),
                rd_b      => rd_b(l),
                apod_ndx  => apod_ndx(l),
                apod_data => apod_data(l),
                acc       => lane_acc(l),
                acc_valid => lane_valid(l)
            );
    end generate gen_lanes;

    ---------------------------------------------------------------------------
    -- 16-to-1 tree and the 8-contribution pixel accumulator.
    ---------------------------------------------------------------------------
    u_tree : entity work.adder_tree16
        port map (
            clk     => clk,
            rst_n   => rst_n,
            d       => lane_acc,
            ch_last => ch_last,
            y       => pixel_acc,
            y_valid => pixel_valid
        );

end architecture rtl;
