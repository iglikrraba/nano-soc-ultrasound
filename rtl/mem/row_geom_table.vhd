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
--
-- 768 x 80 bit = 61,440 bit. That is six M10K (Quartz maps a 768 x 40 array to
-- three 256 x 40 blocks, and the word is two of those), not the four an
-- "80 bit" estimate suggests; the fit report is the authority.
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

    constant C_DEPTH : natural := 2 ** C_ROW_DEPTH_LOG2;   -- 1024 (768 used)

    type t_mem is array (0 to C_DEPTH-1) of t_geom;

    signal mem : t_mem := (others => (others => '0'));
    attribute ramstyle : string;
    attribute ramstyle of mem : signal is "M10K";

    signal rd_q : t_geom := (others => '0');
    signal wr_word : t_geom;

begin

    -- Chunk merge: byte/word-enable write into the 80-bit row, one 32-bit
    -- chunk at a time. Fields never straddle a chunk boundary.
    wr_word <= wr_data & mem(to_integer(wr_row))(79 downto 32)          when wr_sel = 0 else
               mem(to_integer(wr_row))(79 downto 64) & wr_data &
                   mem(to_integer(wr_row))(31 downto 0)                 when wr_sel = 1 else
               wr_data(15 downto 0) & mem(to_integer(wr_row))(63 downto 0);

    process (clk)
    begin
        if rising_edge(clk) then
            if wr_en = '1' then
                mem(to_integer(wr_row)) <= wr_word;
            end if;
            rd_q <= mem(to_integer(rd_row));
        end if;
    end process;

    rd_geom <= rd_q;

end architecture rtl;
