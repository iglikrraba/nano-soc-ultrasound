-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- row_apod_lut - 16 per-lane apodisation shadow LUTs, 128 x 16 bit each.
--
-- One M10K per lane (128 entries fits a 512 x 16 mode block), so 16 of 270.
-- Each lane indexes its own LUT with the apodisation index derived from its own
-- |dx|, which is why the table is per lane rather than shared.
--
-- The table is a shadow copy refreshed at row rate by the CSR block; the lane
-- then performs one multiply per sample instead of two, which is the 8-DSP
-- saving behind cpcw-datapath.md's 2.5 blocks per lane.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity row_apod_lut is
    port (
        clk      : in  std_logic;

        -- Shadow write port, driven at row rate from the CSR block.
        wr_en    : in  std_logic;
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

begin

    gen_lut : for l in 0 to C_LANES-1 generate
        type t_mem is array (0 to C_APOD_ENTRIES-1) of t_apod;
        signal mem : t_mem := (others => (others => '0'));
        attribute ramstyle : string;
        attribute ramstyle of mem : signal is "M10K";

        signal hit : std_logic;
        signal q   : t_apod := (others => '0');
    begin
        hit <= wr_en when wr_lane = to_unsigned(l, C_LANE_AW) else '0';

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
