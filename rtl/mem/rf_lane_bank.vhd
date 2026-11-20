-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- rf_lane_bank - one lane's slice of the RF ring: 4 Even + 4 Odd M10Ks.
--
-- Storage: 512 samples x 8 channels x int16 = 65,536 bit per lane, held as two
-- 2048 x 16 arrays (row = {sample[7:0], channel[2:0]}). Each 2048 x 16 array
-- maps to four M10K blocks in 2048 x 4 mode, which is the aspect ratio that
-- gives all 16 lanes a simultaneous sample per clock (AGENTS.md invariant 5).
-- 16 lanes x 8 blocks = 128 of the 270 M10K.
--
-- Even/odd interleaving, not duplication: even-indexed samples live in the
-- Even array and odd ones in the Odd array, so an interpolation pair always
-- comes from two different memories and the fill write port never contends
-- with the delay read port. Storage stays 1x.
--
-- The read side takes two addresses, one per parity, so the lane can read
-- (n, n+1) with a single port on each array:
--     n even: even[n/2],      odd[n/2]
--     n odd : even[(n+1)/2],  odd[(n-1)/2]
-- Both addresses wrap mod 256 because the ring is circular (Plan 3.1).
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity rf_lane_bank is
    port (
        clk      : in  std_logic;

        -- Fill port (from the F2S_0 read engine).
        wr_en    : in  std_logic;
        wr_row   : in  unsigned(C_ROW_AW-1 downto 0);   -- sample[8:1]
        wr_par   : in  std_logic;                        -- sample[0]
        wr_ch    : in  unsigned(C_CH_AW-1 downto 0);
        wr_data  : in  t_rf;

        -- Delay read port.
        rd_even_row : in  unsigned(C_ROW_AW-1 downto 0);
        rd_odd_row  : in  unsigned(C_ROW_AW-1 downto 0);
        rd_ch       : in  unsigned(C_CH_AW-1 downto 0);
        rd_even     : out t_rf;
        rd_odd      : out t_rf
    );
end entity rf_lane_bank;

architecture rtl of rf_lane_bank is

    constant C_DEPTH : natural := 2 ** (C_ROW_AW + C_CH_AW);  -- 2048 = 256 x 8

    -- Zero-initialised: Plan 3.2 asks for the ring M10Ks to power up defined so
    -- an un-written address cannot present 'X' to the interpolator.
    type t_mem is array (0 to C_DEPTH-1) of t_rf;

    signal mem_even : t_mem := (others => (others => '0'));
    signal mem_odd  : t_mem := (others => (others => '0'));

    attribute ramstyle : string;
    attribute ramstyle of mem_even : signal is "M10K";
    attribute ramstyle of mem_odd  : signal is "M10K";

    signal even_q : t_rf := (others => '0');
    signal odd_q  : t_rf := (others => '0');

begin

    -- Fill: one sample per clock, written to the parity selected by sample[0].
    process (clk)
    begin
        if rising_edge(clk) then
            if wr_en = '1' then
                if wr_par = '0' then
                    mem_even(to_integer(wr_row & wr_ch)) <= wr_data;
                else
                    mem_odd(to_integer(wr_row & wr_ch)) <= wr_data;
                end if;
            end if;
        end if;
    end process;

    -- Delay read: one address per parity array, one clock of latency.
    process (clk)
    begin
        if rising_edge(clk) then
            even_q <= mem_even(to_integer(rd_even_row & rd_ch));
            odd_q  <= mem_odd(to_integer(rd_odd_row & rd_ch));
        end if;
    end process;

    rd_even <= even_q;
    rd_odd  <= odd_q;

end architecture rtl;
