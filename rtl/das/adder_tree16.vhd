-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- adder_tree16 - 16-lane combiner plus the 8-clock pixel accumulator.
--
-- All 16 lanes contribute one channel each per clock, so one 16-to-1 sum is
-- produced per clock and eight of them make one 128-channel beamformed pixel
-- (AGENTS.md invariant 4). The tree is registered at four levels so each level
-- is one 32-bit add and the 100 MHz path never sees more than one carry chain.
--
--   level 0: 16 x 32-bit signed -> 8 x 33-bit
--   level 1: 8 x 33 -> 4 x 34
--   level 2: 4 x 34 -> 2 x 35
--   level 3: 2 x 35 -> 1 x 36
--   accumulate: 8 x 36 -> 39-bit, saturate to int32 Q26.6
--
-- The output register includes the eighth contribution: on ch_last the
-- running sum and l3 are added, then pix is cleared for the next pixel. An
-- earlier form emitted l3 alone on that clock and dropped the first seven. The
-- ch_last delay is four deep (last_p(3) is ch_last four cycles back), matching
-- the four registered tree levels.
--
-- Saturation, not wrap: a wrapped accumulator turns a bright pixel dark and
-- cannot be undone downstream.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity adder_tree16 is
    port (
        clk        : in  std_logic;
        rst_n      : in  std_logic;
        d          : in  t_acc_arr;      -- 16 x Q26.6
        ch_last    : in  std_logic;      -- '1' on the 8th contribution
        y          : out t_acc;          -- compounded pixel contribution
        y_valid    : out std_logic
    );
end entity adder_tree16;

architecture rtl of adder_tree16 is

    -- Level registers, one per tree stage.
    type t_l0 is array (0 to 7) of signed(32 downto 0);
    type t_l1 is array (0 to 3) of signed(33 downto 0);
    type t_l2 is array (0 to 1) of signed(34 downto 0);

    signal l0 : t_l0 := (others => (others => '0'));
    signal l1 : t_l1 := (others => (others => '0'));
    signal l2 : t_l2 := (others => (others => '0'));
    signal l3 : signed(35 downto 0) := (others => '0');

    signal last_p : std_logic_vector(0 to 3) := (others => '0');

    signal pix  : signed(38 downto 0) := (others => '0');
    signal y_r  : t_acc := (others => '0');
    signal v_r  : std_logic := '0';

    attribute preserve : boolean;
    attribute preserve of y_r, pix : signal is true;

begin

    process (clk)
        variable s0 : signed(32 downto 0);
        variable s1 : signed(33 downto 0);
        variable s2 : signed(34 downto 0);
        variable s3 : signed(35 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                l0     <= (others => (others => '0'));
                l1     <= (others => (others => '0'));
                l2     <= (others => (others => '0'));
                l3     <= (others => '0');
                last_p <= (others => '0');
                pix    <= (others => '0');
                y_r    <= (others => '0');
                v_r    <= '0';
            else
                -- level 0
                for i in 0 to 7 loop
                    s0 := resize(d(2*i), 33) + resize(d(2*i+1), 33);
                    l0(i) <= s0;
                end loop;

                -- level 1
                for i in 0 to 3 loop
                    s1 := resize(l0(2*i), 34) + resize(l0(2*i+1), 34);
                    l1(i) <= s1;
                end loop;

                -- level 2
                for i in 0 to 1 loop
                    s2 := resize(l1(2*i), 35) + resize(l1(2*i+1), 35);
                    l2(i) <= s2;
                end loop;

                -- level 3
                s3 := resize(l2(0), 36) + resize(l2(1), 36);
                l3 <= s3;

                -- Four-stage shift, newest bit at index 0, so last_p(3) is the
                -- ch_last that belongs to the d four cycles earlier -- the same
                -- d whose tree sum is in l3 this cycle.
                last_p <= ch_last & last_p(0 to 2);

                -- 8-contribution pixel accumulator. The tree is 4 clocks deep,
                -- so `last_p(3)` is the ch_last that belongs to l3. The final
                -- contribution is still added to the running sum: y is the
                -- whole pixel, not just its last channel group.
                if last_p(3) = '1' then
                    pix <= (others => '0');
                else
                    pix <= pix + resize(l3, 39);
                end if;

                y_r <= saturate(pix + resize(l3, 39), 32);
                v_r <= last_p(3);
            end if;
        end if;
    end process;

    y       <= y_r;
    y_valid <= v_r;

end architecture rtl;
