-- Test harness for sqrt_pipe: two instances at the two widths the datapath uses.
--
--   u_das : 33-bit radicand -> 17-bit root (Q10.6 samples, the DAS delay)
--   u_env : 37-bit radicand -> 19-bit root (I² + Q² envelope)
--
-- Both are driven independently in one simulation, so the generic widths and the
-- shared-core claim are exercised by the same testbench.
library ieee;
use ieee.std_logic_1164.all;

entity sqrt_pipe_harness is
  port (
    clk           : in  std_logic;
    rst_n         : in  std_logic;

    das_valid_in  : in  std_logic;
    das_x         : in  std_logic_vector(32 downto 0);
    das_valid_out : out std_logic;
    das_y_floor   : out std_logic_vector(16 downto 0);
    das_y         : out std_logic_vector(16 downto 0);

    env_valid_in  : in  std_logic;
    env_x         : in  std_logic_vector(36 downto 0);
    env_valid_out : out std_logic;
    env_y_floor   : out std_logic_vector(18 downto 0);
    env_y         : out std_logic_vector(18 downto 0)
  );
end entity sqrt_pipe_harness;

architecture harness of sqrt_pipe_harness is
begin

  u_das : entity work.sqrt_pipe
    generic map (
      c_radicand_bits => 33,
      c_root_bits     => 17
    )
    port map (
      clk       => clk,
      rst_n     => rst_n,
      valid_in  => das_valid_in,
      x         => das_x,
      valid_out => das_valid_out,
      y_floor   => das_y_floor,
      y         => das_y
    );

  u_env : entity work.sqrt_pipe
    generic map (
      c_radicand_bits => 37,
      c_root_bits     => 19
    )
    port map (
      clk       => clk,
      rst_n     => rst_n,
      valid_in  => env_valid_in,
      x         => env_x,
      valid_out => env_valid_out,
      y_floor   => env_y_floor,
      y         => env_y
    );

end architecture harness;
