-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- axi3_dma_write - F2S_2 dual-stream writer with the drained BVALID barrier.
--
-- The port carries two byte streams with different element sizes:
--
--   * `is_pixel = '0'`  int32 ACC_POOL, 16-beat (128 B) bursts;
--   * `is_pixel = '1'`  uint8 PIXEL_POOL, 256 B per row = two 16-beat bursts.
--
-- The input is a byte stream: each `din` word carries `din_bytes` (1..8)
-- consecutive little-endian bytes at the LSB, already in memory order. The
-- engine aligns the first byte to `base_addr[2:0]`, sets WSTRB for the hole,
-- packs 64-bit beats, and never lets a beat or a burst cross a 4 KB boundary
-- (AGENTS.md invariant 7). `AxLEN <= 15` at all times.
--
-- The barrier is physical, not policed by the caller. The engine has at most
-- one burst in flight, waits for its BRESP before the next AWVALID/WVALID, and
-- only accepts a queued command when the state machine is idle. A pixel
-- command queued while the final ACC burst is draining therefore cannot put a
-- pixel AW on the bus until the ACC BRESP has returned (ADR-0003 section 5).
-- `frame_done` is registered from that final pixel BRESP and never from WLAST.
-- `acc_drained` is low for the whole of an ACC run and goes high again only
-- after its final BRESP, so it can gate the next F2S_1 read.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity axi3_dma_write is
    generic (
        c_addr_bits : natural := 32;
        c_id_bits   : natural := C_AXI_ID_BITS
    );
    port (
        clk       : in  std_logic;
        rst_n     : in  std_logic;

        -- Command: rising edge of `start` latches the descriptor. A command
        -- asserted while a run is in flight is held until the port is drained.
        start     : in  std_logic;
        is_pixel  : in  std_logic;                        -- '0' ACC int32, '1' PIX uint8
        base_addr : in  unsigned(c_addr_bits-1 downto 0); -- byte address, any alignment
        n_bytes   : in  unsigned(19 downto 0);            -- 1 MiB max, any length

        -- Byte stream in, in memory order.
        din        : in  std_logic_vector(63 downto 0);
        din_bytes  : in  unsigned(3 downto 0);            -- 1..8, bytes at din LSB
        din_valid  : in  std_logic;
        din_ready  : out std_logic;

        -- AXI3 write address channel
        m_awaddr  : out std_logic_vector(c_addr_bits-1 downto 0);
        m_awlen   : out std_logic_vector(3 downto 0);
        m_awid    : out std_logic_vector(c_id_bits-1 downto 0);
        m_awsize  : out std_logic_vector(2 downto 0);
        m_awburst : out std_logic_vector(1 downto 0);
        m_awlock  : out std_logic_vector(1 downto 0);
        m_awcache : out std_logic_vector(3 downto 0);
        m_awprot  : out std_logic_vector(2 downto 0);
        m_awvalid : out std_logic;
        m_awready : in  std_logic;

        -- AXI3 write data channel
        m_wdata   : out std_logic_vector(63 downto 0);
        m_wstrb   : out std_logic_vector(7 downto 0);
        m_wlast   : out std_logic;
        m_wvalid  : out std_logic;
        m_wready  : in  std_logic;
        m_wid     : out std_logic_vector(c_id_bits-1 downto 0);

        -- AXI3 write response channel
        m_bresp   : in  std_logic_vector(1 downto 0);
        m_bid     : in  std_logic_vector(c_id_bits-1 downto 0);
        m_bvalid  : in  std_logic;
        m_bready  : out std_logic;

        -- Status
        busy        : out std_logic;
        done        : out std_logic;   -- one-clock pulse after the run's final BRESP
        frame_done  : out std_logic;   -- one-clock pulse after the final PIXEL BRESP
        acc_drained : out std_logic;   -- no ACC write outstanding
        -- Synchronous abort: return to IDLE and drop the sticky error. The
        -- caller asserts it only when the port is drained (no AW/W/B in flight
        -- and no queued command), so no AXI transfer is abandoned.
        clr         : in  std_logic := '0';
        err         : out std_logic
    );
end entity axi3_dma_write;

architecture rtl of axi3_dma_write is

    type t_state is (IDLE, AW_PREP, AW, W_BUILD, W_SEND, B_WAIT);
    signal state : t_state := IDLE;

    signal pixel_r   : std_logic := '0';
    signal base_r    : unsigned(c_addr_bits-1 downto 0) := (others => '0');
    signal nbytes_r  : unsigned(19 downto 0) := (others => '0');
    signal offset_r  : unsigned(2 downto 0) := (others => '0');
    signal total_ext : unsigned(20 downto 0) := (others => '0');
    signal total_beat: unsigned(18 downto 0) := (others => '0');

    signal beat_idx  : unsigned(18 downto 0) := (others => '0');
    signal addr_cur  : unsigned(c_addr_bits-1 downto 0) := (others => '0');
    signal burst_len : unsigned(4 downto 0) := (others => '0');
    signal beat_in_b : unsigned(4 downto 0) := (others => '0');

    signal awvalid_r : std_logic := '0';
    signal awaddr_r  : unsigned(c_addr_bits-1 downto 0) := (others => '0');
    signal awlen_r   : unsigned(3 downto 0) := (others => '0');

    signal wvalid_r  : std_logic := '0';
    signal wdata_r   : std_logic_vector(63 downto 0) := (others => '0');
    signal wstrb_r   : std_logic_vector(7 downto 0) := (others => '0');
    signal wlast_r   : std_logic := '0';
    signal bready_r  : std_logic := '0';

    signal barrel    : std_logic_vector(127 downto 0) := (others => '0');
    signal barrel_n  : unsigned(7 downto 0) := (others => '0');
    signal bytes_fed : unsigned(19 downto 0) := (others => '0');

    signal acc_out   : std_logic := '0';
    signal done_r    : std_logic := '0';
    signal frame_done_r : std_logic := '0';
    signal err_r     : std_logic := '0';

    signal start_d     : std_logic := '0';
    signal cmd_pending : std_logic := '0';
    signal cmd_pixel   : std_logic := '0';
    signal cmd_base    : unsigned(c_addr_bits-1 downto 0) := (others => '0');
    signal cmd_bytes   : unsigned(19 downto 0) := (others => '0');

    -- WSTRB for the beat at `beat` (0-based, extended-stream byte position
    -- beat*8). The first beat has `offset` leading hole bytes, the last beat
    -- stops at `total_ext`.
    function beat_strb (beat       : unsigned(18 downto 0);
                        offset     : unsigned(2 downto 0);
                        extent     : unsigned(20 downto 0))
                        return std_logic_vector is
        variable s : std_logic_vector(7 downto 0);
        variable p : unsigned(21 downto 0);
    begin
        for j in 0 to 7 loop
            p := shift_left(resize(beat, 22), 3) + to_unsigned(j, 22);
            if p >= resize(offset, 22) and p < resize(extent, 22) then
                s(j) := '1';
            else
                s(j) := '0';
            end if;
        end loop;
        return s;
    end function beat_strb;

begin

    din_ready <= '1' when state = W_BUILD and barrel_n < 64 and
                          bytes_fed < nbytes_r else '0';

    process (clk)
        variable v_ext   : unsigned(20 downto 0);
        variable v_left  : unsigned(18 downto 0);
        variable v_4k    : unsigned(9 downto 0);
        variable v_blen  : unsigned(4 downto 0);
        variable v_bytes : unsigned(3 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                state       <= IDLE;
                pixel_r     <= '0';
                base_r      <= (others => '0');
                nbytes_r    <= (others => '0');
                offset_r    <= (others => '0');
                total_ext   <= (others => '0');
                total_beat  <= (others => '0');
                beat_idx    <= (others => '0');
                addr_cur    <= (others => '0');
                burst_len   <= (others => '0');
                beat_in_b   <= (others => '0');
                awvalid_r   <= '0';
                awaddr_r    <= (others => '0');
                awlen_r     <= (others => '0');
                wvalid_r    <= '0';
                wdata_r     <= (others => '0');
                wstrb_r     <= (others => '0');
                wlast_r     <= '0';
                bready_r    <= '0';
                barrel      <= (others => '0');
                barrel_n    <= (others => '0');
                bytes_fed   <= (others => '0');
                acc_out     <= '0';
                done_r      <= '0';
                frame_done_r <= '0';
                err_r       <= '0';
                start_d     <= '0';
                cmd_pending <= '0';
                cmd_pixel   <= '0';
                cmd_base    <= (others => '0');
                cmd_bytes   <= (others => '0');
            elsif clr = '1' then
                state        <= IDLE;
                awvalid_r    <= '0';
                wvalid_r     <= '0';
                bready_r     <= '0';
                wlast_r      <= '0';
                acc_out      <= '0';
                done_r       <= '0';
                frame_done_r <= '0';
                err_r        <= '0';
                start_d      <= '0';
                cmd_pending  <= '0';
            else
                done_r       <= '0';
                frame_done_r <= '0';
                start_d      <= start;

                -- Command latch. Only one command may be queued while a run is
                -- in flight; that is enough for the angle doorbell and makes an
                -- overrun a visible error instead of a silent descriptor swap.
                if start = '1' and start_d = '0' then
                    if cmd_pending = '1' then
                        err_r <= '1';
                    else
                        cmd_pending <= '1';
                        cmd_pixel   <= is_pixel;
                        cmd_base    <= base_addr;
                        cmd_bytes   <= n_bytes;
                    end if;
                end if;

                -- Byte barrel: append the whole input word at the current byte
                -- position. barrel_n is <= 56 whenever din_ready is high, so a
                -- word of 8 bytes always fits below bit 120.
                if state = W_BUILD and din_valid = '1' and din_ready = '1' then
                    v_bytes := din_bytes;
                    for i in 0 to 63 loop
                        if i < to_integer(v_bytes) * 8 then
                            barrel(to_integer(barrel_n) + i) <= din(i);
                        end if;
                    end loop;
                    barrel_n  <= barrel_n + shift_left(resize(v_bytes, 8), 3);
                    bytes_fed <= bytes_fed + resize(v_bytes, 20);
                    if resize(bytes_fed, 21) + resize(v_bytes, 21) >
                       resize(nbytes_r, 21) then
                        err_r <= '1';      -- producer overran the descriptor
                    end if;
                end if;

                case state is
                    when IDLE =>
                        awvalid_r <= '0';
                        wvalid_r  <= '0';
                        bready_r  <= '0';
                        if cmd_pending = '1' then
                            cmd_pending <= '0';
                            pixel_r     <= cmd_pixel;
                            base_r      <= cmd_base;
                            nbytes_r    <= cmd_bytes;
                            offset_r    <= cmd_base(2 downto 0);

                            v_ext := resize(cmd_base(2 downto 0), 21) +
                                     resize(cmd_bytes, 21);
                            total_ext  <= v_ext;
                            total_beat <= resize(shift_right(v_ext + 7, 3), 19);

                            beat_idx   <= (others => '0');
                            addr_cur   <= cmd_base(c_addr_bits-1 downto 3) & "000";
                            burst_len  <= (others => '0');
                            beat_in_b  <= (others => '0');
                            barrel     <= (others => '0');
                            barrel_n   <= shift_left(resize(cmd_base(2 downto 0), 8), 3);
                            bytes_fed  <= (others => '0');
                            err_r      <= '0';

                            if cmd_pixel = '0' then
                                acc_out <= '1';
                            else
                                acc_out <= '0';
                            end if;

                            if cmd_bytes = 0 then
                                done_r <= '1';
                                if cmd_pixel = '1' then
                                    frame_done_r <= '1';
                                end if;
                                if cmd_pixel = '0' then
                                    acc_out <= '0';
                                end if;
                                state <= IDLE;
                            else
                                state <= AW_PREP;
                            end if;
                        end if;

                    when AW_PREP =>
                        v_left := total_beat - beat_idx;
                        if v_left = 0 then
                            err_r <= '1';
                            state <= IDLE;
                        else
                            v_4k := resize(shift_right(
                                        to_unsigned(4096, 13) -
                                        resize(addr_cur(11 downto 0), 13), 3), 10);
                            if v_4k > 16 then
                                v_4k := to_unsigned(16, 10);
                            end if;

                            v_blen := to_unsigned(16, 5);
                            if v_left < 16 then
                                v_blen := resize(v_left, 5);
                            end if;
                            if v_4k < resize(v_blen, 10) then
                                v_blen := resize(v_4k, 5);
                            end if;

                            awaddr_r  <= addr_cur;
                            awlen_r   <= resize(v_blen - 1, 4);
                            burst_len <= v_blen;
                            beat_in_b <= (others => '0');
                            awvalid_r <= '1';
                            state     <= AW;
                        end if;

                    when AW =>
                        if awvalid_r = '1' and m_awready = '1' then
                            awvalid_r <= '0';
                            state     <= W_BUILD;
                        end if;

                    when W_BUILD =>
                        if barrel_n >= 64 then
                            -- Full beat.
                            wdata_r  <= barrel(63 downto 0);
                            wstrb_r  <= beat_strb(beat_idx, offset_r, total_ext);
                            if beat_in_b = burst_len - 1 then
                                wlast_r <= '1';
                            else
                                wlast_r <= '0';
                            end if;
                            wvalid_r <= '1';
                            barrel   <= x"0000000000000000" & barrel(127 downto 64);
                            barrel_n <= barrel_n - 64;
                            beat_idx <= beat_idx + 1;
                            beat_in_b <= beat_in_b + 1;
                            addr_cur <= addr_cur + 8;
                            state    <= W_SEND;
                        elsif bytes_fed = nbytes_r and barrel_n > 0 then
                            -- Final partial beat.
                            wdata_r  <= barrel(63 downto 0);
                            wstrb_r  <= beat_strb(beat_idx, offset_r, total_ext);
                            if beat_in_b = burst_len - 1 then
                                wlast_r <= '1';
                            else
                                wlast_r <= '0';
                            end if;
                            wvalid_r <= '1';
                            barrel   <= (others => '0');
                            barrel_n <= (others => '0');
                            beat_idx <= beat_idx + 1;
                            beat_in_b <= beat_in_b + 1;
                            addr_cur <= addr_cur + 8;
                            state    <= W_SEND;
                        elsif bytes_fed = nbytes_r and barrel_n = 0 then
                            -- AW was issued for a beat that the producer never
                            -- supplied. Flag it; the BFM timeout makes it fatal.
                            err_r <= '1';
                        end if;

                    when W_SEND =>
                        if wvalid_r = '1' and m_wready = '1' then
                            wvalid_r <= '0';
                            if wlast_r = '1' then
                                bready_r <= '1';
                                state    <= B_WAIT;
                            else
                                state <= W_BUILD;
                            end if;
                        end if;

                    when B_WAIT =>
                        bready_r <= '1';
                        if m_bvalid = '1' then
                            bready_r <= '0';
                            if m_bresp /= "00" then
                                err_r <= '1';
                            end if;
                            if unsigned(m_bid) /= 0 then
                                err_r <= '1';
                            end if;
                            if beat_idx >= total_beat then
                                done_r <= '1';
                                if pixel_r = '1' then
                                    frame_done_r <= '1';
                                end if;
                                if pixel_r = '0' then
                                    acc_out <= '0';
                                end if;
                                state <= IDLE;
                            else
                                state <= AW_PREP;
                            end if;
                        end if;

                end case;
            end if;
        end if;
    end process;

    m_awaddr  <= std_logic_vector(awaddr_r);
    m_awlen   <= std_logic_vector(awlen_r);
    m_awid    <= (others => '0');
    m_awsize  <= "011";         -- 8 bytes
    m_awburst <= "01";          -- INCR
    m_awlock  <= "00";
    m_awcache <= "1111";
    m_awprot  <= "000";
    m_awvalid <= awvalid_r;

    m_wdata   <= wdata_r;
    m_wstrb   <= wstrb_r;
    m_wlast   <= wlast_r;
    m_wvalid  <= wvalid_r;
    m_wid     <= (others => '0');

    m_bready  <= bready_r;

    busy        <= '0' when state = IDLE else '1';
    done        <= done_r;
    frame_done  <= frame_done_r;
    acc_drained <= not acc_out;
    err         <= err_r;

end architecture rtl;
