-- cocotb harness for sqrt_pipe: the three configurations the datapath uses.
--
--   u_das_round : ROOT_BITS => 17, RADICAND_BITS => 33, ROUND_TO_NEAREST => true
--                 the DAS delay sqrt, Q10.6 samples
--   u_das_trunc : the same widths with ROUND_TO_NEAREST => false, driven from
--                 the *same* input stream, so y == y_floor can be checked
--                 against the rounded instance cycle by cycle
--   u_env       : ROOT_BITS => 18, RADICAND_BITS => 37, ROUND_TO_NEAREST => true
--                 the envelope sqrt; |I|,|Q| <= 2^17 keeps the radicand <= 2^35,
--                 so 18 stages are exact and the rounded root stays 18 bits
--
-- Both DAS instances share clk, rst_n, valid_in and x: one stimulus, two
-- generic settings, directly comparable outputs.
library ieee;
use ieee.std_logic_1164.all;

entity tb_sqrt_pipe is
  port (
    clk             : in  std_logic;
    rst_n           : in  std_logic;

    das_valid_in    : in  std_logic;
    das_x           : in  std_logic_vector(32 downto 0);
    das_valid_out   : out std_logic;
    das_y_floor     : out std_logic_vector(16 downto 0);
    das_y           : out std_logic_vector(16 downto 0);

    trunc_valid_out : out std_logic;
    trunc_y_floor   : out std_logic_vector(16 downto 0);
    trunc_y         : out std_logic_vector(16 downto 0);

    env_valid_in    : in  std_logic;
    env_x           : in  std_logic_vector(36 downto 0);
    env_valid_out   : out std_logic;
    env_y_floor     : out std_logic_vector(17 downto 0);
    env_y           : out std_logic_vector(17 downto 0)
  );
end entity tb_sqrt_pipe;

architecture harness of tb_sqrt_pipe is
begin

  u_das_round : entity work.sqrt_pipe
    generic map (
      ROOT_BITS        => 17,
      RADICAND_BITS    => 33,
      ROUND_TO_NEAREST => true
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

  u_das_trunc : entity work.sqrt_pipe
    generic map (
      ROOT_BITS        => 17,
      RADICAND_BITS    => 33,
      ROUND_TO_NEAREST => false
    )
    port map (
      clk       => clk,
      rst_n     => rst_n,
      valid_in  => das_valid_in,
      x         => das_x,
      valid_out => trunc_valid_out,
      y_floor   => trunc_y_floor,
      y         => trunc_y
    );

  u_env : entity work.sqrt_pipe
    generic map (
      ROOT_BITS        => 18,
      RADICAND_BITS    => 37,
      ROUND_TO_NEAREST => true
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
