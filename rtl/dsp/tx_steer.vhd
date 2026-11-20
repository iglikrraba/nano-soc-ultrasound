-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- tx_steer - the two shared transmit-leg multipliers.
--
--   tx = z*cos(theta) + (x_p - x_c)*sin(theta)     in samples, Q11.6
--
-- These are the only two multipliers in the datapath that are *shared* rather
-- than per lane (cpcw-datapath.md, "DSP budget"): a 16x24 and a 17x24 product,
-- which Quartus maps to one 18x25 block each. Sixteen lanes reuse the result,
-- which is why the lane budget stays at 2.5 blocks.
--
-- cos/sin are Q2.21 CSR values (Plan 2.1), so the >>21 restores samples.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity tx_steer is
    port (
        clk     : in  std_logic;
        rst_n   : in  std_logic;

        z_q6    : in  t_z_q6;        -- UQ10.6 depth
        xp_q6   : in  t_x_q6;        -- Q9.6 pixel lateral
        xc_q6   : in  t_x_q6;        -- Q9.6 array centre
        cos_q21 : in  signed(23 downto 0);
        sin_q21 : in  signed(23 downto 0);

        tx_q6   : out t_tx_q6        -- Q11.6
    );
end entity tx_steer;

architecture rtl of tx_steer is

    signal dx_q6 : signed(16 downto 0);
    signal pz    : signed(40 downto 0);
    signal px    : signed(40 downto 0);
    signal sum   : signed(41 downto 0) := (others => '0');
    signal tx_r  : t_tx_q6 := (others => '0');

begin

    dx_q6 <= resize(xp_q6, 17) - resize(xc_q6, 17);

    u_mul_z : entity work.signed_mul_pipe
        generic map (c_a_bits => 17, c_b_bits => 24, c_p_bits => 41)
        port map (clk => clk, a => signed('0' & z_q6), b => cos_q21, p => pz);

    u_mul_x : entity work.signed_mul_pipe
        generic map (c_a_bits => 17, c_b_bits => 24, c_p_bits => 41)
        port map (clk => clk, a => dx_q6, b => sin_q21, p => px);

    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                sum  <= (others => '0');
                tx_r <= (others => '0');
            else
                sum  <= resize(pz, 42) + resize(px, 42);
                tx_r <= saturate(round_shift(sum, 21), 18);
            end if;
        end if;
    end process;

    tx_q6 <= tx_r;

end architecture rtl;
