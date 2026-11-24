-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- row_geom_table - per-row geometry and ring-window table, 768 x 80 bit.
--
-- Row-rate data that every pixel of a row needs, so it is fetched once per row
-- instead of being recomputed 256 times:
--
--   [15:0]  z_q6      UQ10.6 depth of the row
--   [33:16] inv_z     2^22 / z_q6, the depth reciprocal (Plan 2.2, S = 22)
--   [50:34] row_min   UQ12.6 first active tap of the row
--   [67:51] row_max   UQ12.6 last active tap of the row
--   [79:68] spare / tx_delay_offset low 12 bits
--   [95:80] row_gain  Q1.15 aperture normaliser for the row
--
-- 768 x 96 bit = 73,728 bit. That is eight M10K (a 768 x 48 array is four
-- 256 x 48 blocks; the word is two of those), not the six an 80-bit estimate
-- suggests; the fit report is the authority. The table is pre-initialised
-- from cpcw_defaults_pkg for the tue-carotid probe so the driver can arm a
-- frame without writing 768 rows first; a CSR write to GEOM_ROW/SEL/DATA
-- overrides any entry (PICMUS or a cocotb fixture).
--
-- row_min/row_max are the active-tap extremes that drive the two-sided
-- watermark floor(row_max)+1 <= write_k <= floor(row_min)+511 (Plan 3.1). The
-- fabric only reads them; the writer fills them from the same table Core 0
-- computes.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;
use work.cpcw_defaults_pkg.all;

entity row_geom_table is
    port (
        clk      : in  std_logic;

        -- CSR write port: 32-bit words, `wr_sel` picks the chunk.
        --   0 -> [31:0]  (z_q6, inv_z low 16)
        --   1 -> [63:32] (inv_z high 2, row_min, row_max low 15)
        --   2 -> [79:64] (row_max high 2, spare)
        wr_en    : in  std_logic;
        wr_row   : in  unsigned(C_ROW_DEPTH_AW-1 downto 0);
        wr_sel   : in  unsigned(1 downto 0);
        wr_data  : in  std_logic_vector(31 downto 0);

        -- Row read port, one row ahead of the pixel stream.
        rd_row   : in  unsigned(C_ROW_DEPTH_AW-1 downto 0);
        rd_geom  : out t_geom
    );
end entity row_geom_table;

architecture rtl of row_geom_table is

    constant C_DEPTH : natural := C_ROW_DEPTH;              -- 768 rows, no alias headroom

    signal mem : t_geom_mem := C_DEFAULT_GEOM;
    attribute ramstyle : string;
    attribute ramstyle of mem : signal is "M10K";

    signal rd_q : t_geom := (others => '0');
    signal wr_stage : t_geom := (others => '0');

begin

    -- Chunk merge into a staging word, committed as one 96-bit write on
    -- sel=3.  There is deliberately no read-modify-write of `mem`: a
    -- combinational read of the same array on the write path makes Quartus
    -- split the table into one 1-bit RAM per bit (96 M10Ks and a large ALUT
    -- mux tree).  Software writes the four chunks in order, as the UAPI does.
    process (clk)
    begin
        if rising_edge(clk) then
            if wr_en = '1' and to_integer(wr_row) < C_DEPTH then
                case wr_sel is
                    when "00" =>
                        wr_stage(31 downto 0) <= wr_data;
                    when "01" =>
                        wr_stage(63 downto 32) <= wr_data;
                    when "10" =>
                        wr_stage(79 downto 64) <= wr_data(15 downto 0);
                    when others =>
                        mem(to_integer(wr_row)) <= wr_data(15 downto 0) &
                                                   wr_stage(79 downto 0);
                end case;
            end if;
            rd_q <= mem(to_integer(rd_row));
        end if;
    end process;

    rd_geom <= rd_q;

end architecture rtl;
