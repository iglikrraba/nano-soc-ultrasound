-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- cpcw_pkg - shared types, widths and constants for the CPWC fabric.
--
-- One place for every width and Q format, so an entity port comment and
-- docs/architecture/cpcw-datapath.md cannot drift apart (AGENTS.md RTL
-- invariant 9). Nothing in this package is a magic number in an entity.
--
-- Sign convention: Qm.n is signed two's complement and occupies 1+m+n bits;
-- UQm.n is unsigned and occupies m+n bits. Rounding everywhere is
-- shift_right(v + 2**(s-1), s), i.e. ties toward +infinity.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

package cpcw_pkg is

    ---------------------------------------------------------------------------
    -- Array geometry (AGENTS.md invariant 4, ADR-0002 decision 2)
    ---------------------------------------------------------------------------
    constant C_LANES       : natural := 16;   -- parallel lanes
    constant C_LANES_LOG2  : natural := 4;    -- log2(C_LANES)
    constant C_CH_PER_LANE : natural := 8;    -- channels each lane owns
    constant C_CHANNELS    : natural := 128;  -- C_LANES * C_CH_PER_LANE
    constant C_CHANNELS_AW : natural := 7;    -- log2(C_CHANNELS)

    ---------------------------------------------------------------------------
    -- RF ring (AGENTS.md invariant 5)
    ---------------------------------------------------------------------------
    constant C_RING_SAMPLES : natural := 512;             -- samples per channel
    constant C_RING_ROWS    : natural := C_RING_SAMPLES / 2;  -- 256 Even/Odd rows
    constant C_RING_AW      : natural := 11;              -- {row[7:0], ch[2:0]}
    constant C_ROW_AW       : natural := 8;               -- Even/Odd row index
    constant C_CH_AW        : natural := 3;               -- channel in lane

    -- DMA record length per channel: n_ax = 1,792 samples (57.34 us, 11.5 %
    -- margin over the 1,538-sample worst case). This is the length the host
    -- writes into RF_POOL and the fabric reads back through the SAMPLES CSR;
    -- it is NOT the ring depth (C_RING_SAMPLES = 512). AGENTS.md invariant 5,
    -- ADR-0002 amendment, sw/include/us_csr_map.h US_SAMPLES_PER_CHANNEL.
    constant C_RECORD_SAMPLES : natural := 1792;

    ---------------------------------------------------------------------------
    -- Delay generation latency (cpcw-datapath.md "Pipeline")
    ---------------------------------------------------------------------------
    constant C_ROOT_BITS     : natural := 17;  -- r is UQ11.6
    constant C_SQRT_LATENCY  : natural := 18;  -- ROOT_BITS + 1 (rounding reg)
    constant C_TAP_LAG       : natural := 17;  -- LAG, not LATENCY
    -- Lane port cycle -> acc_24 (see the map in das_lane.vhd). Measured by
    -- build/tb/tb_das_lane: 600 contributions, bit-exact, 28 clocks.
    constant C_PIPE_LAT      : natural := 28;

    -- Lane alignment delay (Plan 3.4 timing fix): dx is registered before the
    -- |dx|*2F# multiply, so the tx/apod/ch/inside that ride beside the sqrt
    -- result are older than the radicand path. The line itself is a 32-word
    -- MLAB (native depth, 5-bit pointer), so any C_LANE_DELAY <= 31 costs the
    -- same three blocks per lane.
    --
    -- 20 = 18 (sqrt) + 1 (radix_2 is registered) + 1 (s_20 is registered),
    -- counted from the delay-line push, which happens one clock after the lane
    -- input. das_lane's header has the full n+k map.
    constant C_LANE_GEO_LAG   : natural := 2;
    constant C_LANE_DELAY     : natural := C_SQRT_LATENCY + C_LANE_GEO_LAG;
    constant C_LANE_DLY_DEPTH : natural := 32;

    -- tx_steer latency: two multiplier registers (signed_mul_pipe), the add, and
    -- the saturating output register. tx(t) belongs to the pixel whose xp was
    -- presented at t-4, so the xp/8-channel group must be launched this much
    -- ahead of tx (Phase-1 sequencer; xp is CSR-static in the current
    -- skeleton). See the header of das_array.vhd.
    constant C_TX_STEER_LAT   : natural := 4;

    ---------------------------------------------------------------------------
    -- Fixed-point formats (cpcw-datapath.md "Fixed-point formats")
    ---------------------------------------------------------------------------
    subtype t_rf      is signed(15 downto 0);   -- Q15.0  int16 RF sample
    subtype t_x_q6    is signed(15 downto 0);   -- Q9.6   lateral, samples
    subtype t_z_q6    is unsigned(15 downto 0); -- UQ10.6 depth, samples
    subtype t_dx_q6   is signed(16 downto 0);   -- Q10.6
    subtype t_absdx   is unsigned(15 downto 0); -- UQ10.6
    subtype t_radicand is unsigned(32 downto 0);-- UQ21.12  dx^2 + z^2
    subtype t_root    is unsigned(16 downto 0); -- UQ11.6  r
    subtype t_tx_q6   is signed(17 downto 0);   -- Q11.6  transmit leg
    subtype t_s_q6    is signed(18 downto 0);   -- signed sample index, 1/64
    subtype t_inv_z   is unsigned(17 downto 0); -- 2^22 / z_q6 (10 significant)
    subtype t_apod    is unsigned(15 downto 0); -- Q1.15
    subtype t_rf_i    is signed(18 downto 0);   -- Q15.3  interpolated sample
    subtype t_acc     is signed(31 downto 0);   -- Q26.6  per-angle accumulator
    subtype t_hilb    is signed(31 downto 0);   -- Q28.4  compounded accumulator

    constant C_TWO_FNUM_BITS : natural := 14;   -- 2*F# in 1/64 sample units
    subtype t_two_fnum is unsigned(C_TWO_FNUM_BITS-1 downto 0);

    constant C_APOD_ENTRIES : natural := 128;   -- row_apod shadow LUT depth
    constant C_APOD_AW      : natural := 7;     -- log2(C_APOD_ENTRIES)

    constant C_ROW_DEPTH    : natural := 768;   -- output rows per frame
    constant C_ROW_DEPTH_AW : natural := 10;    -- 768 -> 10-bit table address
    constant C_ROW_DEPTH_LOG2 : natural := 10;  -- log2 of the 1024-deep allocation
    constant C_COL_WIDTH    : natural := 256;   -- output pixels per row

    ---------------------------------------------------------------------------
    -- Row geometry table: per-row values consumed at pixel rate.
    --   [15:0]  z_q6       UQ10.6
    --   [33:16] inv_z      2^22/z, 18 bits
    --   [50:34] row_min    UQ12.6 first active tap
    --   [67:51] row_max    UQ12.6 last active tap
    --   [79:68] reserved / tx_delay_offset low 12 bits
    --   [95:80] row_gain   Q1.15 aperture normaliser (Milestone B)
    ---------------------------------------------------------------------------
    constant C_GEOM_BITS : natural := 96;
    subtype t_geom is std_logic_vector(C_GEOM_BITS-1 downto 0);

    ---------------------------------------------------------------------------
    -- Post-DAS (AGENTS.md invariant 6)
    ---------------------------------------------------------------------------
    constant C_HILB_TAPS    : natural := 15;
    constant C_HILB_ROWS    : natural := 16;   -- line-buffer row banks
    constant C_ENV_IN_BITS  : natural := 18;   -- clamped env_pre
    constant C_ENV_POW_BITS : natural := 37;   -- 2 * 18 x 18 + 1
    constant C_ENV_MAG_BITS : natural := 18;
    constant C_PIXEL_BITS   : natural := 8;

    ---------------------------------------------------------------------------
    -- AXI3 (AGENTS.md invariant 7, ADR-0002 invariant 2)
    ---------------------------------------------------------------------------
    constant C_AXI_DATA_BITS : natural := 64;
    constant C_AXI_ADDR_BITS : natural := 32;
    constant C_AXI_ID_BITS   : natural := 8;
    constant C_AXI_LEN_BITS  : natural := 4;    -- AXI3: max 16 beats

    -- 15-tap Type-III Hilbert, Q1.15, LS fit over [0.14, 0.43] cycles/sample.
    -- These are the *measured* coefficients from host/ref_fixed.py
    -- (hilbert_taps_q15): antisymmetric, zero at the centre and at every odd
    -- offset, so exactly eight non-zero taps and four DSP blocks.
    type t_hilb_coef is array (0 to C_HILB_TAPS-1) of signed(15 downto 0);
    constant C_HILB_COEF : t_hilb_coef := (
        0 => to_signed(  -634, 16),
        1 => to_signed(     0, 16),
        2 => to_signed( -2103, 16),
        3 => to_signed(     0, 16),
        4 => to_signed( -5530, 16),
        5 => to_signed(     0, 16),
        6 => to_signed(-20445, 16),
        7 => to_signed(     0, 16),
        8 => to_signed( 20445, 16),
        9 => to_signed(     0, 16),
       10 => to_signed(  5530, 16),
       11 => to_signed(     0, 16),
       12 => to_signed(  2103, 16),
       13 => to_signed(     0, 16),
       14 => to_signed(   634, 16)
    );

    -- Hann apodisation window, Q1.15, 64 entries (host/ref_fixed.py
    -- hann_apod_lut_q15). Precomputed per row with the row z-gain and written
    -- into the per-lane shadow LUTs, so the lane does one multiply, not two.
    type t_apod64 is array (0 to 63) of signed(15 downto 0);
    constant C_APOD64 : t_apod64 := (
        0 => to_signed(32767, 16),  1 => to_signed(32723, 16),
        2 => to_signed(32644, 16),  3 => to_signed(32526, 16),
        4 => to_signed(32369, 16),  5 => to_signed(32174, 16),
        6 => to_signed(31940, 16),  7 => to_signed(31669, 16),
        8 => to_signed(31361, 16),  9 => to_signed(31018, 16),
       10 => to_signed(30639, 16), 11 => to_signed(30225, 16),
       12 => to_signed(29778, 16), 13 => to_signed(29299, 16),
       14 => to_signed(28789, 16), 15 => to_signed(28249, 16),
       16 => to_signed(27681, 16), 17 => to_signed(27085, 16),
       18 => to_signed(26463, 16), 19 => to_signed(25817, 16),
       20 => to_signed(25149, 16), 21 => to_signed(24459, 16),
       22 => to_signed(23750, 16), 23 => to_signed(23023, 16),
       24 => to_signed(22280, 16), 25 => to_signed(21523, 16),
       26 => to_signed(20753, 16), 27 => to_signed(19973, 16),
       28 => to_signed(19184, 16), 29 => to_signed(18389, 16),
       30 => to_signed(17589, 16), 31 => to_signed(16786, 16),
       32 => to_signed(15981, 16), 33 => to_signed(15178, 16),
       34 => to_signed(14378, 16), 35 => to_signed(13583, 16),
       36 => to_signed(12794, 16), 37 => to_signed(12014, 16),
       38 => to_signed(11244, 16), 39 => to_signed(10487, 16),
       40 => to_signed( 9744, 16), 41 => to_signed( 9017, 16),
       42 => to_signed( 8308, 16), 43 => to_signed( 7618, 16),
       44 => to_signed( 6950, 16), 45 => to_signed( 6304, 16),
       46 => to_signed( 5682, 16), 47 => to_signed( 5086, 16),
       48 => to_signed( 4518, 16), 49 => to_signed( 3978, 16),
       50 => to_signed( 3468, 16), 51 => to_signed( 2989, 16),
       52 => to_signed( 2542, 16), 53 => to_signed( 2128, 16),
       54 => to_signed( 1749, 16), 55 => to_signed( 1406, 16),
       56 => to_signed( 1098, 16), 57 => to_signed(  827, 16),
       58 => to_signed(  593, 16), 59 => to_signed(  398, 16),
       60 => to_signed(  241, 16), 61 => to_signed(  123, 16),
       62 => to_signed(   44, 16), 63 => to_signed(    5, 16)
    );

    -- log2(1 + f) breakpoints, Q3.12, 65 entries over one octave
    -- (host/ref_fixed.py log2_lut_q12). The last entry is exactly 4096 so the
    -- piecewise-linear interpolation is continuous across octaves.
    type t_log2_lut is array (0 to 64) of unsigned(12 downto 0);
    constant C_LOG2_LUT : t_log2_lut := (
        to_unsigned(0, 13), to_unsigned(92, 13), to_unsigned(182, 13), to_unsigned(271, 13), to_unsigned(358, 13),
        to_unsigned(445, 13), to_unsigned(530, 13), to_unsigned(613, 13), to_unsigned(696, 13), to_unsigned(778, 13),
        to_unsigned(858, 13), to_unsigned(937, 13), to_unsigned(1016, 13), to_unsigned(1093, 13), to_unsigned(1169, 13),
        to_unsigned(1244, 13), to_unsigned(1319, 13), to_unsigned(1392, 13), to_unsigned(1465, 13), to_unsigned(1536, 13),
        to_unsigned(1607, 13), to_unsigned(1677, 13), to_unsigned(1746, 13), to_unsigned(1814, 13), to_unsigned(1882, 13),
        to_unsigned(1949, 13), to_unsigned(2015, 13), to_unsigned(2080, 13), to_unsigned(2145, 13), to_unsigned(2208, 13),
        to_unsigned(2272, 13), to_unsigned(2334, 13), to_unsigned(2396, 13), to_unsigned(2457, 13), to_unsigned(2518, 13),
        to_unsigned(2578, 13), to_unsigned(2637, 13), to_unsigned(2696, 13), to_unsigned(2754, 13), to_unsigned(2812, 13),
        to_unsigned(2869, 13), to_unsigned(2926, 13), to_unsigned(2982, 13), to_unsigned(3037, 13), to_unsigned(3092, 13),
        to_unsigned(3146, 13), to_unsigned(3200, 13), to_unsigned(3254, 13), to_unsigned(3307, 13), to_unsigned(3359, 13),
        to_unsigned(3412, 13), to_unsigned(3463, 13), to_unsigned(3514, 13), to_unsigned(3565, 13), to_unsigned(3615, 13),
        to_unsigned(3665, 13), to_unsigned(3715, 13), to_unsigned(3764, 13), to_unsigned(3812, 13), to_unsigned(3861, 13),
        to_unsigned(3908, 13), to_unsigned(3956, 13), to_unsigned(4003, 13), to_unsigned(4050, 13), to_unsigned(4096, 13)
    );

    -- Lane vector types, so a 16-lane array is a port list rather than a
    -- generate loop over 16 separate entities in every consumer.
    type t_rf_arr   is array (0 to C_LANES-1) of t_rf;
    type t_tap_arr  is array (0 to C_LANES-1) of unsigned(8 downto 0);
    type t_charr    is array (0 to C_LANES-1) of unsigned(C_CH_AW-1 downto 0);
    type t_acc_arr  is array (0 to C_LANES-1) of t_acc;
    type t_ndx_arr  is array (0 to C_LANES-1) of unsigned(C_APOD_AW-1 downto 0);
    type t_apod_arr is array (0 to C_LANES-1) of t_apod;
    type t_x_arr    is array (0 to C_LANES-1) of t_x_q6;
    type t_hilb_arr is array (0 to C_HILB_ROWS-1) of t_hilb;

    -- Q2.21 steering coefficient per angle (ADR-0003 amendment 2026-11-19).
    -- Five entries because ANGLE_COS_SIN holds N_pw <= 5 pairs; the frame-start
    -- shadow (A4) copies all five so a mid-frame CSR write cannot steer the
    -- rows that are still to come.
    constant C_ANGLES_MAX : natural := 5;
    subtype t_q21 is signed(23 downto 0);          -- Q2.21 steer coefficient
    type t_q21_arr is array (0 to C_ANGLES_MAX-1) of t_q21;

    ---------------------------------------------------------------------------
    -- Helpers. Two's-complement rounding, ties toward +infinity.
    ---------------------------------------------------------------------------
    function round_shift (v : signed; s : natural) return signed;
    function saturate     (v : signed; w : natural) return signed;

end package cpcw_pkg;

package body cpcw_pkg is

    function round_shift (v : signed; s : natural) return signed is
        variable w : signed(v'length downto 0);
    begin
        if s = 0 then
            return v;
        end if;
        w := resize(v, v'length + 1) + to_signed(2**(s-1), v'length + 1);
        return resize(shift_right(w, s), v'length);
    end function round_shift;

    -- Symmetric clamp to a signed w-bit field. Used by env_pre (18 bits) so a
    -- mis-programmed gain shift clips instead of wrapping (Plan 2.5).
    --
    -- `hi` is 0 followed by w-1 ones. It used to be `not ones`, which is
    -- all-zero for a *signed* value (i.e. 0), so every positive input clamped
    -- to zero and only the negative rail survived. Proved with a probe before
    -- the fix: saturate(to_signed(7, 51), 32) returned 0, and the same call is
    -- what silenced q_out, rf_i and env_pre.
    function saturate (v : signed; w : natural) return signed is
        variable ones : signed(w-1 downto 0);
        variable hi   : signed(w-1 downto 0);
        variable lo   : signed(w-1 downto 0);
        variable r    : signed(w-1 downto 0);
    begin
        ones := (others => '1');
        hi  := '0' & ones(w-2 downto 0);      -- 2**(w-1) - 1
        lo  := shift_left(ones, w-1);         -- -2**(w-1)
        if v > hi then
            r := hi;
        elsif v < lo then
            r := lo;
        else
            r := resize(v, w);
        end if;
        return r;
    end function saturate;

end package body cpcw_pkg;
