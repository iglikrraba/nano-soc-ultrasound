-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- signed_mul_pipe - registered signed multiplier with explicit output pipeline.
--
-- A bare `a * b` in an entity is at the mercy of the fitter's DSP inference;
-- this wrapper registers both operands and the product, which is what makes
-- Quartus use the block's input registers (MREG) and output register (PREG)
-- instead of eating fabric delay (Plan 3.4). One result per clock, no stalls.
--
-- Widths are generics so the same entity serves the 32x16 Hilbert tap products
-- and any narrower lane product that later needs an explicit pipeline.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity signed_mul_pipe is
    generic (
        c_a_bits : natural := 32;
        c_b_bits : natural := 16;
        c_p_bits : natural := 50
    );
    port (
        clk : in  std_logic;
        a   : in  signed(c_a_bits-1 downto 0);
        b   : in  signed(c_b_bits-1 downto 0);
        p   : out signed(c_p_bits-1 downto 0)
    );
end entity signed_mul_pipe;

architecture rtl of signed_mul_pipe is

    signal a_r : signed(c_a_bits-1 downto 0) := (others => '0');
    signal b_r : signed(c_b_bits-1 downto 0) := (others => '0');
    signal p_r : signed(c_a_bits+c_b_bits-1 downto 0) := (others => '0');

    attribute preserve : boolean;
    attribute preserve of p_r : signal is true;

begin

    process (clk)
    begin
        if rising_edge(clk) then
            a_r <= a;
            b_r <= b;
            p_r <= a_r * b_r;
        end if;
    end process;

    p <= resize(p_r, c_p_bits);

end architecture rtl;
