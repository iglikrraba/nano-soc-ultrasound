-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- cpcw_sequencer - the autonomous CPWC frame engine.
--
-- One armed frame walks N_pw angles.  Per angle it starts the F2S_0 RF reader
-- for that angle's 448 KiB slice and consumes it row by row: the reader's
-- two-sided watermark decides when output row z's last active tap is resident,
-- the 16-lane array emits 256 pixels, and the result is either compounded in
-- the int32 accumulator (F2S_1 read, F2S_2 write) or, on the final angle, run
-- through the Hilbert/envelope/log chain and written to PIXEL_POOL (F2S_2,
-- uint8).  Since ADR-0003 amendment 2026-12-12 (A1) the final angle writes the
-- accumulator too, so ACC_POOL holds the full N_pw-angle compound.
--
-- Contract points, each one a place this block is deliberately strict:
--
--   * row_geom_table and the per-lane Hann shadow LUT are set up for row z
--     *before* row z is launched.  The LUT is the row window hann[i]*z_gain,
--     expanded from row_geom[95:80], and broadcast to all 16 lanes with
--     `apod_all` (64 clocks, not 1024).
--   * xp is launched four clocks before the ch=0..7 group: `xp_tx` selects
--     pcol+1 during beats 4..7, so tx_steer's four-register latency lands the
--     transmit leg on the same pixel the lanes are processing.
--   * the F2S_0 reader is never allowed to run past floor(row_min)+511; its
--     own `row_ready` is the launch condition for row z.
--   * the F2S_1 accumulator read of angle a+1 does not start until the final
--     ACC_POOL BRESP of angle a returned (`f2s2_done`), the BVALID barrier.
--   * *intra*-angle, the accumulator round trip is overlapped with the DAS
--     compute (ADR-0002 Amendment 7): `acc_mem` and the result rows are
--     ping-ponged, row z+1's F2S_1 read and row z's F2S_2 write run while the
--     lanes form row z, and only the inter-angle barrier is serialised.
--   * the final angle puts *both* F2S_2 streams in one 2,048-clock row slot:
--     the accumulator row (128 beats) drains, then the pixel row (32 beats).
--     One arbiter owns the port, grants the accumulator first, and starts a
--     pixel row only with no accumulator row queued or in flight, so the two
--     streams never interleave.
--   * the last 7 pixel rows come from a zero flush (input rows 768..774), so
--     output row 767 is a full centred-Hilbert window and FRAME_DONE fires
--     strictly after its final PIXEL_POOL BRESP.
--   * RF/ACC/PIX bases, N_pw, GAIN_SHIFT, LOG_REF_PEAK and the element
--     geometry are latched on the arm pulse; a register write during a frame
--     therefore cannot tear it (ADR-0003 2.1).  The accumulator base gets the
--     (FRAME_SEQ & 1) bank offset there too (A2), and ANGLE_COS_SIN/LOG_MODE
--     are shadowed in cpcw_core for the same reason (A4).
--   * CONTROL.SOFT_RESET is a *drained* abort (A3): stop issuing, keep the
--     writers fed (zeros for the tail of an abandoned row), wait until all
--     three masters are off the bus, then clear the FSM, `err_r` and the DMA
--     engines' sticky errors.  The datapath is not reset.
--
-- The reader/writer handshakes are level-valid: this block never assumes a
-- store has drained, it waits for the engine's own completion pulse.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;
use work.cpcw_defaults_pkg.all;

entity cpcw_sequencer is
    port (
        clk        : in  std_logic;
        rst_n      : in  std_logic;

        -- ------------------------------------------------------------------
        -- CSR configuration (latched on the arm pulse)
        -- ------------------------------------------------------------------
        enable      : in  std_logic;
        start       : in  std_logic;                    -- one-clock arm
        soft_reset  : in  std_logic;                    -- one-clock drained abort
        n_pw        : in  unsigned(2 downto 0);
        gain_shift  : in  unsigned(4 downto 0);
        log_ref     : in  unsigned(17 downto 0);
        x_first     : in  t_x_arr;
        pitch_q6    : in  t_x_q6;
        two_fnum    : in  t_two_fnum;
        rf_pool     : in  unsigned(31 downto 0);
        acc_pool    : in  unsigned(31 downto 0);
        pix_pool    : in  unsigned(31 downto 0);

        -- Angle coefficient mux: the CSR block selects the Q2.21 pair.
        angle_sel   : out unsigned(2 downto 0);
        cos_q21     : in  signed(23 downto 0);
        sin_q21     : in  signed(23 downto 0);

        -- Latched datapath controls (stable for the whole frame)
        gain_lat      : out unsigned(4 downto 0);
        log_ref_lat   : out unsigned(17 downto 0);
        x_first_lat   : out t_x_arr;
        pitch_lat     : out t_x_q6;
        two_fnum_lat  : out t_two_fnum;

        -- Number of output rows this run produces (768 in production; a
        -- scaled cocotb smoke test drives fewer, the geometry ROM is indexed
        -- from row 0 either way).
        rows_cfg    : in  unsigned(10 downto 0) := to_unsigned(C_ROW_DEPTH, 11);
        -- Output columns (256 in production; a scaled cocotb run uses fewer).
        cols_cfg    : in  unsigned(8 downto 0) := to_unsigned(C_COL_WIDTH, 9);

        -- Row geometry table
        geom_rd_row : out unsigned(C_ROW_DEPTH_AW-1 downto 0);
        geom_rd     : in  t_geom;

        -- Per-lane Hann shadow LUT
        apod_we     : out std_logic;
        apod_all    : out std_logic;
        apod_lane   : out unsigned(C_LANES_LOG2-1 downto 0);
        apod_addr   : out unsigned(C_APOD_AW-1 downto 0);
        apod_data   : out t_apod;

        -- Pixel engine (das_array + tx_steer).  The array free-runs; the
        -- sequencer only defines the channel phase and the pixel geometry.
        row_start   : out std_logic;
        xp_tx       : out t_x_q6;
        xp_das      : out t_x_q6;
        z_tx        : out t_z_q6;
        z_row       : out t_z_q6;
        inv_z_row   : out t_inv_z;
        pixel_acc   : in  t_acc;
        pixel_valid : in  std_logic;

        -- F2S_0 RF reader (256 B row, c_row_shift = 8)
        f2s0_start    : out std_logic;
        f2s0_base     : out unsigned(31 downto 0);
        f2s0_rows     : out unsigned(11 downto 0);
        f2s0_row_min  : out unsigned(16 downto 0);
        f2s0_row_max  : out unsigned(16 downto 0);
        f2s0_row_ready: in  std_logic;
        f2s0_done     : in  std_logic;
        f2s0_busy     : in  std_logic;
        f2s0_axi_idle : in  std_logic := '1';
        f2s0_err      : in  std_logic;
        fill_rst      : out std_logic;

        -- F2S_1 accumulator reader (1 KiB row, c_row_shift = 10)
        f2s1_start  : out std_logic;
        f2s1_base   : out unsigned(31 downto 0);
        f2s1_dout   : in  std_logic_vector(63 downto 0);
        f2s1_dvalid : in  std_logic;
        f2s1_done   : in  std_logic;
        f2s1_busy   : in  std_logic := '0';
        f2s1_axi_idle : in std_logic := '1';
        f2s1_err    : in  std_logic;

        -- Drain-latched abort to all three DMA engines (A3). One clock wide,
        -- asserted only when nothing is on the bus.
        dma_clr     : out std_logic;

        -- F2S_2 dual-stream writer
        f2s2_start   : out std_logic;
        f2s2_is_pixel: out std_logic;
        f2s2_base    : out unsigned(31 downto 0);
        f2s2_bytes   : out unsigned(19 downto 0);
        f2s2_din     : out std_logic_vector(63 downto 0);
        f2s2_dbytes  : out unsigned(3 downto 0);
        f2s2_dvalid  : out std_logic;
        f2s2_dready  : in  std_logic;
        f2s2_done    : in  std_logic;
        f2s2_busy    : in  std_logic;
        f2s2_err     : in  std_logic;

        -- Post-DAS input (final angle): line-buffer write port
        post_we     : out std_logic;
        post_fir_en : out std_logic;
        post_col    : out unsigned(7 downto 0);
        post_row    : out unsigned(3 downto 0);
        post_data   : out t_hilb;

        -- Packed uint8 beats from the log2 pipeline
        px_beat     : in  std_logic_vector(63 downto 0);
        px_valid    : in  std_logic;

        -- Status
        frame_start : out std_logic;
        frame_done  : out std_logic;
        frame_seq   : out unsigned(15 downto 0);
        angle_seq   : out unsigned(2 downto 0);
        busy        : out std_logic;
        err         : out std_logic;
        dbg_state   : out unsigned(4 downto 0);
        dbg_pix_l   : out unsigned(31 downto 0);
        dbg_pix_base: out unsigned(31 downto 0);
        dbg_pix_en  : out std_logic;
        dbg_pix_row : out unsigned(9 downto 0);
        dbg_pbuf_n  : out unsigned(5 downto 0);
        dbg_pix_all : out std_logic;
        dbg_pw_state: out unsigned(1 downto 0);
        dbg_pix_fed : out unsigned(5 downto 0);
        dbg_px_beats: out unsigned(9 downto 0);
        dbg_pcol    : out unsigned(7 downto 0);
        dbg_rf_l    : out unsigned(31 downto 0);
        dbg_f2s0_base : out unsigned(31 downto 0);
        dbg_pacc_min : out signed(31 downto 0);
        dbg_pacc_max : out signed(31 downto 0)
    );
end entity cpcw_sequencer;

architecture rtl of cpcw_sequencer is

    type t_state is (
        IDLE, CLEAR, ANGLE_SETUP, ANGLE_PRE, ANGLE_PRE2, ROW_GEOM, ROW_WAIT,
        APOD_LOAD, ROW_RUN, ROW_DRAIN, ROW_NEXT, ANGLE_END, FLUSH, FRAME_END,
        ABORT
    );
    signal state : t_state := IDLE;

    type t_pw_state is (P_IDLE, P_FEED, P_WAIT);
    signal pw_state : t_pw_state := P_IDLE;

    constant C_ANGLE_STRIDE : unsigned(31 downto 0) := to_unsigned(16#00070000#, 32);
    constant C_ACC_ROW      : unsigned(31 downto 0) := to_unsigned(1024, 32);
    constant C_PIX_ROW      : unsigned(31 downto 0) := to_unsigned(256, 32);
    -- ACC0 -> ACC1 offset (ADR-0003 amendment 2026-12-12, A2). It is the
    -- distance between the two documented bases (0x586000 - 0x460000), NOT one
    -- bank size: ACC1 sits after the pixel banks and the Core 1 tables, so
    -- adding 0xC0000 to ACC0 would land inside PIX_A.
    constant C_ACC_BANK     : unsigned(31 downto 0) := to_unsigned(16#00126000#, 32);

    -- Latched frame configuration
    signal npw_l    : unsigned(2 downto 0) := to_unsigned(1, 3);
    signal gain_l   : unsigned(4 downto 0) := (others => '0');
    signal log_l    : unsigned(17 downto 0) := (others => '0');
    signal rf_l     : unsigned(31 downto 0) := (others => '0');
    signal acc_l    : unsigned(31 downto 0) := (others => '0');
    signal pix_l    : unsigned(31 downto 0) := (others => '0');
    signal xf_l     : t_x_arr := C_DEFAULT_X_FIRST;
    signal pitch_l  : t_x_q6 := C_DEFAULT_PITCH_Q6;
    signal fnum_l   : t_two_fnum := C_DEFAULT_TWO_FNUM;

    -- Frame / angle / row position
    signal frame_active : std_logic := '0';
    signal angle_i      : unsigned(2 downto 0) := (others => '0');
    signal row_i        : unsigned(C_ROW_DEPTH_AW-1 downto 0) := (others => '0');
    signal seq_cnt      : unsigned(15 downto 0) := (others => '0');

    -- Row geometry latched for the row in flight
    signal g_z     : t_z_q6 := (others => '0');
    signal g_invz  : t_inv_z := (others => '0');
    signal g_rmin  : unsigned(16 downto 0) := (others => '0');
    signal g_rmax  : unsigned(16 downto 0) := (others => '0');
    signal g_gain  : unsigned(15 downto 0) := (others => '0');

    -- Pixel engine counters.  pcol/pbeat describe the pixel presented to the
    -- lanes; out_col counts the pixels that come back out of the pipeline.
    -- das_run is internal: the array free-runs, this only bounds the number of
    -- pixel groups the sequencer presents for a row.
    signal das_run  : std_logic := '0';
    signal pcol     : unsigned(7 downto 0) := (others => '0');
    signal pbeat    : unsigned(2 downto 0) := (others => '0');
    signal out_col  : unsigned(7 downto 0) := (others => '0');
    signal out_count: unsigned(8 downto 0) := (others => '0');
    signal mask_cnt : unsigned(5 downto 0) := (others => '0');
    signal counted  : std_logic;
    signal pacc_min : signed(31 downto 0) := (others => '1');
    signal pacc_max : signed(31 downto 0) := (others => '0');

    -- One-cycle-later combine stage (registered accumulator read aligns here)
    signal pv_d    : std_logic := '0';
    signal pa_d    : t_acc := (others => '0');
    signal oc_d    : unsigned(7 downto 0) := (others => '0');

    -- Accumulator row buffer: 256 x 64 bit = two 128-beat banks.  Bank
    -- `acc_bank` is the row the lanes are compounding; bank `pf_bank` is the
    -- row F2S_1 is prefetching, so the read round trip runs under the compute.
    type t_pair_mem is array (0 to 255) of std_logic_vector(63 downto 0);
    signal acc_mem : t_pair_mem := (others => (others => '0'));
    attribute ramstyle : string;
    attribute ramstyle of acc_mem : signal is "M10K";
    signal acc_wr_en   : std_logic := '0';
    signal acc_wr_addr : unsigned(7 downto 0) := (others => '0');
    signal acc_wr_data : std_logic_vector(63 downto 0) := (others => '0');
    signal acc_rd_addr : unsigned(7 downto 0) := (others => '0');
    signal acc_rd_q    : std_logic_vector(63 downto 0) := (others => '0');

    -- Per-row int32 result buffer for the ACC_POOL write, one 128-word bank
    -- per ping-pong phase.  The combine writes bank `acc_bank` while the
    -- writer drains bank `aw_bank`.
    type t_word_mem is array (0 to 255) of t_acc;
    signal row_even : t_word_mem := (others => (others => '0'));
    signal row_odd  : t_word_mem := (others => (others => '0'));
    attribute ramstyle of row_even : signal is "M10K";
    attribute ramstyle of row_odd  : signal is "M10K";
    signal rowe_we   : std_logic := '0';
    signal rowe_addr : unsigned(7 downto 0) := (others => '0');
    signal rowe_data : t_acc := (others => '0');
    signal rowo_we   : std_logic := '0';
    signal rowo_addr : unsigned(7 downto 0) := (others => '0');
    signal rowo_data : t_acc := (others => '0');
    signal accw_addr : unsigned(7 downto 0) := (others => '0');
    signal rowe_out  : t_acc := (others => '0');
    signal rowo_out  : t_acc := (others => '0');

    -- Pixel beat FIFO (decouples the free-running log pipeline from AXI)
    type t_beat_fifo is array (0 to 31) of std_logic_vector(63 downto 0);
    signal pbuf   : t_beat_fifo := (others => (others => '0'));
    signal pbuf_wp: unsigned(4 downto 0) := (others => '0');
    signal pbuf_rp: unsigned(4 downto 0) := (others => '0');
    signal pbuf_n : unsigned(5 downto 0) := (others => '0');
    signal pbuf_ovf : std_logic := '0';
    signal px_beats : unsigned(9 downto 0) := (others => '0');

    -- Pixel writer
    signal pix_en      : std_logic := '0';
    signal pix_row     : unsigned(9 downto 0) := (others => '0');
    signal pix_fed     : unsigned(5 downto 0) := (others => '0');
    signal pix_all_done: std_logic := '0';
    signal pix_start   : std_logic := '0';
    signal pix_base    : unsigned(31 downto 0) := (others => '0');
    signal pix_din     : std_logic_vector(63 downto 0) := (others => '0');
    signal pix_dvalid  : std_logic := '0';

    -- Drain-latched abort (A3)
    signal abort_run   : std_logic := '0';
    signal dma_clr_r   : std_logic := '0';

    -- F2S_2 ownership: exactly one of the two writers owns the port, and the
    -- hand-off happens only at a drained boundary (ADR-0003 §5, A1).
    signal acc_go      : std_logic;
    signal pix_go      : std_logic;
    signal port_owner_pix : std_logic;

    -- ACC writer: streaming feed + intra-angle bank ping-pong
    type t_aw_state is (AW_IDLE, AW_FEED);
    type t_res_base is array (0 to 1) of unsigned(31 downto 0);
    signal aw_state    : t_aw_state := AW_IDLE;
    signal aw_bank     : unsigned(0 downto 0) := (others => '0');
    signal aw_next     : unsigned(0 downto 0) := (others => '0');
    signal aw_rd_cnt   : unsigned(7 downto 0) := (others => '0');
    signal aw_mv       : std_logic := '0';
    signal sk0         : std_logic_vector(63 downto 0) := (others => '0');
    signal sk1         : std_logic_vector(63 downto 0) := (others => '0');
    signal sk_n        : unsigned(1 downto 0) := (others => '0');
    signal aw_outstanding : std_logic := '0';
    signal res_pending : std_logic_vector(1 downto 0) := (others => '0');
    signal res_base    : t_res_base := (others => (others => '0'));
    signal res_we      : std_logic := '0';
    signal res_bank_w  : unsigned(0 downto 0) := (others => '0');
    signal res_base_w  : unsigned(31 downto 0) := (others => '0');
    signal acc_bank    : unsigned(0 downto 0) := (others => '0');
    signal pf_bank     : unsigned(0 downto 0) := (others => '0');
    signal pf_beat     : unsigned(6 downto 0) := (others => '0');
    signal pf_done     : std_logic := '0';
    signal need_rd     : std_logic;

    -- ACC writer command/feed ports
    signal accw_start  : std_logic := '0';
    signal accw_base   : unsigned(31 downto 0) := (others => '0');
    signal accw_din    : std_logic_vector(63 downto 0) := (others => '0');
    signal accw_dvalid : std_logic := '0';

    -- F2S_2 final mux (one driver for the entity outputs)
    signal f2s2_din_m  : std_logic_vector(63 downto 0) := (others => '0');
    signal f2s2_dby_m  : unsigned(3 downto 0) := (others => '0');
    signal f2s2_dv_m   : std_logic := '0';

    -- Apodisation expansion
    signal apod_i    : unsigned(5 downto 0) := (others => '0');
    signal row_gain_l: unsigned(15 downto 0) := (others => '0');

    -- Line-buffer clear counter
    signal clr_col  : unsigned(7 downto 0) := (others => '0');
    signal clr_bank : unsigned(3 downto 0) := (others => '0');

    -- Flush counter (rows 768..774)
    signal fl_row : unsigned(2 downto 0) := (others => '0');
    signal fl_col : unsigned(7 downto 0) := (others => '0');

    -- Generic settle counter
    signal wait_cnt : unsigned(3 downto 0) := (others => '0');

    signal err_r : std_logic := '0';
    signal last_rmax : unsigned(16 downto 0) := (others => '0');
    signal pix_row_bytes : unsigned(31 downto 0);
    signal cols_beats : unsigned(5 downto 0);

    -- Pixel combine result at the registered stage
    signal acc_word : t_acc;
    signal last_ang : std_logic;

begin

    ---------------------------------------------------------------------------
    -- Datapath controls that are pure muxes on the counters.
    ---------------------------------------------------------------------------
    angle_sel  <= angle_i when frame_active = '1' else to_unsigned(0, 3);
    gain_lat     <= gain_l;
    log_ref_lat  <= log_l;
    x_first_lat  <= xf_l;
    pitch_lat    <= pitch_l;
    two_fnum_lat <= fnum_l;

    -- Pixel position presented to the lanes.  pcol selects one of the 256
    -- lateral grid points from the generated ROM; tx_steer sees pcol+1 in
    -- beats 4..7 so its 4-clock latency lands on the same pixel.
    xp_das <= C_X_GRID_Q6(to_integer(pcol));
    xp_tx  <= C_X_GRID_Q6(0) when (pcol = 255 and pbeat(2) = '1') else
              C_X_GRID_Q6(to_integer(pcol + 1)) when pbeat(2) = '1' else
              C_X_GRID_Q6(to_integer(pcol));
    z_row  <= g_z;
    z_tx   <= g_z + 1 when (pcol = 255 and pbeat(2) = '1') else g_z;
    inv_z_row <= g_invz;

    f2s0_row_min <= g_rmin;
    f2s0_row_max <= g_rmax;

    -- Registered accumulator read: address is the column of the pixel that
    -- will be combined next cycle, so `acc_rd_q` and `oc_d` line up.  The bank
    -- is the row being computed, never the row being prefetched.
    acc_rd_addr <= acc_bank & out_col(7 downto 1);

    process (clk)
    begin
        if rising_edge(clk) then
            if acc_wr_en = '1' then
                acc_mem(to_integer(acc_wr_addr)) <= acc_wr_data;
            end if;
            acc_rd_q <= acc_mem(to_integer(acc_rd_addr));

            if rowe_we = '1' then
                row_even(to_integer(rowe_addr)) <= rowe_data;
            end if;
            if rowo_we = '1' then
                row_odd(to_integer(rowo_addr)) <= rowo_data;
            end if;
            rowe_out <= row_even(to_integer(accw_addr));
            rowo_out <= row_odd(to_integer(accw_addr));
        end if;
    end process;

    acc_word <= signed(acc_rd_q(31 downto 0)) when oc_d(0) = '0' else
                signed(acc_rd_q(63 downto 32));

    ---------------------------------------------------------------------------
    -- Streaming ACC_POOL writer (ADR-0002 Amendment 7).
    --
    -- The main FSM publishes a completed result row as a one-cycle `res_we`
    -- pulse into bank `res_bank_w`.  This process drains banks in row order
    -- (`aw_next` alternates 0,1,0,... and is reset at each angle setup), one
    -- 1 KiB F2S_2 run per row.  A 2-entry skid FIFO decouples the registered
    -- M10K read from the writer's `din_ready`: reads and pushes continue while
    -- the writer stalls, and a beat is offered every clock whenever the bus
    -- engine accepts one.  The run is one burst, so `aw_outstanding` is the
    -- inter-angle BVALID barrier the main FSM waits on in ANGLE_END.
    ---------------------------------------------------------------------------
    process (clk)
        variable n : unsigned(2 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' or frame_start = '1' then
                aw_state      <= AW_IDLE;
                aw_bank       <= (others => '0');
                aw_next       <= (others => '0');
                aw_rd_cnt     <= (others => '0');
                aw_mv         <= '0';
                sk0           <= (others => '0');
                sk1           <= (others => '0');
                sk_n          <= (others => '0');
                aw_outstanding<= '0';
                res_pending   <= (others => '0');
                res_base      <= (others => (others => '0'));
                accw_start    <= '0';
                accw_base     <= (others => '0');
            else
                accw_start <= '0';

                if state = ANGLE_SETUP then
                    aw_next <= (others => '0');
                end if;

                if res_we = '1' then
                    res_pending(to_integer(res_bank_w)) <= '1';
                    res_base(to_integer(res_bank_w))    <= res_base_w;
                end if;

                if f2s2_done = '1' then
                    aw_outstanding <= '0';
                end if;

                case aw_state is
                    when AW_IDLE =>
                        aw_mv     <= '0';
                        -- acc_go is the arbiter's grant: the port is free, no
                        -- pixel row is in flight, and this bank has a result.
                        if acc_go = '1' then
                            aw_bank    <= aw_next;
                            accw_base  <= res_base(to_integer(aw_next));
                            accw_start <= '1';
                            aw_next    <= not aw_next;
                            aw_rd_cnt  <= (others => '0');
                            sk0        <= (others => '0');
                            sk1        <= (others => '0');
                            sk_n       <= (others => '0');
                            aw_outstanding <= '1';
                            aw_state   <= AW_FEED;
                        end if;

                    when AW_FEED =>
                        n := resize(sk_n, 3);
                        -- Pop the beat the writer accepted this cycle.
                        if sk_n > 0 and f2s2_dready = '1' then
                            sk0 <= sk1;
                            n   := n - 1;
                        end if;
                        -- Push the M10K output whose address was issued last
                        -- cycle.  A read is only issued when the resulting
                        -- data is guaranteed a slot, so this never drops.
                        if aw_mv = '1' then
                            if n = 0 then
                                sk0 <= std_logic_vector(rowo_out) &
                                       std_logic_vector(rowe_out);
                            else
                                sk1 <= std_logic_vector(rowo_out) &
                                       std_logic_vector(rowe_out);
                            end if;
                            n := n + 1;
                        end if;
                        sk_n <= resize(n, 2);
                        -- Issue the next beat's read while the FIFO can take
                        -- its data next cycle.
                        if aw_rd_cnt < 128 and n < 2 then
                            aw_rd_cnt <= aw_rd_cnt + 1;
                            aw_mv     <= '1';
                        else
                            aw_mv     <= '0';
                        end if;
                        -- All 128 beats issued, none in flight, FIFO drained.
                        if aw_rd_cnt = 128 and aw_mv = '0' and n = 0 then
                            res_pending(to_integer(aw_bank)) <= '0';
                            aw_state  <= AW_IDLE;
                        end if;
                end case;
            end if;
        end if;
    end process;

    accw_addr   <= aw_bank & aw_rd_cnt(6 downto 0);
    accw_din    <= sk0;
    accw_dvalid <= '1' when aw_state = AW_FEED and sk_n > 0 else '0';

    ---------------------------------------------------------------------------
    -- F2S_2 arbitration (A1).  One port, two producers, one rule: the
    -- accumulator has priority, and a pixel row may only start when no result
    -- row is queued or in flight.  That is what makes the per-row sequence
    -- "ACC row -> its BVALID -> pixel row -> its BVALID" hold on the final
    -- angle, where both streams are live in the same 2,048-clock row.
    ---------------------------------------------------------------------------
    acc_go <= '1' when aw_state = AW_IDLE and aw_outstanding = '0' and
                       pw_state = P_IDLE and
                       res_pending(to_integer(aw_next)) = '1' else '0';

    pix_go <= '1' when pix_en = '1' and pw_state = P_IDLE and pbuf_n > 0 and
                       aw_state = AW_IDLE and aw_outstanding = '0' and
                       res_pending = "00" and acc_go = '0' else '0';

    -- Held for the whole of a pixel run: the start pulse is registered into
    -- P_FEED, so `pw_state /= P_IDLE` covers every cycle the port is the pixel
    -- writer's, including the cycle f2s2_start is high.
    port_owner_pix <= '1' when pw_state /= P_IDLE else '0';

    ---------------------------------------------------------------------------
    -- Pixel beat FIFO + writer.  The log pipeline is free-running (one code
    -- per 8 clocks), so a row's 32 beats must survive a random BRESP latency.
    -- Push and pop are in one process so `pbuf_n` has a single driver.
    ---------------------------------------------------------------------------
    pix_din    <= pbuf(to_integer(pbuf_rp)) when pbuf_n > 0 else (others => '0');
    pix_dvalid <= '1' when pix_en = '1' and pw_state = P_FEED and
                           (pbuf_n > 0 or abort_run = '1') and
                           pix_fed < cols_beats else '0';

    process (clk)
        variable nnext : unsigned(5 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' or frame_start = '1' then
                pw_state  <= P_IDLE;
                pix_row   <= (others => '0');
                pix_fed   <= (others => '0');
                pix_start <= '0';
                pix_all_done <= '0';
                pbuf_wp   <= (others => '0');
                pbuf_rp   <= (others => '0');
                pbuf_n    <= (others => '0');
                pbuf_ovf  <= '0';
                px_beats  <= (others => '0');
            else
                pix_start <= '0';
                nnext := pbuf_n;

                if abort_run = '1' then
                    -- An abandoned frame's beats are worthless and a started
                    -- AXI run must never be left short of AWLEN, so the FIFO is
                    -- dropped and the in-flight row is finished with zeros
                    -- (pix_dvalid above).
                    pbuf_wp  <= (others => '0');
                    pbuf_rp  <= (others => '0');
                    pbuf_n   <= (others => '0');
                    pbuf_ovf <= '0';
                else
                    -- Push a packed beat whenever the log packer presents one.
                    if px_valid = '1' then
                        if pbuf_n = 32 then
                            pbuf_ovf <= '1';
                        else
                            pbuf(to_integer(pbuf_wp)) <= px_beat;
                            pbuf_wp <= pbuf_wp + 1;
                            nnext := nnext + 1;
                            px_beats <= px_beats + 1;
                        end if;
                    end if;

                    -- Pop on the writer's accepted handshake.
                    if pix_dvalid = '1' and f2s2_dready = '1' then
                        pbuf_rp <= pbuf_rp + 1;
                        nnext := nnext - 1;
                    end if;
                    pbuf_n <= nnext;
                end if;

                if pix_en = '0' and pw_state = P_IDLE then
                    -- Idle with no row in flight: nothing to do until the next
                    -- frame enables the writer.
                    pix_fed <= (others => '0');
                else
                    case pw_state is
                        when P_IDLE =>
                            if pix_row >= resize(rows_cfg, 10) then
                                pix_all_done <= '1';
                            elsif pix_go = '1' then
                                pix_start <= '1';
                                pix_base  <= pix_l + pix_row_bytes;
                                pix_fed   <= (others => '0');
                                pix_all_done <= '0';
                                pw_state  <= P_FEED;
                            end if;

                        when P_FEED =>
                            if pix_dvalid = '1' and f2s2_dready = '1' then
                                pix_fed <= pix_fed + 1;
                            end if;
                            if pix_fed = cols_beats then
                                pw_state <= P_WAIT;
                            end if;

                        when P_WAIT =>
                            -- `done` is a one-clock pulse and can race the
                            -- P_FEED->P_WAIT transition; busy falling is the
                            -- level that cannot be missed.
                            if f2s2_done = '1' or f2s2_busy = '0' then
                                pix_row <= pix_row + 1;
                                pix_fed <= (others => '0');
                                pw_state <= P_IDLE;
                            end if;
                    end case;
                end if;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- F2S_2 output mux.  The two writers are mutually exclusive by ownership,
    -- not by angle: the final angle drives both, one drained run at a time.
    ---------------------------------------------------------------------------
    f2s2_din_m  <= pix_din    when port_owner_pix = '1' else accw_din;
    f2s2_dby_m  <= to_unsigned(8, 4) when port_owner_pix = '1' else to_unsigned(8, 4);
    f2s2_dv_m   <= pix_dvalid when port_owner_pix = '1' else accw_dvalid;

    f2s2_start    <= pix_start when port_owner_pix = '1' else accw_start;
    f2s2_is_pixel <= port_owner_pix;
    f2s2_base     <= pix_base when port_owner_pix = '1' else accw_base;
    f2s2_bytes    <= resize(cols_cfg, 20) when port_owner_pix = '1'
                     else to_unsigned(1024, 20);
    f2s2_din      <= f2s2_din_m;
    f2s2_dbytes   <= f2s2_dby_m;
    f2s2_dvalid   <= f2s2_dv_m;

    cols_beats    <= resize(shift_right(cols_cfg, 3), 6);
    pix_row_bytes <= resize(pix_row * cols_cfg, 32);

    -- Combinational so pa_d/oc_d are captured in the same cycle as the valid.
    counted <= '1' when pixel_valid = '1' and state = ROW_DRAIN and
                        mask_cnt >= 40 and out_count < resize(cols_cfg, 9) else '0';

    ---------------------------------------------------------------------------
    -- Main frame engine.
    ---------------------------------------------------------------------------
    process (clk)
        variable gain_prod : signed(32 downto 0);
        variable rmax_v    : unsigned(16 downto 0);
        variable apod_v    : signed(15 downto 0);
        variable comb      : t_acc;
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                state        <= IDLE;
                frame_active <= '0';
                angle_i      <= (others => '0');
                row_i        <= (others => '0');
                seq_cnt      <= (others => '0');
                pcol         <= (others => '0');
                pbeat        <= (others => '0');
                out_col      <= (others => '0');
                out_count    <= (others => '0');
                pv_d         <= '0';
                pa_d         <= (others => '0');
                oc_d         <= (others => '0');
                das_run      <= '0';
                row_start    <= '0';
                mask_cnt     <= (others => '0');
                f2s0_start   <= '0';
                f2s0_base    <= (others => '0');
                fill_rst     <= '0';
                f2s1_start   <= '0';
                f2s1_base    <= (others => '0');
                acc_wr_en    <= '0';
                acc_wr_addr  <= (others => '0');
                acc_wr_data  <= (others => '0');
                rowe_we      <= '0';
                rowo_we      <= '0';
                rowe_addr    <= (others => '0');
                rowo_addr    <= (others => '0');
                rowe_data    <= (others => '0');
                rowo_data    <= (others => '0');
                apod_we      <= '0';
                apod_all     <= '0';
                apod_lane    <= (others => '0');
                apod_addr    <= (others => '0');
                apod_data    <= (others => '0');
                post_we      <= '0';
                post_fir_en  <= '0';
                post_col     <= (others => '0');
                post_row     <= (others => '0');
                post_data    <= (others => '0');
                frame_start  <= '0';
                frame_done   <= '0';
                pix_en       <= '0';
                res_we       <= '0';
                res_bank_w   <= (others => '0');
                res_base_w   <= (others => '0');
                acc_bank     <= (others => '0');
                pf_bank      <= (others => '0');
                pf_beat      <= (others => '0');
                pf_done      <= '0';
                clr_col      <= (others => '0');
                clr_bank     <= (others => '0');
                fl_row       <= (others => '0');
                fl_col       <= (others => '0');
                wait_cnt     <= (others => '0');
                apod_i       <= (others => '0');
                row_gain_l   <= (others => '0');
                geom_rd_row  <= (others => '0');
                g_z          <= (others => '0');
                g_invz       <= (others => '0');
                g_rmin       <= (others => '0');
                g_rmax       <= (others => '0');
                g_gain       <= (others => '0');
                last_rmax    <= (others => '0');
                err_r        <= '0';
                abort_run    <= '0';
                dma_clr_r    <= '0';
                pacc_min     <= (others => '1');
                pacc_max     <= (others => '0');
                npw_l        <= to_unsigned(1, 3);
                gain_l       <= (others => '0');
                log_l        <= (others => '0');
                rf_l         <= (others => '0');
                acc_l        <= (others => '0');
                pix_l        <= (others => '0');
                xf_l         <= C_DEFAULT_X_FIRST;
                pitch_l      <= C_DEFAULT_PITCH_Q6;
                fnum_l       <= C_DEFAULT_TWO_FNUM;
            else
                -- Default pulses
                f2s0_start <= '0';
                row_start  <= '0';
                f2s1_start <= '0';
                fill_rst   <= '0';
                frame_start<= '0';
                frame_done <= '0';
                apod_we    <= '0';
                post_we    <= '0';
                post_fir_en<= '0';
                acc_wr_en  <= '0';
                rowe_we    <= '0';
                rowo_we    <= '0';
                res_we     <= '0';
                dma_clr_r  <= '0';

                if soft_reset = '1' then
                    -- Abort request: remembered until the drained ABORT state
                    -- completes (A3).
                    abort_run <= '1';
                end if;

                if f2s0_err = '1' or f2s1_err = '1' or f2s2_err = '1' then
                    err_r <= '1';
                end if;

                if f2s1_done = '1' then
                    pf_done <= '1';
                end if;

                -----------------------------------------------------------------
                -- Pixel presentation counters and the 1-cycle combine stage.
                -----------------------------------------------------------------
                if das_run = '1' and row_start = '0' then
                    if pbeat = 7 then
                        pbeat <= (others => '0');
                        if pcol = resize(cols_cfg - 1, 8) then
                            das_run <= '0';
                            pcol    <= (others => '0');
                        else
                            pcol <= pcol + 1;
                        end if;
                    else
                        pbeat <= pbeat + 1;
                    end if;
                end if;

                -- Output-side counters.  pv_d/oc_d/pa_d are the registered
                -- combine stage, one clock behind pixel_valid.
                -- The array free-runs and keeps emitting pixels from stale
                -- inputs while a row is set up, so only the 256 valid pulses
                -- that arrive after the 33-clock pipeline fill belong to this
                -- row.  mask_cnt is that fill window.
                -- Saturate instead of wrap: mask_cnt is 6 bits (0..63) but the
                -- fill window only needs to reach 40, and a wrap would both
                -- re-open the window mid-row and drop columns.
                if state = ROW_DRAIN and row_start = '0' and mask_cnt < 40 then
                    mask_cnt <= mask_cnt + 1;
                end if;

                pv_d <= counted;
                if counted = '1' then
                    pa_d      <= pixel_acc;
                    oc_d      <= out_col;
                    out_col   <= out_col + 1;
                    out_count <= out_count + 1;
                    if pixel_acc < pacc_min then pacc_min <= pixel_acc; end if;
                    if pixel_acc > pacc_max then pacc_max <= pixel_acc; end if;
                end if;

                -- Combine and route.  `comb` is Q28.4.
                if angle_i = 0 then
                    comb := resize(shift_right(pa_d, 2), 32);
                else
                    comb := acc_word + resize(shift_right(pa_d, 2), 32);
                end if;

                if pv_d = '1' then
                    -- The final angle feeds the Hilbert chain *and* writes its
                    -- result row back, so ACC_POOL holds the whole N_pw-angle
                    -- compound (ADR-0003 amendment 2026-12-12, A1).
                    if last_ang = '1' then
                        post_we     <= '1';
                        if row_i >= 7 then
                            post_fir_en <= '1';
                        else
                            post_fir_en <= '0';
                        end if;
                        post_col    <= oc_d;
                        post_row    <= row_i(3 downto 0);
                        post_data   <= comb;
                    end if;
                    if oc_d(0) = '0' then
                        rowe_we   <= '1';
                        rowe_addr <= acc_bank & oc_d(7 downto 1);
                        rowe_data <= comb;
                    else
                        rowo_we   <= '1';
                        rowo_addr <= acc_bank & oc_d(7 downto 1);
                        rowo_data <= comb;
                    end if;
                end if;

                -----------------------------------------------------------------
                -- F2S_1 prefetch capture.  The read was issued while the
                -- previous row computed; its beats land in the other
                -- accumulator bank, never the one the lanes are reading.
                -----------------------------------------------------------------
                if f2s1_dvalid = '1' then
                    acc_wr_en   <= '1';
                    acc_wr_addr <= pf_bank & pf_beat;
                    acc_wr_data <= f2s1_dout;
                    pf_beat     <= pf_beat + 1;
                end if;

                -----------------------------------------------------------------
                -- Main FSM
                -----------------------------------------------------------------
                if abort_run = '1' and state /= IDLE and state /= ABORT then
                    -- Freeze this cycle: no new command, no result hand-off.
                    -- The ABORT state below owns the rest of the sequence.
                    state    <= ABORT;
                    das_run  <= '0';
                    fill_rst <= '1';
                else
                case state is
                    when IDLE =>
                        frame_active <= '0';
                        das_run      <= '0';
                        pix_en       <= '0';
                        -- A cleared error must not resurrect.  `err_r` is a
                        -- level re-latch of the three engines' sticky error
                        -- bits, so after a drained abort it would come back on
                        -- the cycle before the engines' own `clr` lands and stay
                        -- set for ever.  Hold it at 0 while every source is
                        -- clear; each one is sticky in its own engine, so a
                        -- real error is still remembered there (and re-latched
                        -- here) until the next reset.
                        if f2s0_err = '0' and f2s1_err = '0' and
                           f2s2_err = '0' then
                            err_r <= '0';
                        end if;
                        if abort_run = '1' then
                            -- Abort that found the fabric already idle.  The
                            -- FIFO's overflow flag is cleared by its own
                            -- process (single driver), which also sees
                            -- abort_run.
                            abort_run <= '0';
                            dma_clr_r <= '1';
                            err_r     <= '0';
                            fill_rst  <= '1';
                        elsif start = '1' and enable = '1' then
                            -- Atomic frame latch (ADR-0003 2.1).
                            if n_pw >= 5 then
                                npw_l <= "101";
                            elsif n_pw >= 3 then
                                npw_l <= "011";
                            else
                                npw_l <= "001";
                            end if;
                            gain_l  <= gain_shift;
                            log_l   <= log_ref;
                            rf_l    <= rf_pool;
                            -- ACC0/ACC1 by the same FRAME_SEQ parity the RF and
                            -- pixel banks use, so a consumer reads the completed
                            -- frame's compound from the same bank index it uses
                            -- for the pixels (A2).
                            if seq_cnt(0) = '1' then
                                acc_l <= acc_pool + C_ACC_BANK;
                            else
                                acc_l <= acc_pool;
                            end if;
                            pix_l   <= pix_pool;
                            xf_l    <= x_first;
                            pitch_l <= pitch_q6;
                            fnum_l  <= two_fnum;
                            angle_i <= (others => '0');
                            row_i   <= (others => '0');
                            out_col <= (others => '0');
                            out_count <= (others => '0');
                            pcol    <= (others => '0');
                            pbeat   <= (others => '0');
                            pix_en  <= '0';
                            -- Per-frame debug rails (A5.5).
                            pacc_min <= (others => '1');
                            pacc_max <= (others => '0');
                            frame_active <= '1';
                            frame_start  <= '1';
                            clr_col  <= (others => '0');
                            clr_bank <= (others => '0');
                            state    <= CLEAR;
                        end if;

                    when CLEAR =>
                        -- Zero the buffer bank by bank (16 x cols writes).
                        post_we     <= '1';
                        post_fir_en <= '0';
                        post_row    <= clr_bank;
                        post_col    <= clr_col;
                        post_data   <= (others => '0');
                        if clr_col = resize(cols_cfg - 1, 8) then
                            clr_col <= (others => '0');
                            if clr_bank = 15 then
                                state <= ANGLE_SETUP;
                            else
                                clr_bank <= clr_bank + 1;
                            end if;
                        else
                            clr_col <= clr_col + 1;
                        end if;

                    when ANGLE_SETUP =>
                        angle_i <= angle_i;
                        row_i   <= (others => '0');
                        out_col <= (others => '0');
                        out_count <= (others => '0');
                        pcol    <= (others => '0');
                        pbeat   <= (others => '0');
                        -- Each angle restarts the ping-pong at bank 0.
                        acc_bank <= (others => '0');
                        pf_bank  <= (others => '0');
                        pf_beat  <= (others => '0');
                        pf_done  <= '0';
                        -- Drop the watermark to zero *before* the reader
                        -- latches its command, or the previous angle's last
                        -- row_min would look like a non-monotonic regression.
                        g_rmin <= (others => '0');
                        g_rmax <= (others => '0');
                        wait_cnt   <= (others => '0');
                        -- The previous angle's last ACC_POOL BRESP returned in
                        -- ANGLE_END, so row 0's accumulator read is safe here;
                        -- it hides under the geometry/APOD setup.
                        if angle_i /= 0 then
                            f2s1_start <= '1';
                            f2s1_base  <= acc_l;
                        end if;
                        -- Pixels start leaving the final angle's post chain
                        -- seven rows into that angle, so the writer must be
                        -- live from the angle's start, not from ANGLE_END.
                        if angle_i = npw_l - 1 then
                            pix_en <= '1';
                        else
                            pix_en <= '0';
                        end if;
                        state      <= ANGLE_PRE;

                    when ANGLE_PRE =>
                        -- Read the last output row's last tap before starting
                        -- the reader, so n_rows covers exactly the samples the
                        -- angle consumes (the record tail is never fetched).
                        geom_rd_row <= resize(rows_cfg - 1, C_ROW_DEPTH_AW);
                        wait_cnt <= wait_cnt + 1;
                        if wait_cnt = 2 then
                            rmax_v := unsigned(geom_rd(67 downto 51));
                            last_rmax <= rmax_v;
                            f2s0_rows <= resize(shift_right(rmax_v, 6), 12) +
                                         to_unsigned(2, 12);
                            wait_cnt <= (others => '0');
                            state <= ANGLE_PRE2;
                        end if;

                    when ANGLE_PRE2 =>
                        -- Command values must be one clock older than the
                        -- reader's rising-edge start latch.
                        fill_rst   <= '1';
                        f2s0_start <= '1';
                        f2s0_base  <= rf_l +
                                      shift_left(resize(angle_i, 32), 19) -
                                      shift_left(resize(angle_i, 32), 16);
                        state      <= ROW_GEOM;

                    when ROW_GEOM =>
                        geom_rd_row <= row_i;
                        wait_cnt <= wait_cnt + 1;
                        if wait_cnt = 3 then
                            g_z    <= unsigned(geom_rd(15 downto 0));
                            g_invz <= unsigned(geom_rd(33 downto 16));
                            g_rmin <= unsigned(geom_rd(50 downto 34));
                            g_rmax <= unsigned(geom_rd(67 downto 51));
                            g_gain <= unsigned(geom_rd(95 downto 80));
                            row_gain_l <= unsigned(geom_rd(95 downto 80));
                            apod_i <= (others => '0');
                            state  <= APOD_LOAD;
                        end if;

                    when APOD_LOAD =>
                        -- row_apod[i] = min(32767, hann[i]*row_gain >> 15)
                        -- broadcast to all 16 lanes in 64 clocks.
                        gain_prod := C_APOD64(to_integer(apod_i)) *
                                     signed('0' & row_gain_l);
                        apod_v := resize(shift_right(gain_prod, 15), 16);
                        if apod_v > 32767 then
                            apod_v := to_signed(32767, 16);
                        end if;
                        apod_we   <= '1';
                        apod_all  <= '1';
                        apod_addr <= resize(apod_i, C_APOD_AW);
                        apod_data <= unsigned(apod_v);
                        if apod_i = 63 then
                            apod_i <= (others => '0');
                            state  <= ROW_WAIT;
                        else
                            apod_i <= apod_i + 1;
                        end if;

                    when ROW_WAIT =>
                        -- The reader raises row_ready when write_k has reached
                        -- floor(row_max)+1, i.e. the interpolation partner of
                        -- the last active tap is resident.  Every angle now
                        -- writes its result row, so every row also waits for
                        -- the prefetched accumulator bank and for the result
                        -- bank it is about to overwrite to have been drained.
                        if f2s0_row_ready = '1' and
                           (need_rd = '0' or pf_done = '1') and
                           res_pending(to_integer(acc_bank)) = '0' then
                            wait_cnt <= (others => '0');
                            state    <= ROW_RUN;
                        end if;

                    when ROW_RUN =>
                        -- Exactly 256 pixels x 8 clocks.  row_start resets the
                        -- array's channel phase so ch=0 is presented together
                        -- with pcol=0; das_run is cleared by the counter block
                        -- on the last beat of pcol=255.
                        row_start <= '1';
                        das_run   <= '1';
                        pcol      <= (others => '0');
                        pbeat     <= (others => '0');
                        out_col   <= (others => '0');
                        out_count <= (others => '0');
                        mask_cnt  <= (others => '0');
                        -- Prefetch row z+1's compounded accumulator into the
                        -- other bank while the lanes form row z.
                        if need_rd = '1' and
                           row_i /= resize(rows_cfg - 1, C_ROW_DEPTH_AW) then
                            f2s1_start <= '1';
                            f2s1_base  <= acc_l +
                                          shift_left(resize(row_i + 1, 32), 10);
                            pf_bank    <= not acc_bank;
                            pf_beat    <= (others => '0');
                            pf_done    <= '0';
                        end if;
                        state     <= ROW_DRAIN;

                    when ROW_DRAIN =>
                        -- Collect the last in-flight pixels (the array is 28
                        -- clocks deep, the tree five more).  The combine stage
                        -- adds one clock for the registered accumulator read.
                        if out_count >= resize(cols_cfg, 9) and pv_d = '0' then
                            out_count <= (others => '0');
                            out_col   <= (others => '0');
                            -- Every angle hands its completed row to the
                            -- streaming writer; the write overlaps the next
                            -- row's compute (ADR-0002 Amendment 7).  On the
                            -- final angle this is the write that makes
                            -- ACC_POOL the full compound (A1).
                            res_we     <= '1';
                            res_bank_w <= acc_bank;
                            res_base_w <= acc_l +
                                          shift_left(resize(row_i, 32), 10);
                            state      <= ROW_NEXT;
                        end if;

                    when ROW_NEXT =>
                        if row_i = resize(rows_cfg - 1, C_ROW_DEPTH_AW) then
                            state <= ANGLE_END;
                        else
                            row_i    <= row_i + 1;
                            acc_bank <= not acc_bank;
                            out_count <= (others => '0');
                            wait_cnt  <= (others => '0');
                            state     <= ROW_GEOM;
                        end if;

                    when ANGLE_END =>
                        -- The RF reader has issued every row and is draining.
                        -- Before another angle may issue its first F2S_1 read,
                        -- every ACC_POOL write of this angle must have seen its
                        -- final BRESP: `aw_outstanding` clears on the engine's
                        -- done pulse (WLAST is not completion) and
                        -- `res_pending` proves the last row was actually fed.
                        --
                        -- The final angle drains here too, before the pixel
                        -- flush.  The flush feeds the pixel packer one row per
                        -- `cols` clocks — up to eight times faster than a DAS
                        -- row — and the 32-beat packer FIFO cannot hold four
                        -- rows plus two accumulator rows' worth of port time.
                        -- Draining first leaves the flush with the whole port,
                        -- exactly as it had before A1, and makes FRAME_END's
                        -- accumulator-drained condition trivially true.
                        if (f2s0_done = '1' or f2s0_busy = '0') and
                           aw_outstanding = '0' and res_pending = "00" then
                            if angle_i = npw_l - 1 then
                                fl_row <= (others => '0');
                                fl_col <= (others => '0');
                                state  <= FLUSH;
                            else
                                angle_i <= angle_i + 1;
                                state   <= ANGLE_SETUP;
                            end if;
                        end if;

                    when FLUSH =>
                        -- Seven zero input rows 768..774: they present output
                        -- rows 761..767 through the centred Hilbert window.
                        post_we     <= '1';
                        post_fir_en <= '1';
                        post_row    <= rows_cfg(3 downto 0) + resize(fl_row, 4);
                        post_col    <= fl_col;
                        post_data   <= (others => '0');
                        if fl_col = resize(cols_cfg - 1, 8) then
                            fl_col <= (others => '0');
                            if fl_row = 6 then
                                state  <= FRAME_END;
                            else
                                fl_row <= fl_row + 1;
                            end if;
                        else
                            fl_col <= fl_col + 1;
                        end if;

                    when FRAME_END =>
                        -- Wait for all 768 pixel rows and the final BRESP, and
                        -- for the accumulator to be drained: the frame is not
                        -- complete while any F2S_2 run is still outstanding.
                        if pix_all_done = '1' and pbuf_n = 0 and
                           aw_outstanding = '0' and res_pending = "00" then
                            frame_done   <= '1';
                            seq_cnt      <= seq_cnt + 1;
                            frame_active <= '0';
                            pix_en       <= '0';
                            state        <= IDLE;
                        end if;

                    when ABORT =>
                        -- Drained abort (A3).  Nothing new is issued; the
                        -- writers finish whatever run they had started and the
                        -- readers are allowed to park.  Only when all three
                        -- masters are off the bus does the FSM clear — a
                        -- transfer is never abandoned, and the datapath
                        -- (das_array, ring, post chain) is not reset.
                        fill_rst <= '1';
                        das_run  <= '0';
                        if f2s0_axi_idle = '1' and f2s1_axi_idle = '1' and
                           f2s1_busy = '0' and
                           aw_outstanding = '0' and res_pending = "00" and
                           pw_state = P_IDLE and f2s2_busy = '0' then
                            dma_clr_r    <= '1';
                            abort_run    <= '0';
                            err_r        <= '0';
                            frame_active <= '0';
                            pix_en       <= '0';
                            out_col      <= (others => '0');
                            out_count    <= (others => '0');
                            state        <= IDLE;
                        end if;
                end case;
                end if;
            end if;
        end if;
    end process;

    last_ang <= '1' when angle_i = npw_l - 1 else '0';
    -- Every angle except the first reads the running compound.  Every angle
    -- *writes* it, including the final one, so ACC_POOL is the full compound
    -- (ADR-0003 amendment 2026-12-12, A1).
    need_rd  <= '1' when angle_i /= 0 else '0';

    frame_seq <= seq_cnt;
    angle_seq <= angle_i;
    busy      <= '0' when state = IDLE else '1';
    err       <= err_r or pbuf_ovf;
    dma_clr   <= dma_clr_r;
    dbg_state <= to_unsigned(t_state'pos(state), 5);
    dbg_pix_l <= pix_l;
    dbg_pix_base <= pix_base;
    dbg_pix_en <= pix_en;
    dbg_pix_row <= pix_row;
    dbg_pbuf_n <= pbuf_n;
    dbg_pix_all <= pix_all_done;
    dbg_pw_state <= "00" when pw_state = P_IDLE else
                    "01" when pw_state = P_FEED else "10";
    dbg_pix_fed <= pix_fed;
    dbg_px_beats <= px_beats;
    dbg_pcol <= pcol;
    dbg_rf_l <= rf_l;
    dbg_f2s0_base <= f2s0_base;
    dbg_pacc_min <= pacc_min;
    dbg_pacc_max <= pacc_max;

end architecture rtl;
