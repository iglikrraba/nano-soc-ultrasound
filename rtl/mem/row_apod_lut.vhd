-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- row_apod_lut - 16 per-lane apodisation shadow LUTs, 128 x 16 bit each.
--
-- One M10K per lane (128 entries fits a 512 x 16 mode block), so 16 of 270.
-- Each lane indexes its own LUT with the apodisation index derived from its own
-- |dx|, which is why the table is per lane rather than shared.
--
-- The table is a shadow copy refreshed at row rate by the sequencer; the lane
-- then performs one multiply per sample instead of two, which is the 8-DSP
-- saving behind cpcw-datapath.md's 2.5 blocks per lane.
--
-- The lane reads its own shadow copy; the sequencer refreshes all 64 entries
-- at row rate with `wr_all` (hann[i]*row_gain>>15) before the first row of a
-- frame, so the array needs no reset image.  The 0x100+ APOD_WR path still
-- writes one lane per strobe.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity row_apod_lut is
    port (
        clk      : in  std_logic;

        -- Shadow write port, driven at row rate by the sequencer.
        wr_en    : in  std_logic;
        wr_all   : in  std_logic;                      -- broadcast to all lanes
        wr_lane  : in  unsigned(C_LANES_LOG2-1 downto 0);
        wr_addr  : in  unsigned(C_APOD_AW-1 downto 0);
        wr_data  : in  t_apod;

        -- Per-lane read port.
        rd_addr  : in  t_ndx_arr;
        rd_data  : out t_apod_arr
    );
end entity row_apod_lut;

architecture rtl of row_apod_lut is

    constant C_LANE_AW : natural := C_LANES_LOG2;

    type t_mem is array (0 to C_APOD_ENTRIES-1) of t_apod;

    -- The array starts all-zero.  The Hann window deliberately does *not*
    -- arrive as a signal initialiser: Quartus 25.1std folds a constant
    -- aggregate into the M10K init pattern but not an initialiser produced by
    -- a function call, and the function form was measured on this entity as
    -- 30,960 FF + 20,566 ALUT + 2,048 memory bits instead of 16 M10K blocks.
    -- APOD_LOAD rewrites all 64 entries with hann[i]*row_gain>>15 before the
    -- first row of a frame, so no reset image is needed; the 0x100+ APOD_WR
    -- path still writes one lane per strobe.
begin

    gen_lut : for l in 0 to C_LANES-1 generate
        signal mem : t_mem := (others => (others => '0'));
        attribute ramstyle : string;
        attribute ramstyle of mem : signal is "M10K";

        signal hit : std_logic;
        signal q   : t_apod := (others => '0');
    begin
        hit <= wr_en when wr_all = '1' or wr_lane = to_unsigned(l, C_LANE_AW)
               else '0';

        process (clk)
        begin
            if rising_edge(clk) then
                if hit = '1' then
                    mem(to_integer(wr_addr)) <= wr_data;
                end if;
                q <= mem(to_integer(rd_addr(l)));
            end if;
        end process;

        rd_data(l) <= q;
    end generate gen_lut;

end architecture rtl;
