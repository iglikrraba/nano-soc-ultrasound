-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- axi3_dma_read - F2S_0 RF row reader with the two-sided ring watermark.
--
-- One "row" is 128 channels of one time sample: 256 B, i.e. 32 x 64-bit
-- beats. The engine streams rows in ascending sample order, each row as two
-- 16-beat INCR bursts (AGENTS.md invariant 7). Burst lengths are clipped to
-- the next 4 KB boundary, so a row that straddles a page becomes three bursts
-- (short, 16, short) and no burst ever crosses 0x1000.
--
-- Fill is paced by the ring watermark of docs/architecture/cpcw-datapath.md:
--
--     floor(row_max) + 1 <= write_k <= floor(row_min) + 511
--
-- `write_k` is the last sample row written and only ever increases. Before a
-- row is issued the engine checks the upper side (`write_k <= row_min + 511`)
-- and stalls in WM_WAIT; `row_ready` reports the lower side
-- (`write_k >= row_max + 1`) so a sequencer can start DAS on that row. A
-- non-monotonic row_min/row_max, or a window wider than 510 samples, raises
-- the sticky `wm_err`.
--
-- The data path is a single valid/ready 64-bit stream with a one-beat skid, so
-- the ring writer applies backpressure without a FIFO. Reads need 8-byte
-- alignment (a 64-bit AXI beat is size-aligned); `start` is a rising edge and
-- the command is latched, so a request asserted while the previous run is
-- draining cannot retrigger the engine.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity axi3_dma_read is
    generic (
        c_addr_bits : natural := 32;
        c_id_bits   : natural := C_AXI_ID_BITS;
        c_row_shift : natural := 8         -- log2(256 B): one sample x 128 int16
    );
    port (
        clk       : in  std_logic;
        rst_n     : in  std_logic;

        -- Command: rising edge of `start` latches base/n_rows.
        start     : in  std_logic;
        base_addr : in  unsigned(c_addr_bits-1 downto 0);  -- 8-byte aligned
        n_rows    : in  unsigned(11 downto 0);             -- 1..4095

        -- Current output-row geometry, UQ12.6 absolute delay indices.
        row_min   : in  unsigned(16 downto 0);
        row_max   : in  unsigned(16 downto 0);

        -- AXI3 read address channel
        m_araddr  : out std_logic_vector(c_addr_bits-1 downto 0);
        m_arlen   : out std_logic_vector(3 downto 0);
        m_arid    : out std_logic_vector(c_id_bits-1 downto 0);
        m_arsize  : out std_logic_vector(2 downto 0);
        m_arburst : out std_logic_vector(1 downto 0);
        m_arlock  : out std_logic_vector(1 downto 0);
        m_arcache : out std_logic_vector(3 downto 0);
        m_arprot  : out std_logic_vector(2 downto 0);
        m_arvalid : out std_logic;
        m_arready : in  std_logic;

        -- AXI3 read data channel
        m_rdata   : in  std_logic_vector(63 downto 0);
        m_rresp   : in  std_logic_vector(1 downto 0);
        m_rlast   : in  std_logic;
        m_rid     : in  std_logic_vector(c_id_bits-1 downto 0);
        m_rvalid  : in  std_logic;
        m_rready  : out std_logic;

        -- Sample stream (64-bit beats) to the RF ring writer
        dout       : out std_logic_vector(63 downto 0);
        dout_valid : out std_logic;
        dout_ready : in  std_logic;

        -- Watermark / status
        write_k   : out unsigned(11 downto 0);  -- last row written
        k_valid   : out std_logic;
        row_ready : out std_logic;              -- write_k >= floor(row_max) + 1
        wm_block  : out std_logic;              -- held at the upper window edge
        wm_err    : out std_logic;              -- sticky window/geometry error
        busy      : out std_logic;
        -- '1' when no AR and no R beat is outstanding on the bus. This is the
        -- drain condition a sequenced soft reset waits on: WM_WAIT is *not*
        -- busy on the bus even though the engine has not finished (ADR-0003
        -- amendment 2026-12-12, A3).
        axi_idle  : out std_logic;
        -- Synchronous abort: return to IDLE and drop every sticky error. The
        -- caller asserts it only while `axi_idle` is high, so no transfer is
        -- abandoned.
        clr       : in  std_logic := '0';
        done      : out std_logic;
        err       : out std_logic
    );
end entity axi3_dma_read;

architecture rtl of axi3_dma_read is

    type t_state is (IDLE, ISSUE, WM_WAIT, AR, RDATA, FINISH);
    signal state : t_state := IDLE;

    -- One row is 2^c_row_shift bytes of 64-bit beats: 32 for the 256 B RF row
    -- (c_row_shift = 8), 128 for the 1 KiB int32 accumulator row
    -- (c_row_shift = 10). The beat indices therefore need 8 bits: a 6-bit
    -- counter silently truncated 128 to 0 and the engine then consumed R beats
    -- forever instead of asserting `done`.
    constant C_ROW_BEATS : natural := 2 ** (c_row_shift - 3);

    signal base_r    : unsigned(c_addr_bits-1 downto 0) := (others => '0');
    signal n_rows_r  : unsigned(11 downto 0) := (others => '0');
    signal row_idx   : unsigned(11 downto 0) := (others => '0');
    signal beat_idx  : unsigned(7 downto 0) := (others => '0');

    signal addr_r    : unsigned(c_addr_bits-1 downto 0) := (others => '0');
    signal len_r     : unsigned(3 downto 0) := (others => '0');
    signal beats_r   : unsigned(7 downto 0) := (others => '0');
    signal arv       : std_logic := '0';

    signal dout_r    : std_logic_vector(63 downto 0) := (others => '0');
    signal dv        : std_logic := '0';

    signal write_k_r : unsigned(11 downto 0) := (others => '0');
    signal k_valid_r : std_logic := '0';
    signal done_r    : std_logic := '0';
    signal err_r     : std_logic := '0';
    signal wm_err_r  : std_logic := '0';

    -- One-deep command latch: `start` is a rising edge, so a request asserted
    -- while the previous run drains is remembered exactly once.
    signal start_d      : std_logic := '0';
    signal cmd_pending  : std_logic := '0';
    signal cmd_base     : unsigned(c_addr_bits-1 downto 0) := (others => '0');
    signal cmd_rows     : unsigned(11 downto 0) := (others => '0');

    -- Monotonicity monitor for the row geometry.
    signal prev_min  : unsigned(10 downto 0) := (others => '0');
    signal prev_max  : unsigned(10 downto 0) := (others => '0');

    signal min_floor : unsigned(10 downto 0);
    signal max_floor : unsigned(10 downto 0);
    signal wm_limit  : unsigned(11 downto 0);
    signal need_k    : unsigned(11 downto 0);
    signal wm_ok     : std_logic;
    signal row_ready_i : std_logic;

begin

    -- UQ12.6 -> integer sample index.
    min_floor <= unsigned(row_min(16 downto 6));
    max_floor <= unsigned(row_max(16 downto 6));
    wm_limit  <= resize(min_floor, 12) + to_unsigned(511, 12);
    need_k    <= resize(max_floor, 12) + to_unsigned(1, 12);

    -- The prospective last-written index is row_idx itself: issuing the row
    -- writes sample row_idx.
    wm_ok <= '1' when row_idx <= wm_limit else '0';

    row_ready_i <= '1' when k_valid_r = '1' and write_k_r >= need_k else '0';

    process (clk)
        variable v_beats : unsigned(7 downto 0);
        variable v_4k    : unsigned(9 downto 0);
        variable v_addr  : unsigned(c_addr_bits-1 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                state      <= IDLE;
                base_r     <= (others => '0');
                n_rows_r   <= (others => '0');
                row_idx    <= (others => '0');
                beat_idx   <= (others => '0');
                addr_r     <= (others => '0');
                len_r      <= (others => '0');
                beats_r    <= (others => '0');
                arv        <= '0';
                dout_r     <= (others => '0');
                dv         <= '0';
                write_k_r  <= (others => '0');
                k_valid_r  <= '0';
                done_r     <= '0';
                err_r      <= '0';
                wm_err_r   <= '0';
                start_d    <= '0';
                cmd_pending <= '0';
                cmd_base   <= (others => '0');
                cmd_rows   <= (others => '0');
                prev_min   <= (others => '0');
                prev_max   <= (others => '0');
            elsif clr = '1' then
                state       <= IDLE;
                row_idx     <= (others => '0');
                beat_idx    <= (others => '0');
                len_r       <= (others => '0');
                beats_r     <= (others => '0');
                arv         <= '0';
                dv          <= '0';
                k_valid_r   <= '0';
                write_k_r   <= (others => '0');
                done_r      <= '0';
                err_r       <= '0';
                wm_err_r    <= '0';
                start_d     <= '0';
                cmd_pending <= '0';
            else
                done_r  <= '0';
                start_d <= start;

                -- Command latch: exactly one rising edge per run, whether the
                -- request arrives idle or while the previous run drains.
                if start = '1' and start_d = '0' then
                    if cmd_pending = '1' then
                        err_r <= '1';              -- more than one queued command
                    else
                        cmd_pending <= '1';
                        cmd_base    <= base_addr;
                        cmd_rows    <= n_rows;
                    end if;
                end if;

                -- One-beat output skid. The same assignment order as the R
                -- handshake below means a capture and a consume in one clock
                -- keep the newer beat.
                if dv = '1' and dout_ready = '1' then
                    dv <= '0';
                end if;

                -- Window monitor. `write_k` can only violate the upper side if
                -- the geometry regressed, which is exactly what we want to see.
                if state /= IDLE then
                    if k_valid_r = '1' and write_k_r > wm_limit then
                        wm_err_r <= '1';
                    end if;
                    if need_k > wm_limit then
                        wm_err_r <= '1';           -- span wider than 510 samples
                    end if;
                    if min_floor < prev_min then
                        wm_err_r <= '1';           -- non-monotonic row_min
                    else
                        prev_min <= min_floor;
                    end if;
                    if max_floor < prev_max then
                        wm_err_r <= '1';           -- non-monotonic row_max
                    else
                        prev_max <= max_floor;
                    end if;
                end if;

                case state is
                    when IDLE =>
                        arv <= '0';
                        if cmd_pending = '1' then
                            cmd_pending <= '0';
                            base_r      <= cmd_base;
                            n_rows_r    <= cmd_rows;
                            row_idx     <= (others => '0');
                            beat_idx    <= (others => '0');
                            k_valid_r   <= '0';
                            write_k_r   <= (others => '0');
                            err_r       <= '0';
                            wm_err_r    <= '0';
                            prev_min    <= min_floor;
                            prev_max    <= max_floor;
                            if cmd_base(2 downto 0) /= "000" then
                                -- A 64-bit AXI read beat is size-aligned.
                                err_r <= '1';
                                state <= FINISH;
                            elsif cmd_rows = 0 then
                                state <= FINISH;
                            else
                                state <= ISSUE;
                            end if;
                        end if;

                    when ISSUE =>
                        if row_idx >= n_rows_r then
                            state <= FINISH;
                        elsif wm_ok = '0' then
                            state <= WM_WAIT;
                        else
                            v_addr  := base_r +
                                       shift_left(resize(row_idx, c_addr_bits), c_row_shift) +
                                       shift_left(resize(beat_idx, c_addr_bits), 3);
                            v_beats := to_unsigned(C_ROW_BEATS, 8) - beat_idx;
                            if v_beats > 16 then
                                v_beats := to_unsigned(16, 8);
                            end if;
                            -- Beats to the next 4 KB boundary; a page-aligned
                            -- address yields 512 and is then capped to 16.
                            v_4k := resize(shift_right(
                                        to_unsigned(4096, 13) -
                                        resize(v_addr(11 downto 0), 13), 3), 10);
                            if v_4k > 16 then
                                v_4k := to_unsigned(16, 10);
                            end if;
                            if resize(v_4k, 8) < v_beats then
                                v_beats := resize(v_4k, 8);
                            end if;

                            addr_r  <= v_addr;
                            len_r   <= resize(v_beats - 1, 4);
                            beats_r <= v_beats;
                            arv     <= '1';
                            state   <= AR;
                        end if;

                    when WM_WAIT =>
                        -- Re-evaluated every clock: the sequencer releases the
                        -- window by advancing row_min one row at a time.
                        arv <= '0';
                        if wm_ok = '1' then
                            state <= ISSUE;
                        end if;

                    when AR =>
                        if arv = '1' and m_arready = '1' then
                            arv   <= '0';
                            state <= RDATA;
                        end if;

                    when RDATA =>
                        if m_rvalid = '1' and m_rready = '1' then
                            dout_r <= m_rdata;
                            dv     <= '1';
                            if m_rresp /= "00" then
                                err_r <= '1';
                            end if;
                            if unsigned(m_rid) /= 0 then
                                err_r <= '1';
                            end if;
                            if (m_rlast = '1') /= (beats_r = 1) then
                                err_r <= '1';
                            end if;

                            beats_r  <= beats_r - 1;
                            beat_idx <= beat_idx + 1;

                            if beats_r = 1 then
                                if beat_idx = C_ROW_BEATS - 1 then
                                    write_k_r <= row_idx;
                                    k_valid_r <= '1';
                                    row_idx   <= row_idx + 1;
                                    beat_idx  <= (others => '0');
                                end if;
                                state <= ISSUE;
                            end if;
                        end if;

                    when FINISH =>
                        arv <= '0';
                        if dv = '0' then
                            done_r <= '1';
                            state  <= IDLE;
                        end if;

                end case;
            end if;
        end if;
    end process;

    m_araddr  <= std_logic_vector(addr_r);
    m_arlen   <= std_logic_vector(len_r);
    m_arid    <= (others => '0');
    m_arsize  <= "011";         -- 2^3 = 8 bytes per beat
    m_arburst <= "01";          -- INCR
    m_arlock  <= "00";
    m_arcache <= "1111";
    m_arprot  <= "000";
    m_arvalid <= arv;

    m_rready  <= '1' when state = RDATA and (dv = '0' or dout_ready = '1') else '0';

    dout       <= dout_r;
    dout_valid <= dv;

    write_k   <= write_k_r;
    k_valid   <= k_valid_r;
    row_ready <= row_ready_i;
    wm_block  <= '1' when state = WM_WAIT else '0';
    wm_err    <= wm_err_r;
    busy      <= '0' when state = IDLE else '1';
    axi_idle  <= '1' when state /= AR and state /= RDATA else '0';
    done      <= done_r;
    err       <= err_r;

end architecture rtl;
