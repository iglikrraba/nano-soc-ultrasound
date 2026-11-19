-- Pipelined radix-2 integer square root, one result per clock, zero DSP blocks.
--
-- Two instances are in the datapath (ADR-0002):
--
--   * DAS delay : ROOT_BITS => 17, RADICAND_BITS => 33
--                 (dx² + z² is UQ20.12; the root is Q10.6 samples)
--   * envelope  : ROOT_BITS => 18, RADICAND_BITS => 37
--                 (I² + Q²; with |I|,|Q| <= 2^17 the radicand is <= 2^35)
--
-- Recurrence, one radicand pair per stage, most significant pair first:
--
--   rem   <- rem*4 + pair                 (pair taken from the radicand, MSB first)
--   trial <- root*4 + 1
--   if rem >= trial: rem <- rem - trial; root <- root*2 + 1
--   else           :                     root <- root*2
--
-- The remainder is kept non-negative (the restoring form). A sign-only
-- "non-restoring" digit selection needs a normalised radicand; dx² + z² is not
-- normalised — the near field has leading zero pairs — and a sign-only rule
-- miscounts on them. The conditional restore is one 2:1 mux on the remainder
-- register and no DSP. ``host/ref_fixed.py`` implements the same recurrence and
-- is the oracle for the vector file.
--
-- After ROOT_BITS stages ``rem`` is exactly ``x - root**2``, so rounding to
-- nearest is ``root + (rem > root)``: one comparator and one increment. The
-- increment is suppressed when the root is all ones: ``x = 2**(2*ROOT_BITS)-1``
-- rounds to ``2**ROOT_BITS``, one bit past the port, so the output saturates at
-- ``2**ROOT_BITS - 1`` instead of wrapping to zero. A multiplier for ``r*r``
-- would be one DSP block per lane for nothing.
--
-- Latency is ROOT_BITS + 1 clocks (ROOT_BITS recurrence stages plus the
-- rounding/output register). Stage 0 is combinational, so there is no separate
-- input register. Throughput is one result per clock with no stalls;
-- ``valid_in``/``valid_out`` mark the stream. ``y_floor`` is the value before
-- the rounding adder, so it is always ``floor(sqrt(x))``; with
-- ``ROUND_TO_NEAREST = false`` both outputs are the floor and the increment is
-- not built.
--
-- Legal radicand: the root needs ROOT_BITS bits, so the recurrence consumes
-- 2*ROOT_BITS radicand bits. When RADICAND_BITS exceeds that (37 vs 18 stages),
-- the bits above 2*ROOT_BITS are outside the contract and must be zero; the
-- envelope range guarantees it (2^35 < 2^36). A simulation-only check fires if
-- a valid input violates it.
--
-- Reset is synchronous, active-low, and clears every pipeline stage, so the
-- first valid_out after reset depends only on the number of cycles since
-- reset. No inferred latches: every stage register is assigned on every path
-- and stage 0 assigns every field combinationally.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity sqrt_pipe is
  generic (
    ROOT_BITS        : positive := 17;   -- output bits, one recurrence stage each
    RADICAND_BITS    : positive := 33;   -- input bits; the root is exact up to 2*ROOT_BITS
    ROUND_TO_NEAREST : boolean  := true  -- true: y = round(sqrt(x)); false: y = y_floor
  );
  port (
    clk       : in  std_logic;                                      -- 100 MHz fabric clock
    rst_n     : in  std_logic;                                      -- synchronous, active-low
    valid_in  : in  std_logic;
    x         : in  std_logic_vector(RADICAND_BITS-1 downto 0);     -- unsigned radicand
    valid_out : out std_logic;                                      -- ROOT_BITS+1 clocks after valid_in
    y_floor   : out std_logic_vector(ROOT_BITS-1 downto 0);         -- floor(sqrt(x))
    y         : out std_logic_vector(ROOT_BITS-1 downto 0)          -- round(sqrt(x)) when enabled
  );
end entity sqrt_pipe;

architecture rtl of sqrt_pipe is

  -- The recurrence consumes 2*ROOT_BITS bits, most significant pair first.
  constant C_PAIRS : natural := 2 * ROOT_BITS;

  -- rem < 2*root + 1 <= 2^(k+1), so the widened remainder 4*rem + pair stays
  -- below 2^(ROOT_BITS+2) and ROOT_BITS + 2 bits hold every stage. The same
  -- width holds 4*root + 1, the trial, and the final x - root**2.
  constant C_REM_BITS : natural := ROOT_BITS + 2;

  -- Right-align the radicand in the 2*ROOT_BITS-bit recurrence field, or take
  -- its low 2*ROOT_BITS bits when the port is wider (37 -> 18 envelope): the
  -- out-of-contract high bits are checked separately.
  function low_bits (v : unsigned; n : positive) return unsigned is
    variable r : unsigned(n-1 downto 0);
  begin
    if v'length >= n then
      r := v(n-1 downto 0);
    else
      r := resize(v, n);
    end if;
    return r;
  end function low_bits;

  type stage_t is record
    radicand  : unsigned(C_PAIRS-1 downto 0);       -- pairs not yet consumed
    remainder : unsigned(C_REM_BITS-1 downto 0);    -- x_consumed - root**2, >= 0
    root      : unsigned(ROOT_BITS-1 downto 0);
    valid     : std_logic;
  end record stage_t;

  constant C_IDLE : stage_t := (
    radicand  => (others => '0'),
    remainder => (others => '0'),
    root      => (others => '0'),
    valid     => '0'
  );

  type pipe_t is array (0 to ROOT_BITS) of stage_t;
  signal p : pipe_t := (others => C_IDLE);

  signal valid_r : std_logic := '0';
  signal floor_r : unsigned(ROOT_BITS-1 downto 0) := (others => '0');
  signal round_r : unsigned(ROOT_BITS-1 downto 0) := (others => '0');

begin

  -- Stage 0 is combinational: the radicand presented this cycle is captured by
  -- the first recurrence stage on the next rising edge.
  p(0).radicand  <= low_bits(unsigned(x), C_PAIRS);
  p(0).remainder <= (others => '0');
  p(0).root      <= (others => '0');
  p(0).valid     <= valid_in;

  gen_stage : for k in 1 to ROOT_BITS generate
    process (clk)
      variable rad_next  : unsigned(C_PAIRS-1 downto 0);
      variable rem_next  : unsigned(C_REM_BITS-1 downto 0);
      variable trial     : unsigned(C_REM_BITS-1 downto 0);
      variable root_next : unsigned(ROOT_BITS-1 downto 0);
    begin
      if rising_edge(clk) then
        if rst_n = '0' then
          p(k) <= C_IDLE;
        else
          rad_next := shift_left(p(k-1).radicand, 2);
          rem_next := shift_left(p(k-1).remainder, 2)
                      or resize(p(k-1).radicand(C_PAIRS-1 downto C_PAIRS-2),
                                C_REM_BITS);
          trial    := shift_left(resize(p(k-1).root, C_REM_BITS), 2)
                      or to_unsigned(1, C_REM_BITS);
          if rem_next >= trial then
            rem_next  := rem_next - trial;
            root_next := shift_left(p(k-1).root, 1) or to_unsigned(1, ROOT_BITS);
          else
            root_next := shift_left(p(k-1).root, 1);
          end if;
          p(k) <= (radicand  => rad_next,
                   remainder => rem_next,
                   root      => root_next,
                   valid     => p(k-1).valid);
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
        valid_r <= p(ROOT_BITS).valid;
        floor_r <= p(ROOT_BITS).root;
        if ROUND_TO_NEAREST and
           (p(ROOT_BITS).remainder > resize(p(ROOT_BITS).root, C_REM_BITS)) and
           (p(ROOT_BITS).root /= (p(ROOT_BITS).root'range => '1')) then
          round_r <= p(ROOT_BITS).root + 1;
        else
          round_r <= p(ROOT_BITS).root;
        end if;
      end if;
    end if;
  end process;

  -- Simulation-only contract check for the wider port: the bits above the
  -- 2*ROOT_BITS recurrence field are not part of the root.
  gen_out_of_range : if RADICAND_BITS > C_PAIRS generate
    process (clk)
    begin
      if rising_edge(clk) then
        if rst_n = '1' and valid_in = '1' then
          assert unsigned(x(RADICAND_BITS-1 downto C_PAIRS)) = 0
            report "sqrt_pipe: radicand above 2*ROOT_BITS is outside the contract"
            severity failure;
        end if;
      end if;
    end process;
  end generate gen_out_of_range;

  valid_out <= valid_r;
  y_floor   <= std_logic_vector(floor_r);
  y         <= std_logic_vector(round_r);

end architecture rtl;
