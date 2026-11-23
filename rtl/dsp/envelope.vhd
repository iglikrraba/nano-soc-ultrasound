-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- envelope - |I + jQ| with a clamped 18-bit input and the shared sqrt core.
--
--   env_pre = clamp(arithmetic_shift_right(i, GAIN_SHIFT)) to [-131072, 131071]
--   env_pow = env_pre_i^2 + env_pre_q^2     37-bit unsigned
--   env_mag = sqrt(env_pow)                 18-bit unsigned
--
-- GAIN_SHIFT is a *right* shift: host/ref_fixed.py derives it as
-- `peak.bit_length() - 17`, i.e. the smallest shift that brings the compounded
-- Q28.4 peak inside the 18-bit env_pre field, and then does `i_q4 >> shift`.
-- A left shift would amplify every clinical sample into the rails.
--
-- The clamp is symmetric and is the safety property, not a nicety: a
-- two's-complement wrap turns a bright sample dark and is unrecoverable, while
-- a clamp turns a mis-programmed GAIN_SHIFT into a clipped image (Plan 2.5).
--
-- Latency: i_in presented at cycle t -> mag at cycle t+20 (the sim
-- harness's measured convention: power register + 18-bit sqrt). The power
-- register is stage 2, and the sqrt samples it *before* the edge that advances
-- the valid shift, so the sqrt's valid must be v(1) (valid_in delayed 2), not
-- v(2): v(2) would pair each magnitude with the next sample's valid.
--
-- Environment: two 18x18 multipliers (one DSP block in 18x18 mode) and the
-- same sqrt_pipe entity the lane uses, at 37 -> 18 for the wider radicand.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity envelope is
    port (
        clk        : in  std_logic;
        rst_n      : in  std_logic;

        i_in       : in  t_hilb;                 -- Q28.4
        q_in       : in  t_hilb;                 -- Q28.4
        valid_in   : in  std_logic;
        gain_shift : in  unsigned(4 downto 0);   -- CSR GAIN_SHIFT, 0..31

        mag        : out unsigned(C_ENV_MAG_BITS-1 downto 0);  -- sqrt(I^2+Q^2)
        mag_valid  : out std_logic
    );
end entity envelope;

architecture rtl of envelope is

    signal i_p   : signed(C_ENV_IN_BITS-1 downto 0);
    signal q_p   : signed(C_ENV_IN_BITS-1 downto 0);
    signal pow   : unsigned(C_ENV_POW_BITS-1 downto 0);
    signal mag_r : std_logic_vector(C_ENV_MAG_BITS-1 downto 0);
    signal v     : std_logic_vector(0 to 2) := (others => '0');

    signal sqrt_v : std_logic;

begin

    ---------------------------------------------------------------------------
    -- Clamped pre-scale, then I^2 + Q^2. 2 * (2^17)^2 = 2^35 < 2^36, so 37 bits
    -- hold the sum with the extra bit the arithmetic actually needs.
    --
    -- pow is registered from the i_p/q_p *before* this edge, so its valid is
    -- valid_in delayed 2 (v(1)): the shift register's v(2) would be one sample
    -- ahead of the power it is marking.
    ---------------------------------------------------------------------------
    process (clk)
        variable pi : signed(35 downto 0);
        variable pq : signed(35 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                i_p   <= (others => '0');
                q_p   <= (others => '0');
                pow   <= (others => '0');
                v     <= (others => '0');
            else
                i_p <= saturate(shift_right(i_in, to_integer(gain_shift)), C_ENV_IN_BITS);
                q_p <= saturate(shift_right(q_in, to_integer(gain_shift)), C_ENV_IN_BITS);

                pi := resize(i_p * i_p, 36);
                pq := resize(q_p * q_p, 36);
                pow <= resize(unsigned(pi + pq), C_ENV_POW_BITS);
                v <= v(1 to 2) & valid_in;
            end if;
        end if;
    end process;

    u_sqrt : entity work.sqrt_pipe
        generic map (
            ROOT_BITS        => C_ENV_MAG_BITS,      -- 18
            RADICAND_BITS    => C_ENV_POW_BITS,      -- 37
            ROUND_TO_NEAREST => true
        )
        port map (
            clk       => clk,
            rst_n     => rst_n,
            valid_in  => v(1),
            x         => std_logic_vector(pow),
            valid_out => sqrt_v,
            y_floor   => open,
            y         => mag_r
        );

    mag       <= unsigned(mag_r);
    mag_valid <= sqrt_v;

end architecture rtl;
