-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- hilbert_linebuf - partitioned 16-row x 256-column x 32-bit line buffer.
--
-- 16 banks of 256 x 32 bit = 131,072 bit: sixteen M10K, of which 13 are data
-- and 3 are banking headroom (AGENTS.md invariant 6, Plan 3.3). One bank per
-- output row, so the 15 taps of the axial Hilbert FIR are fifteen *different*
-- banks for the same column and can be read in parallel on one clock.
--
-- The buffer is circular in rows: bank = row mod 16. A full column of 16
-- samples is presented every clock, which is what lets the FIR run at one
-- pixel per clock while the pixel stream advances one row at a time.
--
-- `bypass` is the x[n+7] centre tap: the sample being written this cycle, so a
-- reader that needs it does not wait for the memory port (Plan 3.3).
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity hilbert_linebuf is
    port (
        clk      : in  std_logic;

        -- Write port: one pixel column of one row per clock.
        wr_en    : in  std_logic;
        wr_row   : in  unsigned(3 downto 0);            -- row mod 16
        wr_col   : in  unsigned(7 downto 0);
        wr_data  : in  t_hilb;                          -- Q28.4

        -- Read port: the same column from all 16 banks.
        rd_col   : in  unsigned(7 downto 0);
        rd_data  : out t_hilb_arr;

        bypass   : out t_hilb
    );
end entity hilbert_linebuf;

architecture rtl of hilbert_linebuf is

    signal wr_q : t_hilb := (others => '0');

begin

    gen_banks : for b in 0 to C_HILB_ROWS-1 generate
        type t_mem is array (0 to C_COL_WIDTH-1) of t_hilb;
        signal mem : t_mem := (others => (others => '0'));
        attribute ramstyle : string;
        attribute ramstyle of mem : signal is "M10K";

        signal hit : std_logic;
        signal q   : t_hilb := (others => '0');
    begin
        hit <= wr_en when wr_row = to_unsigned(b, 4) else '0';

        process (clk)
        begin
            if rising_edge(clk) then
                if hit = '1' then
                    mem(to_integer(wr_col)) <= wr_data;
                end if;
                q <= mem(to_integer(rd_col));
            end if;
        end process;

        rd_data(b) <= q;
    end generate gen_banks;

    -- Centre-tap bypass register.
    process (clk)
    begin
        if rising_edge(clk) then
            wr_q <= wr_data;
        end if;
    end process;

    bypass <= wr_q;

end architecture rtl;
