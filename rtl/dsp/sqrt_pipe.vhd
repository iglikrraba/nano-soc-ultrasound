-- Pipelined radix-2 restoring integer square root, one result per clock.
--
-- Two instantiations of this entity are in the datapath (ADR-0002):
--
--   * DAS delay  : c_radicand_bits => 33, c_root_bits => 17
--                  (dx² + z² is UQ20.12, the root is Q10.6 samples)
--   * envelope   : c_radicand_bits => 37, c_root_bits => 19
--                  (I² + Q² at the 18-bit env_pre port; 18 significant root bits)
--
-- Recurrence, one 2-bit radicand pair per stage:
--
--   rem  <- rem*4 + pair                    (pair taken MSB-first from x)
--   trial<- root*4 + 1
--   if rem >= trial: rem <- rem - trial; root <- root*2 + 1
--   else           :                     root <- root*2
--
-- After c_root_bits stages ``rem`` is exactly ``x - root**2``, so rounding to
-- nearest is ``root + (rem > root)``: one comparator and one increment. A
-- multiplier for ``r*r`` would be one DSP block per lane for no reason.
--
-- Latency is c_root_bits + 1 clocks (17 recurrence stages + the rounding
-- register). Stage 0 is combinational, so there is no extra input register.
-- Throughput is one result per clock with no stalls; ``valid_in``/``valid_out``
-- mark the stream. ``y_floor`` is the truncating root, i.e. the value before
-- the rounding adder, exposed so it can be checked on its own.
--
-- Reset is synchronous, active-low. No inferred latches: every stage register is
-- assigned on every path, and stage 0 assigns every field combinationally.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity sqrt_pipe is
  generic (
    c_radicand_bits : natural := 33;   -- UQ20.12 for the DAS delay, 37 for the envelope
    c_root_bits     : natural := 17    -- Q10.6 samples; must be >= ceil(radicand/2)
  );
  port (
    clk       : in  std_logic;
    rst_n     : in  std_logic;                                   -- synchronous, active-low
    valid_in  : in  std_logic;
    x         : in  std_logic_vector(c_radicand_bits-1 downto 0);-- unsigned radicand
    valid_out : out std_logic;
    y_floor   : out std_logic_vector(c_root_bits-1 downto 0);    -- floor(sqrt(x))
    y         : out std_logic_vector(c_root_bits-1 downto 0)     -- round(sqrt(x))
  );
end entity sqrt_pipe;

architecture rtl of sqrt_pipe is

  -- The recurrence consumes 2*c_root_bits bits, most significant pair first. The
  -- radicand is right-aligned (zero-extended at the top when it is narrower), so
  -- the pairs are (x[32],x[31]), (x[30],x[29]), … (x[1],x[0]) — exactly
  -- ``(x >> 2*stage) & 3`` in host/ref_fixed.py. Left-aligning instead would
  -- multiply the radicand by two.
  constant c_pairs    : natural := 2 * c_root_bits;
  constant c_pad      : natural := c_pairs - c_radicand_bits;   -- zero bits on top
  -- rem < 2*root + 1, so rem*4 + pair needs c_root_bits + 3 bits at the widest
  -- stage; the subtraction result fits in c_root_bits + 2.
  constant c_rem_bits : natural := c_root_bits + 3;

  type stage_t is record
    radicand : unsigned(c_pairs-1 downto 0);      -- remaining pairs, consumed MSB-first
    remainder : unsigned(c_rem_bits-1 downto 0);   -- x_consumed - root**2
    root     : unsigned(c_root_bits-1 downto 0);
    valid    : std_logic;
  end record stage_t;

  constant c_idle : stage_t := (
    radicand => (others => '0'),
    remainder => (others => '0'),
    root     => (others => '0'),
    valid    => '0'
  );

  type pipe_t is array (0 to c_root_bits) of stage_t;
  signal p : pipe_t := (others => c_idle);

  signal valid_r : std_logic := '0';
  signal floor_r : unsigned(c_root_bits-1 downto 0) := (others => '0');
  signal round_r : unsigned(c_root_bits-1 downto 0) := (others => '0');

begin

  assert c_radicand_bits >= 2
    report "sqrt_pipe: c_radicand_bits must be at least 2"
    severity failure;
  assert c_pairs >= c_radicand_bits
    report "sqrt_pipe: c_root_bits must be at least ceil(c_radicand_bits / 2)"
    severity failure;

  -- Stage 0 is combinational: the radicand presented in this cycle is captured by
  -- the first recurrence stage on the next rising edge. c_pad zeros sit above it.
  p(0).radicand <= resize(unsigned(x), c_pairs);
  p(0).remainder <= (others => '0');
  p(0).root     <= (others => '0');
  p(0).valid    <= valid_in;

  gen_stage : for k in 1 to c_root_bits generate
    process (clk)
      variable rad_next  : unsigned(c_pairs-1 downto 0);
      variable rem_next  : unsigned(c_rem_bits-1 downto 0);
      variable trial     : unsigned(c_rem_bits-1 downto 0);
      variable root_next : unsigned(c_root_bits-1 downto 0);
      variable ge        : boolean;
    begin
      if rising_edge(clk) then
        if rst_n = '0' then
          p(k) <= c_idle;
        else
          rad_next := shift_left(p(k-1).radicand, 2);
          rem_next := shift_left(p(k-1).remainder, 2)
                      or resize(p(k-1).radicand(c_pairs-1 downto c_pairs-2),
                                c_rem_bits);
          trial    := shift_left(resize(p(k-1).root, c_rem_bits), 2)
                      or to_unsigned(1, c_rem_bits);
          ge := rem_next >= trial;
          if ge then
            rem_next  := rem_next - trial;
            root_next := shift_left(p(k-1).root, 1) or to_unsigned(1, c_root_bits);
          else
            root_next := shift_left(p(k-1).root, 1);
          end if;
          p(k) <= (radicand => rad_next, remainder => rem_next, root => root_next,
                   valid => p(k-1).valid);
        end if;
      end if;
    end process;
  end generate gen_stage;

  -- Round to nearest: rem = x - root**2 is exact here, so (r + 1/2)**2 <= x
  -- becomes rem > root with integers. Zero DSP blocks.
  process (clk)
  begin
    if rising_edge(clk) then
      if rst_n = '0' then
        valid_r <= '0';
        floor_r <= (others => '0');
        round_r <= (others => '0');
      else
        valid_r <= p(c_root_bits).valid;
        floor_r <= p(c_root_bits).root;
        if p(c_root_bits).remainder > resize(p(c_root_bits).root, c_rem_bits) then
          round_r <= p(c_root_bits).root + 1;
        else
          round_r <= p(c_root_bits).root;
        end if;
      end if;
    end if;
  end process;

  valid_out <= valid_r;
  y_floor   <= std_logic_vector(floor_r);
  y         <= std_logic_vector(round_r);

end architecture rtl;
