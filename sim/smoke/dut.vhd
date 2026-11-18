-- Harness self-test DUT, not product RTL.
--
-- Deliberately trivial: the point is to prove that `uv run make -C sim/smoke`
-- analyses VHDL, elaborates it, loads the cocotb VPI module into GHDL and runs
-- a test in this repository. Real RTL lives in rtl/ with its testbench in tb/.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity dut is
  port (
    clk    : in  std_logic;
    rst_n  : in  std_logic;  -- synchronous, active-low
    enable : in  std_logic;
    count  : out std_logic_vector(7 downto 0)
  );
end entity dut;

architecture rtl of dut is
  signal acc : unsigned(7 downto 0) := (others => '0');
begin

  count <= std_logic_vector(acc);

  process (clk)
  begin
    if rising_edge(clk) then
      if rst_n = '0' then
        acc <= (others => '0');
      elsif enable = '1' then
        acc <= acc + 1;
      end if;
    end if;
  end process;

end architecture rtl;
