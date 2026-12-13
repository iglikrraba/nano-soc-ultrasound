-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- cpcw_csr - LWH2F register file for the CPWC beamformer.
--
-- The layout below is the ratified UAPI in sw/include/us_csr_map.h, which is
-- owned by ADR-0003. The header is the authority: the driver's probe refuses a
-- fabric whose major version differs, and reads VERSION, LATERAL, DEPTH and
-- SAMPLES to prove the address map it compiled against is the one in front of
-- it. Nothing in this block may be renumbered without a superseding ADR.
--
--   0x000 VERSION          RO   0x0002_0100 (major 2: banked ACC, W1S IRQ mask)
--   0x004 CONTROL          RW   [0] ENABLE, [1] SOFT_RESET (self-clearing,
--                               drained abort), [2] IRQ_GLOBAL_EN,
--                               [3] SINGLE_SHOT (one arm)
--   0x008 STATUS           RO   [0] BUSY, [1] IDLE, [2] TABLE_LOADED (all ten
--                               ANGLE_COS_SIN words written), [3] ACC_IN_DDR,
--                               [4] ERR_BVALID
--   0x00C IRQ_STATUS       W1C  [0] frame done Core 1, [1] frame done Core 0,
--                               [2] error
--   0x010 IRQ_ENABLE       W1S  same three bits; read = mask, reset masked (0)
--   0x014 N_PW             RW   clamped to {1,3,5} on write
--   0x018 FRAME_SEQ        RO   frame in PIXEL_POOL
--   0x01C ANGLE_SEQ        RO   angle index in flight
--   0x020 ANGLE_TABLE      RW   5 x u32 Q1.15 rad (0x020..0x033)
--   0x038 GAIN_SHIFT       RW   [4:0]
--   0x03C LOG_MODE         RW   [0] 0 = 0.235 dB/LSB, 1 = 0.47 dB/LSB
--   0x040 LATERAL          RO   256
--   0x044 DEPTH            RO   768
--   0x048 ELEMENTS         RO   128
--   0x04C SAMPLES          RO   1,792  (n_ax, not the 512-deep ring)
--   0x050 RF_POOL          RW   RF bank base for the next frame
--   0x054 ACC_POOL         RW   ACC0 base; the sequencer adds (FRAME_SEQ & 1)
--                               * 0xC0000 for the bank
--   0x058 PIXEL_POOL       RW   PIX bank base for the next frame
--   0x05C FRAME_COUNT      RO   completed-frame count
--   0x060 DROP_COUNT       RW   host-ingest drops, last frame
--   0x064 SCRATCH          RW   liveness / read-write probe
--   0x068..0x06F RESERVED  RO   read 0
--   0x070 ANGLE_COS_SIN    RW   10 x i32 Q2.21, interleaved (cos,sin) per angle
--   0x098 LOG_REF_PEAK     RW   raw Q0 envelope peak, 18-bit, one frame lagged
--   0x09C FRAME_PEAK_ENV   RO   envelope peak of the last frame (18-bit)
--   0x0A0 IRQ_ENABLE_CLR   W1C  clears IRQ_ENABLE bits; reads 0
--
-- STATUS is read-only; its sticky bits (TABLE_LOADED, ACC_IN_DDR, ERR_BVALID)
-- are cleared by CONTROL.SOFT_RESET, never by a write to STATUS. IRQ_STATUS is
-- the only W1C register and the two GIC lines are LEVEL-sensitive: software
-- drops a line by writing 1 to the bit (AGENTS.md #8).
--
-- 0x100..0x1AF is a *provisional* Phase-0 debug block, not part of the UAPI:
-- the static pixel/geometry/f2s programming the pre-sequencer skeleton needs to
-- exercise the datapath at all. The Phase-1 pixel sequencer replaces it in
-- Milestone B, and the block then disappears. The driver never touches it.
--
--   0x100 XP_Q6           0x108 PITCH_Q6      0x110 INV_Z        0x118 ROW_INDEX
--   0x104 Z_Q6            0x10C TWO_FNUM      0x114 TX_Q6        0x11C COL_INDEX
--   0x120..0x15C X_FIRST[0..15]
--   0x160 APOD_WR         0x164 APOD_DATA
--   0x168 GEOM_ROW        0x16C GEOM_SEL      0x170 GEOM_DATA    0x174 GEOM_WE
--   0x180..0x18C F2S0 {BASE,BEATS,GO,COUNT}
--   0x190..0x19C F2S1 {BASE,BEATS,GO,COUNT}
--   0x1A0..0x1AC F2S2 {BASE,BEATS,GO,COUNT}
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;
use work.cpcw_defaults_pkg.all;

entity cpcw_csr is
    port (
        clk        : in  std_logic;
        rst_n      : in  std_logic;

        -- LWH2F AXI3 slave
        s_awid     : in  std_logic_vector(11 downto 0);
        s_awaddr   : in  std_logic_vector(19 downto 0);
        s_awlen    : in  std_logic_vector(3 downto 0);
        s_awsize   : in  std_logic_vector(2 downto 0);
        s_awburst  : in  std_logic_vector(1 downto 0);
        s_awlock   : in  std_logic_vector(1 downto 0);
        s_awcache  : in  std_logic_vector(3 downto 0);
        s_awprot   : in  std_logic_vector(2 downto 0);
        s_awvalid  : in  std_logic;
        s_awready  : out std_logic;
        s_wid      : in  std_logic_vector(11 downto 0);
        s_wdata    : in  std_logic_vector(31 downto 0);
        s_wstrb    : in  std_logic_vector(3 downto 0);
        s_wlast    : in  std_logic;
        s_wvalid   : in  std_logic;
        s_wready   : out std_logic;
        s_bid      : out std_logic_vector(11 downto 0);
        s_bresp    : out std_logic_vector(1 downto 0);
        s_bvalid   : out std_logic;
        s_bready   : in  std_logic;
        s_arid     : in  std_logic_vector(11 downto 0);
        s_araddr   : in  std_logic_vector(19 downto 0);
        s_arlen    : in  std_logic_vector(3 downto 0);
        s_arsize   : in  std_logic_vector(2 downto 0);
        s_arburst  : in  std_logic_vector(1 downto 0);
        s_arlock   : in  std_logic_vector(1 downto 0);
        s_arcache  : in  std_logic_vector(3 downto 0);
        s_arprot   : in  std_logic_vector(2 downto 0);
        s_arvalid  : in  std_logic;
        s_arready  : out std_logic;
        s_rid      : out std_logic_vector(11 downto 0);
        s_rdata    : out std_logic_vector(31 downto 0);
        s_rresp    : out std_logic_vector(1 downto 0);
        s_rlast    : out std_logic;
        s_rvalid   : out std_logic;
        s_rready   : in  std_logic;

        -- Datapath control
        enable      : out std_logic;
        start       : out std_logic;
        -- One-clock pulse on a CONTROL write with bit 1 set (the drained abort
        -- command, ADR-0003 amendment 2026-12-12 A3). Not stored.
        soft_reset  : out std_logic;
        n_pw        : out unsigned(2 downto 0);
        gain_shift  : out unsigned(4 downto 0);
        debug_x2    : out std_logic;
        rf_pool     : out unsigned(31 downto 0);
        acc_pool    : out unsigned(31 downto 0);
        pix_pool    : out unsigned(31 downto 0);
        xp_q6       : out t_x_q6;
        z_q6        : out t_z_q6;
        pitch_q6    : out t_x_q6;
        two_fnum    : out t_two_fnum;
        inv_z       : out t_inv_z;
        tx_q6       : out t_tx_q6;
        cos_q21     : out signed(23 downto 0);
        sin_q21     : out signed(23 downto 0);
        -- All five Q2.21 pairs, for the frame-start shadow (A4). The muxed
        -- pair above stays for the AXI harness and for a static single-angle
        -- probe; the datapath uses the shadow.
        cos_all     : out t_q21_arr;
        sin_all     : out t_q21_arr;
        x_first     : out t_x_arr;
        log_ref     : out unsigned(17 downto 0);
        -- Angle whose Q2.21 cos/sin pair the delay engine is using. The
        -- sequencer owns it; the default keeps a static single-angle test
        -- (and every pre-sequencer harness) on angle 0.
        angle_sel   : in  unsigned(2 downto 0) := (others => '0');
        row_index   : out unsigned(C_ROW_DEPTH_AW-1 downto 0);
        col_index   : out unsigned(7 downto 0);

        -- Shadow-LUT and geometry write ports
        apod_we     : out std_logic;
        apod_lane   : out unsigned(C_LANES_LOG2-1 downto 0);
        apod_addr   : out unsigned(C_APOD_AW-1 downto 0);
        apod_data   : out t_apod;
        geom_we     : out std_logic;
        geom_row    : out unsigned(C_ROW_DEPTH_AW-1 downto 0);
        geom_sel    : out unsigned(1 downto 0);
        geom_data   : out std_logic_vector(31 downto 0);

        -- F2S control
        f2s0_go     : out std_logic;
        f2s0_base   : out unsigned(31 downto 0);
        f2s0_beats  : out unsigned(4 downto 0);
        f2s1_go     : out std_logic;
        f2s1_base   : out unsigned(31 downto 0);
        f2s1_beats  : out unsigned(4 downto 0);
        f2s2_go     : out std_logic;
        f2s2_base   : out unsigned(31 downto 0);
        f2s2_beats  : out unsigned(4 downto 0);

        -- Status inputs
        f2s0_done   : in  std_logic;
        f2s1_done   : in  std_logic;
        f2s2_done   : in  std_logic;
        any_err     : in  std_logic;
        f2s0_busy   : in  std_logic;
        f2s1_busy   : in  std_logic;
        f2s2_busy   : in  std_logic;
        f2s0_count  : in  unsigned(15 downto 0);
        f2s1_count  : in  unsigned(15 downto 0);
        f2s2_count  : in  unsigned(15 downto 0);
        frame_peak  : in  unsigned(17 downto 0);
        frame_done  : in  std_logic;
        frame_seq   : in  unsigned(15 downto 0);
        angle_seq   : in  unsigned(2 downto 0) := (others => '0');
        seq_busy    : in  std_logic := '0';

        -- '1' after any write in the 0x100+ debug block; lets the core replace
        -- the reset geometry with the static PICMUS/cocotb override.
        debug_override : out std_logic;

        -- Level-sensitive interrupt sources (W1C is the clear path).
        -- irq0 is f2h_irq0[0] -> GIC 72 -> CPU1, irq1 is f2h_irq0[1] ->
        -- GIC 73 -> CPU0 (AGENTS.md #8, ADR-0003 #1).
        irq0        : out std_logic;
        irq1        : out std_logic
    );
end entity cpcw_csr;

architecture rtl of cpcw_csr is

    constant C_VERSION : std_logic_vector(31 downto 0) := x"0002_0100";

    -- Geometry reported to the driver. These are the values in
    -- sw/include/us_csr_map.h, derived from cpcw_pkg so they cannot drift.
    constant C_LATERAL  : natural := C_COL_WIDTH;        -- 256
    constant C_DEPTH    : natural := C_ROW_DEPTH;        -- 768
    constant C_ELEMENTS : natural := C_CHANNELS;         -- 128
    constant C_SAMPLES  : natural := C_RECORD_SAMPLES;   -- 1792

    -- AXI WSTRB is byte granularity: bits whose strobe is low keep the old
    -- value. Every RW register goes through this merge so a zero strobe is a
    -- no-op instead of a silent full-word write (AGENTS.md RTL invariant 7).
    function byte_mask(strb : std_logic_vector(3 downto 0))
        return std_logic_vector is
        variable m : std_logic_vector(31 downto 0) := (others => '0');
    begin
        for b in 0 to 3 loop
            if strb(b) = '1' then
                m(8*b+7 downto 8*b) := (others => '1');
            end if;
        end loop;
        return m;
    end function;

    function merge_strb(old_v : std_logic_vector(31 downto 0);
                        new_v : std_logic_vector(31 downto 0);
                        strb  : std_logic_vector(3 downto 0))
        return std_logic_vector is
        variable m : std_logic_vector(31 downto 0);
    begin
        m := byte_mask(strb);
        return (old_v and not m) or (new_v and m);
    end function;

    -- Same merge, truncated to the register width. The result is sliced from a
    -- variable, not from a function call: GHDL rejects a slice whose direction
    -- would be taken from a call's return value.
    function merge_strb_lo(old_v : std_logic_vector(31 downto 0);
                           new_v : std_logic_vector(31 downto 0);
                           strb  : std_logic_vector(3 downto 0);
                           width : natural)
        return std_logic_vector is
        variable r : std_logic_vector(31 downto 0);
    begin
        r := merge_strb(old_v, new_v, strb);
        return r(width - 1 downto 0);
    end function;

    signal we      : std_logic;
    -- Delta-0 initial values; the bus slave drives all five combinationally.
    signal addr    : unsigned(11 downto 0) := (others => '0');
    signal raddr   : unsigned(11 downto 0) := (others => '0');
    signal wdata   : std_logic_vector(31 downto 0) := (others => '0');
    signal strb    : std_logic_vector(3 downto 0) := (others => '0');
    signal rdata   : std_logic_vector(31 downto 0) := (others => '0');

    -- Ratified map state
    signal ctrl_r        : std_logic_vector(3 downto 0) := (others => '0');
    signal status_sticky : std_logic_vector(2 downto 0) := (others => '0');
    signal irq_status_r  : std_logic_vector(2 downto 0) := (others => '0');
    signal irq_enable_r  : std_logic_vector(2 downto 0) := (others => '0');
    signal npw_r         : std_logic_vector(2 downto 0) := (others => '0');
    signal gain_r        : std_logic_vector(4 downto 0) := (others => '0');
    signal log_mode_r    : std_logic := '0';
    signal start_r       : std_logic := '0';
    signal dbg_ovr       : std_logic := '0';
    signal any_err_d     : std_logic := '0';   -- rising-edge detect for ERR

    type t_u32_arr5  is array (0 to 4) of std_logic_vector(31 downto 0);
    type t_u32_arr10 is array (0 to 9) of std_logic_vector(31 downto 0);

    signal angle_tbl : t_u32_arr5 := (others => (others => '0'));
    signal cos_sin   : t_u32_arr10 := (others => (others => '0'));
    -- Which of the ten Q2.21 words have been written since reset. TABLE_LOADED
    -- is "all ten seen", not "any Q1.15 word seen": the delay engine multiplies
    -- with ANGLE_COS_SIN, so that is the table whose completeness matters
    -- (ADR-0003 amendment 2026-12-12, A5.4).
    signal cs_seen   : std_logic_vector(9 downto 0) := (others => '0');

    signal rf_pool_r   : std_logic_vector(31 downto 0) := (others => '0');
    signal acc_pool_r  : std_logic_vector(31 downto 0) := (others => '0');
    signal pix_pool_r  : std_logic_vector(31 downto 0) := (others => '0');
    signal frame_cnt   : std_logic_vector(31 downto 0) := (others => '0');
    signal drop_r      : std_logic_vector(31 downto 0) := (others => '0');
    signal scratch_r   : std_logic_vector(31 downto 0) := (others => '0');
    signal logref_r    : std_logic_vector(17 downto 0) := (others => '0');

    -- Provisional Phase-0 debug block (0x100..0x1AF)
    signal xp_r    : std_logic_vector(15 downto 0) := (others => '0');
    signal z_r     : std_logic_vector(15 downto 0) := (others => '0');
    signal pitch_r : std_logic_vector(15 downto 0) := (others => '0');
    signal fnum_r  : std_logic_vector(13 downto 0) := (others => '0');
    signal invz_r  : std_logic_vector(17 downto 0) := (others => '0');
    signal tx_r    : std_logic_vector(17 downto 0) := (others => '0');
    signal row_r   : std_logic_vector(9 downto 0) := (others => '0');
    signal col_r   : std_logic_vector(7 downto 0) := (others => '0');

    signal xf : t_x_arr := C_DEFAULT_X_FIRST;

    signal apod_wr_r : std_logic_vector(31 downto 0) := (others => '0');
    signal apod_d_r  : std_logic_vector(15 downto 0) := (others => '0');

    signal grow_r  : std_logic_vector(9 downto 0) := (others => '0');
    signal gsel_r  : std_logic_vector(1 downto 0) := (others => '0');
    signal gdata_r : std_logic_vector(31 downto 0) := (others => '0');

    signal go0, go1, go2 : std_logic := '0';
    signal f2s0_base_r : unsigned(31 downto 0) := (others => '0');
    signal f2s0_b_r    : unsigned(4 downto 0) := (others => '0');
    signal f2s1_base_r : unsigned(31 downto 0) := (others => '0');
    signal f2s1_b_r    : unsigned(4 downto 0) := (others => '0');
    signal f2s2_base_r : unsigned(31 downto 0) := (others => '0');
    signal f2s2_b_r    : unsigned(4 downto 0) := (others => '0');

    signal addr_i : natural range 0 to 4095;
    signal raddr_i : natural range 0 to 4095;

begin

    addr_i  <= to_integer(addr);
    raddr_i <= to_integer(raddr);

    u_bus : entity work.axi3_csr_slave
        generic map (
            c_addr_bits => 20,
            c_id_bits   => 12
        )
        port map (
            clk => clk, rst_n => rst_n,
            s_awid => s_awid, s_awaddr => s_awaddr, s_awlen => s_awlen,
            s_awsize => s_awsize, s_awburst => s_awburst, s_awlock => s_awlock,
            s_awcache => s_awcache, s_awprot => s_awprot,
            s_awvalid => s_awvalid, s_awready => s_awready,
            s_wid => s_wid, s_wdata => s_wdata, s_wstrb => s_wstrb,
            s_wlast => s_wlast, s_wvalid => s_wvalid, s_wready => s_wready,
            s_bid => s_bid, s_bresp => s_bresp, s_bvalid => s_bvalid,
            s_bready => s_bready,
            s_arid => s_arid, s_araddr => s_araddr, s_arlen => s_arlen,
            s_arsize => s_arsize, s_arburst => s_arburst, s_arlock => s_arlock,
            s_arcache => s_arcache, s_arprot => s_arprot,
            s_arvalid => s_arvalid, s_arready => s_arready,
            s_rid => s_rid, s_rdata => s_rdata, s_rresp => s_rresp,
            s_rlast => s_rlast, s_rvalid => s_rvalid, s_rready => s_rready,
            reg_we => we, reg_addr => addr, reg_raddr => raddr,
            reg_wdata => wdata,
            reg_strb => strb, reg_rdata => rdata
        );

    ---------------------------------------------------------------------------
    -- Write decode. One 32-bit word per register, WSTRB honoured.
    --
    -- Order inside one clock:
    --   1. decode the write (W1C clears here),
    --   2. apply SOFT_RESET (self-clearing, never stored),
    --   3. apply sticky events, so a coincident event wins over a W1C clear.
    ---------------------------------------------------------------------------
    process (clk)
        variable soft : boolean;
        variable m    : std_logic_vector(31 downto 0);
        variable idx  : natural;
        variable seen : std_logic_vector(9 downto 0);
        variable npw_v : std_logic_vector(2 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                ctrl_r        <= (others => '0');
                status_sticky <= (others => '0');
                irq_status_r  <= (others => '0');
                irq_enable_r  <= (others => '0');
                npw_r         <= (others => '0');
                gain_r        <= (others => '0');
                log_mode_r    <= '0';
                start_r       <= '0';
                dbg_ovr       <= '0';
                any_err_d     <= '0';
                angle_tbl     <= (others => (others => '0'));
                cos_sin       <= (others => (others => '0'));
                cs_seen       <= (others => '0');
                rf_pool_r     <= (others => '0');
                acc_pool_r    <= (others => '0');
                pix_pool_r    <= (others => '0');
                frame_cnt     <= (others => '0');
                drop_r        <= (others => '0');
                scratch_r     <= (others => '0');
                logref_r      <= (others => '0');
                xp_r          <= (others => '0');
                z_r           <= (others => '0');
                pitch_r       <= std_logic_vector(C_DEFAULT_PITCH_Q6);
                fnum_r        <= std_logic_vector(C_DEFAULT_TWO_FNUM);
                invz_r        <= (others => '0');
                tx_r          <= (others => '0');
                row_r         <= (others => '0');
                col_r         <= (others => '0');
                xf            <= C_DEFAULT_X_FIRST;
                apod_wr_r     <= (others => '0');
                apod_d_r      <= (others => '0');
                grow_r        <= (others => '0');
                gsel_r        <= (others => '0');
                gdata_r       <= (others => '0');
                go0 <= '0'; go1 <= '0'; go2 <= '0';
                f2s0_base_r   <= (others => '0');
                f2s1_base_r   <= (others => '0');
                f2s2_base_r   <= (others => '0');
                f2s0_b_r      <= (others => '0');
                f2s1_b_r      <= (others => '0');
                f2s2_b_r      <= (others => '0');
            else
                soft := false;
                m    := byte_mask(strb);
                go0  <= '0';
                go1  <= '0';
                go2  <= '0';
                start_r <= '0';

                if we = '1' then
                    if addr_i >= 16#100# and addr_i <= 16#15C# then
                        dbg_ovr <= '1';
                    end if;
                    case addr_i is
                        ---------------------------------------------------------
                        -- Ratified UAPI (sw/include/us_csr_map.h)
                        ---------------------------------------------------------
                        when 16#000# =>
                            null;                       -- VERSION is read-only
                        when 16#004# =>
                            -- CONTROL. Bit 1 is a command, not state: it is
                            -- never stored, so it self-clears. A store that
                            -- does not cover byte 0 cannot command anything.
                            if strb(0) = '1' then
                                if wdata(1) = '1' then
                                    soft := true;
                                else
                                    ctrl_r(0) <= wdata(0);
                                    ctrl_r(2) <= wdata(2);
                                    if wdata(3) = '1' then
                                        start_r <= '1';
                                    end if;
                                end if;
                            end if;
                        when 16#008# =>
                            null;                       -- STATUS is read-only
                        when 16#00C# =>
                            irq_status_r <= irq_status_r and
                                            not (wdata(2 downto 0) and m(2 downto 0));
                        when 16#010# =>
                            -- IRQ_ENABLE is write-1-to-SET (A5.1). A store can
                            -- only add enables, so Core 1's bit 0 and Core 0's
                            -- bits 1-2 cannot lose each other to a lost
                            -- read-modify-write.
                            irq_enable_r <= irq_enable_r or (wdata(2 downto 0) and m(2 downto 0));
                        when 16#014# =>
                            -- N_PW is clamped to {1, 3, 5} on write (A5.2), so a
                            -- stored 6/7 can never walk a sixth angle past the
                            -- five-entry ANGLE_COS_SIN table or the RF arena.
                            npw_v := (npw_r and not m(2 downto 0)) or
                                     (wdata(2 downto 0) and m(2 downto 0));
                            if unsigned(npw_v) <= 1 then
                                npw_r <= "001";
                            elsif unsigned(npw_v) <= 3 then
                                npw_r <= "011";
                            else
                                npw_r <= "101";
                            end if;
                        when 16#018# | 16#01C# =>
                            null;                       -- FRAME_SEQ / ANGLE_SEQ RO
                        when 16#038# =>
                            gain_r <= (gain_r and not m(4 downto 0)) or
                                      (wdata(4 downto 0) and m(4 downto 0));
                        when 16#03C# =>
                            log_mode_r <= (log_mode_r and not m(0)) or
                                          (wdata(0) and m(0));
                        when 16#050# =>
                            rf_pool_r <= merge_strb(rf_pool_r, wdata, strb);
                        when 16#054# =>
                            acc_pool_r <= merge_strb(acc_pool_r, wdata, strb);
                        when 16#058# =>
                            pix_pool_r <= merge_strb(pix_pool_r, wdata, strb);
                        when 16#060# =>
                            drop_r <= merge_strb(drop_r, wdata, strb);
                        when 16#064# =>
                            scratch_r <= merge_strb(scratch_r, wdata, strb);
                        when 16#098# =>
                            logref_r <= (logref_r and not m(17 downto 0)) or
                                        (wdata(17 downto 0) and m(17 downto 0));
                        when 16#0A0# =>
                            -- IRQ_ENABLE_CLR: write-1-to-clear (A5.1).
                            irq_enable_r <= irq_enable_r and
                                            not (wdata(2 downto 0) and m(2 downto 0));
                        ---------------------------------------------------------
                        -- Provisional Phase-0 debug block
                        ---------------------------------------------------------
                        when 16#100# => xp_r    <= merge_strb_lo(std_logic_vector(resize(unsigned(xp_r), 32)), wdata, strb, 16);
                        when 16#104# => z_r     <= merge_strb_lo(std_logic_vector(resize(unsigned(z_r), 32)), wdata, strb, 16);
                        when 16#108# => pitch_r <= merge_strb_lo(std_logic_vector(resize(unsigned(pitch_r), 32)), wdata, strb, 16);
                        when 16#10C# => fnum_r  <= merge_strb_lo(std_logic_vector(resize(unsigned(fnum_r), 32)), wdata, strb, 14);
                        when 16#110# => invz_r  <= merge_strb_lo(std_logic_vector(resize(unsigned(invz_r), 32)), wdata, strb, 18);
                        when 16#114# => tx_r    <= merge_strb_lo(std_logic_vector(resize(unsigned(tx_r), 32)), wdata, strb, 18);
                        when 16#118# => row_r   <= merge_strb_lo(std_logic_vector(resize(unsigned(row_r), 32)), wdata, strb, 10);
                        when 16#11C# => col_r   <= merge_strb_lo(std_logic_vector(resize(unsigned(col_r), 32)), wdata, strb, 8);
                        when 16#160# => apod_wr_r <= merge_strb(apod_wr_r, wdata, strb);
                        when 16#164# => apod_d_r  <= merge_strb_lo(std_logic_vector(resize(unsigned(apod_d_r), 32)), wdata, strb, 16);
                        when 16#168# => grow_r  <= merge_strb_lo(std_logic_vector(resize(unsigned(grow_r), 32)), wdata, strb, 10);
                        when 16#16C# => gsel_r  <= merge_strb_lo(std_logic_vector(resize(unsigned(gsel_r), 32)), wdata, strb, 2);
                        when 16#170# => gdata_r <= merge_strb(gdata_r, wdata, strb);
                        when 16#180# => f2s0_base_r <= unsigned(merge_strb(std_logic_vector(f2s0_base_r), wdata, strb));
                        when 16#184# => f2s0_b_r <= unsigned(merge_strb_lo(std_logic_vector(resize(f2s0_b_r, 32)), wdata, strb, 5));
                        when 16#188# => go0 <= wdata(0) and strb(0);
                        when 16#190# => f2s1_base_r <= unsigned(merge_strb(std_logic_vector(f2s1_base_r), wdata, strb));
                        when 16#194# => f2s1_b_r <= unsigned(merge_strb_lo(std_logic_vector(resize(f2s1_b_r, 32)), wdata, strb, 5));
                        when 16#198# => go1 <= wdata(0) and strb(0);
                        when 16#1A0# => f2s2_base_r <= unsigned(merge_strb(std_logic_vector(f2s2_base_r), wdata, strb));
                        when 16#1A4# => f2s2_b_r <= unsigned(merge_strb_lo(std_logic_vector(resize(f2s2_b_r, 32)), wdata, strb, 5));
                        when 16#1A8# => go2 <= wdata(0) and strb(0);
                        when others =>
                            if addr_i >= 16#020# and addr_i <= 16#033# and
                               (addr_i mod 4) = 0 then
                                idx := (addr_i - 16#020#) / 4;
                                angle_tbl(idx) <= merge_strb(angle_tbl(idx),
                                                             wdata, strb);
                            elsif addr_i >= 16#070# and addr_i <= 16#097# and
                                  (addr_i mod 4) = 0 then
                                idx := (addr_i - 16#070#) / 4;
                                cos_sin(idx) <= merge_strb(cos_sin(idx),
                                                           wdata, strb);
                                -- TABLE_LOADED means "all ten Q2.21 words
                                -- written", because these are the coefficients
                                -- the delay engine multiplies with (A5.4).
                                seen := cs_seen;
                                seen(idx) := '1';
                                cs_seen <= seen;
                                if seen = "1111111111" then
                                    status_sticky(0) <= '1';
                                end if;
                            elsif addr_i >= 16#120# and addr_i <= 16#15C# and
                                  (addr_i mod 4) = 0 then
                                idx := (addr_i - 16#120#) / 4;
                                xf(idx) <= signed(merge_strb_lo(
                                    std_logic_vector(resize(unsigned(xf(idx)), 32)),
                                    wdata, strb, 16));
                            end if;
                    end case;
                end if;

                -- 2. Soft reset: self-clearing datapath reset. Everything the
                -- driver re-programs at START is cleared; the provisional
                -- debug block is not (it is not part of the frame path).
                if soft then
                    ctrl_r        <= (others => '0');
                    status_sticky <= (others => '0');
                    irq_status_r  <= (others => '0');
                    irq_enable_r  <= (others => '0');
                    frame_cnt     <= (others => '0');
                    start_r       <= '0';
                    dbg_ovr       <= '0';
                    cs_seen       <= (others => '0');
                end if;

                any_err_d <= any_err;

                -- 3. Sticky events / interrupt sources, after the W1C clear.
                if frame_done = '1' then
                    irq_status_r(0) <= '1';   -- Core 1, GIC 72
                    irq_status_r(1) <= '1';   -- Core 0, GIC 73
                    frame_cnt <= std_logic_vector(unsigned(frame_cnt) + 1);
                end if;
                if f2s2_done = '1' then
                    status_sticky(1) <= '1';  -- ACC_IN_DDR (final BVALID seen)
                end if;
                -- The error flags latch on the *rising edge* of `any_err`, not
                -- on its level.  The fabric's error source is sticky until
                -- SOFT_RESET, and since A3 the reset is a drained command: the
                -- source stays high for the whole drain, so a level latch
                -- re-armed the bit on every clock after the reset was written
                -- and software was left staring at an error the fabric had
                -- already cleared (ADR-0003 amendment 2026-12-12, A3/A5).
                if any_err = '1' and any_err_d = '0' then
                    irq_status_r(2)  <= '1';
                    status_sticky(2) <= '1';  -- ERR_BVALID
                end if;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Read mux (combinational: the bus slave registers the value).
    ---------------------------------------------------------------------------
    process (all)
        variable v   : std_logic_vector(31 downto 0);
        variable idx : natural;
    begin
        v := (others => '0');
        -- The read address is ARADDR, never the last AW address: AW and AR are
        -- captured independently by axi3_csr_slave.
        case raddr_i is
            ---------------------------------------------------------------
            -- Ratified UAPI
            ---------------------------------------------------------------
            when 16#000# => v := C_VERSION;
            when 16#004# => v := std_logic_vector(resize(unsigned(ctrl_r), 32));
            when 16#008# =>
                v(0) := f2s0_busy or f2s1_busy or f2s2_busy or seq_busy;  -- BUSY
                v(1) := not (f2s0_busy or f2s1_busy or f2s2_busy or seq_busy);
                v(4 downto 2) := status_sticky;
            when 16#00C# => v := std_logic_vector(resize(unsigned(irq_status_r), 32));
            when 16#010# => v := std_logic_vector(resize(unsigned(irq_enable_r), 32));
            when 16#014# => v := std_logic_vector(resize(unsigned(npw_r), 32));
            when 16#018# => v := std_logic_vector(resize(frame_seq, 32));
            when 16#01C# => v := std_logic_vector(resize(angle_seq, 32));
            when 16#038# => v := std_logic_vector(resize(unsigned(gain_r), 32));
            when 16#03C# => v := (0 => log_mode_r, others => '0');
            when 16#040# => v := std_logic_vector(to_unsigned(C_LATERAL, 32));
            when 16#044# => v := std_logic_vector(to_unsigned(C_DEPTH, 32));
            when 16#048# => v := std_logic_vector(to_unsigned(C_ELEMENTS, 32));
            when 16#04C# => v := std_logic_vector(to_unsigned(C_SAMPLES, 32));
            when 16#050# => v := rf_pool_r;
            when 16#054# => v := acc_pool_r;
            when 16#058# => v := pix_pool_r;
            when 16#05C# => v := frame_cnt;
            when 16#060# => v := drop_r;
            when 16#064# => v := scratch_r;
            when 16#098# => v := std_logic_vector(resize(unsigned(logref_r), 32));
            when 16#09C# => v := std_logic_vector(resize(frame_peak, 32));
            ---------------------------------------------------------------
            -- Provisional Phase-0 debug block
            ---------------------------------------------------------------
            when 16#100# => v := std_logic_vector(resize(signed(xp_r), 32));
            when 16#104# => v := std_logic_vector(resize(unsigned(z_r), 32));
            when 16#108# => v := std_logic_vector(resize(signed(pitch_r), 32));
            when 16#10C# => v := std_logic_vector(resize(unsigned(fnum_r), 32));
            when 16#110# => v := std_logic_vector(resize(unsigned(invz_r), 32));
            when 16#114# => v := std_logic_vector(resize(signed(tx_r), 32));
            when 16#118# => v := std_logic_vector(resize(unsigned(row_r), 32));
            when 16#11C# => v := std_logic_vector(resize(unsigned(col_r), 32));
            when 16#160# => v := apod_wr_r;
            when 16#164# => v := std_logic_vector(resize(unsigned(apod_d_r), 32));
            when 16#168# => v := std_logic_vector(resize(unsigned(grow_r), 32));
            when 16#16C# => v := std_logic_vector(resize(unsigned(gsel_r), 32));
            when 16#170# => v := gdata_r;
            when 16#180# => v := std_logic_vector(f2s0_base_r);
            when 16#184# => v := std_logic_vector(resize(f2s0_b_r, 32));
            when 16#18C# => v := std_logic_vector(resize(f2s0_count, 32));
            when 16#190# => v := std_logic_vector(f2s1_base_r);
            when 16#194# => v := std_logic_vector(resize(f2s1_b_r, 32));
            when 16#19C# => v := std_logic_vector(resize(f2s1_count, 32));
            when 16#1A0# => v := std_logic_vector(f2s2_base_r);
            when 16#1A4# => v := std_logic_vector(resize(f2s2_b_r, 32));
            when 16#1AC# => v := std_logic_vector(resize(f2s2_count, 32));
            when others =>
                if raddr_i >= 16#020# and raddr_i <= 16#033# and
                   (raddr_i mod 4) = 0 then
                    idx := (raddr_i - 16#020#) / 4;
                    v := angle_tbl(idx);
                elsif raddr_i >= 16#070# and raddr_i <= 16#097# and
                      (raddr_i mod 4) = 0 then
                    idx := (raddr_i - 16#070#) / 4;
                    v := cos_sin(idx);
                elsif raddr_i >= 16#120# and raddr_i <= 16#15C# and
                      (raddr_i mod 4) = 0 then
                    idx := (raddr_i - 16#120#) / 4;
                    v := std_logic_vector(resize(xf(idx), 32));
                elsif raddr_i >= 16#068# and raddr_i <= 16#06F# then
                    v := (others => '0');    -- RESERVED
                else
                    v := (others => '0');
                end if;
        end case;
        rdata <= v;
    end process;

    ---------------------------------------------------------------------------
    -- Outputs
    ---------------------------------------------------------------------------
    enable     <= ctrl_r(0);
    start      <= start_r;
    -- Same condition the write decode uses for `soft`: CONTROL byte 0 with
    -- bit 1 set. One fabric clock wide, never stored.
    soft_reset <= '1' when we = '1' and addr_i = 16#004# and strb(0) = '1' and
                           wdata(1) = '1' else '0';
    n_pw       <= unsigned(npw_r);
    gain_shift <= unsigned(gain_r);
    debug_x2   <= log_mode_r;
    debug_override <= dbg_ovr;
    rf_pool    <= unsigned(rf_pool_r);
    acc_pool   <= unsigned(acc_pool_r);
    pix_pool   <= unsigned(pix_pool_r);

    -- The delay engine uses the angle the sequencer selects; the rest of the
    -- table is programmed for the per-angle walk.
    cos_q21 <= signed(cos_sin(2 * to_integer(angle_sel))(23 downto 0));
    sin_q21 <= signed(cos_sin(2 * to_integer(angle_sel) + 1)(23 downto 0));

    gen_cos_sin_all : for a in 0 to C_ANGLES_MAX-1 generate
        cos_all(a) <= signed(cos_sin(2 * a)(23 downto 0));
        sin_all(a) <= signed(cos_sin(2 * a + 1)(23 downto 0));
    end generate gen_cos_sin_all;

    log_ref <= unsigned(logref_r);

    xp_q6     <= signed(xp_r);
    z_q6      <= unsigned(z_r);
    pitch_q6  <= signed(pitch_r);
    two_fnum  <= unsigned(fnum_r);
    inv_z     <= unsigned(invz_r);
    tx_q6     <= signed(tx_r);
    x_first   <= xf;
    row_index <= unsigned(row_r);
    col_index <= unsigned(col_r);

    -- Shadow write strobes are combinational on the bus cycle. The lane and
    -- index travel in the same APOD_WR word as the trigger, so they must come
    -- from the live WDATA, not from the register written at the same edge;
    -- otherwise the LUT records the previous lane every time.
    apod_we   <= '1' when we = '1' and addr_i = 16#160# and
                          strb(0) = '1' and strb(1) = '1' and
                          wdata(15) = '1' else '0';
    apod_lane <= unsigned(wdata(3 downto 0)) when (we = '1' and addr_i = 16#160#)
                 else unsigned(apod_wr_r(3 downto 0));
    apod_addr <= unsigned(wdata(10 downto 4)) when (we = '1' and addr_i = 16#160#)
                 else unsigned(apod_wr_r(10 downto 4));
    apod_data <= unsigned(apod_d_r);

    geom_we   <= '1' when we = '1' and addr_i = 16#174# and
                          strb(0) = '1' and wdata(0) = '1' else '0';
    geom_row  <= unsigned(grow_r);
    geom_sel  <= unsigned(gsel_r);
    geom_data <= gdata_r;

    f2s0_go    <= go0;
    f2s0_base  <= f2s0_base_r;
    f2s0_beats <= f2s0_b_r;
    f2s1_go    <= go1;
    f2s1_base  <= f2s1_base_r;
    f2s1_beats <= f2s1_b_r;
    f2s2_go    <= go2;
    f2s2_base  <= f2s2_base_r;
    f2s2_beats <= f2s2_b_r;

    -- Level-sensitive, gated by IRQ_ENABLE and the master enable. If either
    -- side did not enable, the line stays low and the source bit stays set
    -- for when it does. IRQ_GLOBAL_EN default is 0, so nothing fires before
    -- the first CONTROL arm.
    irq0 <= irq_status_r(0) and irq_enable_r(0) and ctrl_r(2);
    irq1 <= (irq_status_r(1) and irq_enable_r(1) and ctrl_r(2)) or
            (irq_status_r(2) and irq_enable_r(2) and ctrl_r(2));

end architecture rtl;
