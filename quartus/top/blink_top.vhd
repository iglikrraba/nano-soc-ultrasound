-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- blink_top - bring-up sanity design for the DE0-Nano-SoC fabric.
--
-- This is *not* part of the datapath: it exists so that the Quartus project, the
-- device, the pin assignments, the 50 -> 100 MHz PLL and the SDC can be proven
-- together before any RTL from rtl/ is fitted. It does three things:
--
--   * 50 MHz board oscillator (FPGA_CLK1_50, PIN_V11, bank 3B, 3.3-V LVTTL)
--     through an ALTPLL to the project's single 100 MHz fabric clock;
--   * a 27-bit divider so LED(7) blinks at 100 MHz / 2^27 = 0.745 Hz;
--   * LED(0) driven by the synchronised PLL lock, LED(6:1) by the divider.
--
-- Conventions follow the RTL invariants (CONTRIBUTING.md): one clock per module,
-- synchronous active-low reset named rst_n, 2-FF synchronisers on every
-- asynchronous input. KEY0 is an active-low push-button, so it is synchronised in
-- both clock domains before use: in the 50 MHz domain it resets the PLL, in the
-- 100 MHz domain it is the logic reset.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library altera_mf;
use altera_mf.altera_mf_components.all;

entity blink_top is
    port (
        FPGA_CLK1_50 : in  std_logic;   -- 50 MHz, PIN_V11, bank 3B
        KEY0         : in  std_logic;   -- active low push-button, PIN_AH17
        LED          : out std_logic_vector(7 downto 0)
    );
end entity blink_top;

architecture rtl of blink_top is

    signal pll_clk  : std_logic_vector(5 downto 0);
    signal clk_100  : std_logic;
    signal pll_lock : std_logic;

    -- KEY0 in the 50 MHz domain: resets the PLL (active high areset).
    signal key0_50 : std_logic_vector(1 downto 0) := (others => '1');

    -- Reset synchroniser: asynchronous assert, synchronous release.
    signal rst_sync : std_logic_vector(2 downto 0) := (others => '0');
    signal rst_n    : std_logic;

    -- Lock synchroniser: the PLL output is not valid until this is high.
    signal lock_sync : std_logic_vector(1 downto 0) := (others => '0');

    signal count : unsigned(26 downto 0) := (others => '0');

begin

    -- 50 MHz -> 100 MHz. c0 is the only output used.
    pll : altpll
        generic map (
            intended_device_family => "Cyclone V",
            operation_mode         => "NORMAL",
            pll_type               => "AUTO",
            bandwidth_type         => "AUTO",
            compensate_clock       => "CLK0",
            inclk0_input_frequency => 20_000,           -- ps, 50 MHz
            clk0_divide_by         => 1,
            clk0_multiply_by       => 2,
            clk0_duty_cycle        => 50,
            clk0_phase_shift       => "0",
            -- The component defaults point at the legacy "g0/g1/l0" counters;
            -- Quartus wants "C0".."C9" or "UNUSED" and warns on every unused
            -- output otherwise. Only c0 is used, so the rest are switched off.
            clk0_counter           => "C0",
            clk1_counter           => "UNUSED",
            clk2_counter           => "UNUSED",
            clk3_counter           => "UNUSED",
            clk4_counter           => "UNUSED",
            clk5_counter           => "UNUSED",
            clk6_counter           => "UNUSED",
            clk7_counter           => "UNUSED",
            clk8_counter           => "UNUSED",
            clk9_counter           => "UNUSED",
            feedback_source        => "CLK0",
            lpm_type               => "altpll"
        )
        port map (
            inclk  => (0 => FPGA_CLK1_50, others => '0'),
            areset => not key0_50(1),
            clk    => pll_clk,
            locked => pll_lock
        );

    clk_100 <= pll_clk(0);

    process (FPGA_CLK1_50)
    begin
        if rising_edge(FPGA_CLK1_50) then
            key0_50 <= key0_50(0) & KEY0;
        end if;
    end process;

    -- Only valid once clk_100 runs; until then the registers hold their reset.
    process (clk_100)
    begin
        if rising_edge(clk_100) then
            rst_sync  <= rst_sync(1 downto 0) & KEY0;
            lock_sync <= lock_sync(0) & pll_lock;
        end if;
    end process;

    rst_n <= rst_sync(2);

    process (clk_100)
    begin
        if rising_edge(clk_100) then
            if rst_n = '0' then
                count <= (others => '0');
            else
                count <= count + 1;
            end if;
        end if;
    end process;

    -- LED(0) is the lock indicator: a board with no PLL lock shows a dark row.
    LED(0)          <= lock_sync(1);
    LED(7 downto 1) <= std_logic_vector(count(26 downto 20));

end architecture rtl;
