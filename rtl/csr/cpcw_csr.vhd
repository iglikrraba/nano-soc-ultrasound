-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- cpcw_csr - LWH2F register file for the beamformer skeleton.
--
-- This is the *fabric-side* register block behind the HPS lightweight bridge
-- (0xFF200000 window, 20-bit address). It is not the frozen UAPI: the driver
-- contract in sw/hps owns the offsets that software sees, and this block is the
-- thing that contract is eventually mapped onto. The offsets below are one
-- 32-bit word each, so the fit gate exercises a realistic decoder.
--
--   0x000 VERSION          RO   0x0003_0000
--   0x004 CTRL             RW   [0] enable, [1] start, [2] soft reset,
--                               [4:3] N_pw (1/3/5)
--   0x008 STATUS           W1C  [0] frame_done_core0, [1] frame_done_core1,
--                               [2] f2s0 done, [3] f2s1 done, [4] f2s2 done,
--                               [5] any error
--   0x00C GAIN             RW   [4:0] GAIN_SHIFT, [5] 0.47 dB/LSB debug
--   0x010 F2S0_BASE        RW   0x014 F2S0_BEATS  RW
--   0x018 F2S0_GO          WO   0x01C F2S0_COUNT  RO
--   0x020 F2S1_BASE        RW   0x024 F2S1_BEATS  RW
--   0x028 F2S1_GO          WO   0x02C F2S1_COUNT  RO
--   0x030 F2S2_BASE        RW   0x034 F2S2_BEATS  RW
--   0x038 F2S2_GO          WO   0x03C F2S2_COUNT  RO
--   0x040 XP_Q6            RW   Q9.6 pixel lateral
--   0x044 Z_Q6             RW   UQ10.6 depth
--   0x048 PITCH_Q6         RW   Q9.6 element pitch
--   0x04C TWO_FNUM         RW   2*F# in 1/64 sample units
--   0x050 INV_Z            RW   2^22 / z_q6
--   0x054 TX_Q6            RW   Q11.6 transmit leg (manual override)
--   0x058 ANGLE_COS_Q21    RW   Q2.21
--   0x05C ANGLE_SIN_Q21    RW   Q2.21
--   0x060..0x09C X_FIRST   RW   Q9.6, one per lane (16 words)
--   0x0A0 LOG_REF_PEAK     RW   previous frame peak, Q3.12 log2
--   0x0A4 FRAME_PEAK_ENV   RO
--   0x0A8 APOD_WR          WO   [3:0] lane, [10:4] index, [15] we
--   0x0AC APOD_DATA        RW   Q1.15
--   0x0B0 GEOM_ROW         RW   [9:0]
--   0x0B4 GEOM_SEL         RW   [1:0]
--   0x0B8 GEOM_DATA        RW
--   0x0BC GEOM_WE          WO   [0]
--   0x0C0 ROW_INDEX        RW   [9:0]
--   0x0C4 COL_INDEX        RW   [7:0]
--   0x0C8 FRAME_SEQ        RO
--   0x0CC SCRATCH          RW
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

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
        n_pw        : out unsigned(2 downto 0);
        gain_shift  : out unsigned(4 downto 0);
        debug_x2    : out std_logic;
        xp_q6       : out t_x_q6;
        z_q6        : out t_z_q6;
        pitch_q6    : out t_x_q6;
        two_fnum    : out t_two_fnum;
        inv_z       : out t_inv_z;
        tx_q6       : out t_tx_q6;
        cos_q21     : out signed(23 downto 0);
        sin_q21     : out signed(23 downto 0);
        x_first     : out t_x_arr;
        log_ref     : out unsigned(15 downto 0);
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
        f2s0_count  : in  unsigned(15 downto 0);
        f2s1_count  : in  unsigned(15 downto 0);
        f2s2_count  : in  unsigned(15 downto 0);
        frame_peak  : in  unsigned(17 downto 0);
        frame_done  : in  std_logic;
        frame_seq   : in  unsigned(15 downto 0);

        -- Level-sensitive interrupt source (W1C is the clear path)
        irq0        : out std_logic     -- GIC 40, CPU1
    );
end entity cpcw_csr;

architecture rtl of cpcw_csr is

    -- AXI WSTRB is byte granularity: bits whose strobe is low keep the old
    -- value. Every RW register goes through this merge so a zero strobe is a
    -- no-op instead of a silent full-word write.
    function merge_strb (old_v : std_logic_vector(31 downto 0);
                         new_v : std_logic_vector(31 downto 0);
                         strb  : std_logic_vector(3 downto 0))
                         return std_logic_vector is
        variable r : std_logic_vector(31 downto 0);
    begin
        for b in 0 to 3 loop
            if strb(b) = '1' then
                r(8*b+7 downto 8*b) := new_v(8*b+7 downto 8*b);
            else
                r(8*b+7 downto 8*b) := old_v(8*b+7 downto 8*b);
            end if;
        end loop;
        return r;
    end function merge_strb;

    signal we      : std_logic;
    -- Delta-0 initial values; the bus slave drives all five combinationally.
    signal addr    : unsigned(11 downto 0) := (others => '0');
    signal raddr   : unsigned(11 downto 0) := (others => '0');
    signal wdata   : std_logic_vector(31 downto 0) := (others => '0');
    signal strb    : std_logic_vector(3 downto 0) := (others => '0');
    signal rdata   : std_logic_vector(31 downto 0) := (others => '0');

    signal ctrl_r   : std_logic_vector(7 downto 0) := (others => '0');
    signal gain_r   : std_logic_vector(5 downto 0) := (others => '0');
    signal status_r : std_logic_vector(5 downto 0) := (others => '0');
    constant C_VERSION : std_logic_vector(31 downto 0) := x"0003_0000";

    signal f2s0_base_r : unsigned(31 downto 0) := (others => '0');
    signal f2s0_b_r    : unsigned(4 downto 0) := (others => '0');
    signal f2s1_base_r : unsigned(31 downto 0) := (others => '0');
    signal f2s1_b_r    : unsigned(4 downto 0) := (others => '0');
    signal f2s2_base_r : unsigned(31 downto 0) := (others => '0');
    signal f2s2_b_r    : unsigned(4 downto 0) := (others => '0');

    signal go0, go1, go2 : std_logic := '0';

    signal xp_r    : std_logic_vector(15 downto 0) := (others => '0');
    signal z_r     : std_logic_vector(15 downto 0) := (others => '0');
    signal pitch_r : std_logic_vector(15 downto 0) := (others => '0');
    signal fnum_r  : std_logic_vector(13 downto 0) := (others => '0');
    signal invz_r  : std_logic_vector(17 downto 0) := (others => '0');
    signal tx_r    : std_logic_vector(17 downto 0) := (others => '0');
    signal cos_r   : std_logic_vector(23 downto 0) := (others => '0');
    signal sin_r   : std_logic_vector(23 downto 0) := (others => '0');

    signal xf : t_x_arr := (others => (others => '0'));

    signal logref_r : std_logic_vector(15 downto 0) := (others => '0');

    signal apod_wr_r : std_logic_vector(31 downto 0) := (others => '0');
    signal apod_d_r  : std_logic_vector(15 downto 0) := (others => '0');

    signal grow_r  : std_logic_vector(9 downto 0) := (others => '0');
    signal gsel_r  : std_logic_vector(1 downto 0) := (others => '0');
    signal gdata_r : std_logic_vector(31 downto 0) := (others => '0');

    signal row_r     : std_logic_vector(9 downto 0) := (others => '0');
    signal col_r     : std_logic_vector(7 downto 0) := (others => '0');
    signal scratch_r : std_logic_vector(31 downto 0) := (others => '0');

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
    -- Write decode: one 32-bit word per register, byte strobes honoured.
    -- Event sets happen after the W1C clear so a coincident event wins.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                ctrl_r    <= (others => '0');
                gain_r    <= (others => '0');
                status_r  <= (others => '0');
                go0 <= '0'; go1 <= '0'; go2 <= '0';
                f2s0_base_r <= (others => '0');
                f2s1_base_r <= (others => '0');
                f2s2_base_r <= (others => '0');
                f2s0_b_r <= (others => '0');
                f2s1_b_r <= (others => '0');
                f2s2_b_r <= (others => '0');
                xp_r <= (others => '0');
                z_r <= (others => '0');
                pitch_r <= (others => '0');
                fnum_r <= (others => '0');
                invz_r <= (others => '0');
                tx_r <= (others => '0');
                cos_r <= (others => '0');
                sin_r <= (others => '0');
                xf <= (others => (others => '0'));
                logref_r <= (others => '0');
                apod_wr_r <= (others => '0');
                apod_d_r <= (others => '0');
                grow_r <= (others => '0');
                gsel_r <= (others => '0');
                gdata_r <= (others => '0');
                row_r <= (others => '0');
                col_r <= (others => '0');
                scratch_r <= (others => '0');
            else
                go0 <= '0';
                go1 <= '0';
                go2 <= '0';

                if we = '1' then
                    case addr_i is
                        when 16#004# =>
                            ctrl_r <= merge_strb(x"000000" & ctrl_r, wdata, strb)(7 downto 0);
                        when 16#008# =>
                            -- W1C lives entirely in byte 0; a store that does
                            -- not cover byte 0 cannot acknowledge an event.
                            if strb(0) = '1' then
                                status_r <= status_r and not wdata(5 downto 0);
                            end if;
                        when 16#00C# =>
                            gain_r <= merge_strb(x"000000" & "00" & gain_r,
                                                 wdata, strb)(5 downto 0);
                        when 16#010# =>
                            f2s0_base_r <= unsigned(merge_strb(
                                std_logic_vector(f2s0_base_r), wdata, strb));
                        when 16#014# =>
                            f2s0_b_r <= unsigned(merge_strb(
                                std_logic_vector(resize(f2s0_b_r, 32)),
                                wdata, strb)(4 downto 0));
                        when 16#018# =>
                            go0 <= wdata(0) and strb(0);
                        when 16#020# =>
                            f2s1_base_r <= unsigned(merge_strb(
                                std_logic_vector(f2s1_base_r), wdata, strb));
                        when 16#024# =>
                            f2s1_b_r <= unsigned(merge_strb(
                                std_logic_vector(resize(f2s1_b_r, 32)),
                                wdata, strb)(4 downto 0));
                        when 16#028# =>
                            go1 <= wdata(0) and strb(0);
                        when 16#030# =>
                            f2s2_base_r <= unsigned(merge_strb(
                                std_logic_vector(f2s2_base_r), wdata, strb));
                        when 16#034# =>
                            f2s2_b_r <= unsigned(merge_strb(
                                std_logic_vector(resize(f2s2_b_r, 32)),
                                wdata, strb)(4 downto 0));
                        when 16#038# =>
                            go2 <= wdata(0) and strb(0);
                        when 16#040# =>
                            xp_r <= merge_strb(std_logic_vector(resize(signed(xp_r), 32)),
                                               wdata, strb)(15 downto 0);
                        when 16#044# =>
                            z_r <= merge_strb(std_logic_vector(resize(unsigned(z_r), 32)),
                                              wdata, strb)(15 downto 0);
                        when 16#048# =>
                            pitch_r <= merge_strb(std_logic_vector(resize(signed(pitch_r), 32)),
                                                  wdata, strb)(15 downto 0);
                        when 16#04C# =>
                            fnum_r <= merge_strb(std_logic_vector(resize(unsigned(fnum_r), 32)),
                                                 wdata, strb)(13 downto 0);
                        when 16#050# =>
                            invz_r <= merge_strb(std_logic_vector(resize(unsigned(invz_r), 32)),
                                                 wdata, strb)(17 downto 0);
                        when 16#054# =>
                            tx_r <= merge_strb(std_logic_vector(resize(signed(tx_r), 32)),
                                               wdata, strb)(17 downto 0);
                        when 16#058# =>
                            cos_r <= merge_strb(std_logic_vector(resize(signed(cos_r), 32)),
                                                wdata, strb)(23 downto 0);
                        when 16#05C# =>
                            sin_r <= merge_strb(std_logic_vector(resize(signed(sin_r), 32)),
                                                wdata, strb)(23 downto 0);
                        when 16#0A0# =>
                            logref_r <= merge_strb(std_logic_vector(resize(unsigned(logref_r), 32)),
                                                   wdata, strb)(15 downto 0);
                        when 16#0A8# =>
                            apod_wr_r <= merge_strb(apod_wr_r, wdata, strb);
                        when 16#0AC# =>
                            apod_d_r <= merge_strb(std_logic_vector(resize(unsigned(apod_d_r), 32)),
                                                   wdata, strb)(15 downto 0);
                        when 16#0B0# =>
                            grow_r <= merge_strb(std_logic_vector(resize(unsigned(grow_r), 32)),
                                                 wdata, strb)(9 downto 0);
                        when 16#0B4# =>
                            gsel_r <= merge_strb(x"000000" & "000000" & gsel_r,
                                                  wdata, strb)(1 downto 0);
                        when 16#0B8# =>
                            gdata_r <= merge_strb(gdata_r, wdata, strb);
                        when 16#0C0# =>
                            row_r <= merge_strb(std_logic_vector(resize(unsigned(row_r), 32)),
                                                wdata, strb)(9 downto 0);
                        when 16#0C4# =>
                            col_r <= merge_strb(std_logic_vector(resize(unsigned(col_r), 32)),
                                                wdata, strb)(7 downto 0);
                        when 16#0CC# =>
                            scratch_r <= merge_strb(scratch_r, wdata, strb);
                        when others =>
                            if addr_i >= 16#060# and addr_i <= 16#09C# and
                               (addr_i mod 4) = 0 then
                                xf((addr_i - 16#060#)/4) <= signed(merge_strb(
                                    std_logic_vector(resize(xf((addr_i - 16#060#)/4), 32)),
                                    wdata, strb)(15 downto 0));
                            end if;
                    end case;
                end if;

                -- Sticky status. The GIC line is level-sensitive, so these bits
                -- must be cleared by the W1C write, never by an edge.
                if f2s0_done = '1' then status_r(2) <= '1'; end if;
                if f2s1_done = '1' then status_r(3) <= '1'; end if;
                if f2s2_done = '1' then status_r(4) <= '1'; end if;
                if any_err   = '1' then status_r(5) <= '1'; end if;
                if frame_done = '1' then status_r(0) <= '1'; end if;
            end if;
        end if;
    end process;

    ---------------------------------------------------------------------------
    -- Read mux (combinational: the bus slave registers the value).
    ---------------------------------------------------------------------------
    process (all)
        variable v : std_logic_vector(31 downto 0);
    begin
        v := (others => '0');
        case raddr_i is
            when 16#000# => v := C_VERSION;
            when 16#004# => v := std_logic_vector(resize(unsigned(ctrl_r), 32));
            when 16#008# => v := std_logic_vector(resize(unsigned(status_r), 32));
            when 16#00C# => v := std_logic_vector(resize(unsigned(gain_r), 32));
            when 16#010# => v := std_logic_vector(f2s0_base_r);
            when 16#014# => v := std_logic_vector(resize(f2s0_b_r, 32));
            when 16#01C# => v := std_logic_vector(resize(f2s0_count, 32));
            when 16#020# => v := std_logic_vector(f2s1_base_r);
            when 16#024# => v := std_logic_vector(resize(f2s1_b_r, 32));
            when 16#02C# => v := std_logic_vector(resize(f2s1_count, 32));
            when 16#030# => v := std_logic_vector(f2s2_base_r);
            when 16#034# => v := std_logic_vector(resize(f2s2_b_r, 32));
            when 16#03C# => v := std_logic_vector(resize(f2s2_count, 32));
            when 16#040# => v := std_logic_vector(resize(signed(xp_r), 32));
            when 16#044# => v := std_logic_vector(resize(unsigned(z_r), 32));
            when 16#048# => v := std_logic_vector(resize(signed(pitch_r), 32));
            when 16#04C# => v := std_logic_vector(resize(unsigned(fnum_r), 32));
            when 16#050# => v := std_logic_vector(resize(unsigned(invz_r), 32));
            when 16#054# => v := std_logic_vector(resize(signed(tx_r), 32));
            when 16#058# => v := std_logic_vector(resize(signed(cos_r), 32));
            when 16#05C# => v := std_logic_vector(resize(signed(sin_r), 32));
            when 16#0A0# => v := std_logic_vector(resize(unsigned(logref_r), 32));
            when 16#0A4# => v := std_logic_vector(resize(frame_peak, 32));
            when 16#0AC# => v := std_logic_vector(resize(unsigned(apod_d_r), 32));
            when 16#0B0# => v := std_logic_vector(resize(unsigned(grow_r), 32));
            when 16#0B4# => v := std_logic_vector(resize(unsigned(gsel_r), 32));
            when 16#0B8# => v := gdata_r;
            when 16#0C0# => v := std_logic_vector(resize(unsigned(row_r), 32));
            when 16#0C4# => v := std_logic_vector(resize(unsigned(col_r), 32));
            when 16#0C8# => v := std_logic_vector(resize(frame_seq, 32));
            when 16#0CC# => v := scratch_r;
            when others =>
                if raddr_i >= 16#060# and raddr_i <= 16#09C# and (raddr_i mod 4) = 0 then
                    v := std_logic_vector(resize(xf((raddr_i - 16#060#)/4), 32));
                end if;
        end case;
        rdata <= v;
    end process;

    ---------------------------------------------------------------------------
    -- Outputs
    ---------------------------------------------------------------------------
    enable     <= ctrl_r(0);
    start      <= ctrl_r(1);
    n_pw       <= unsigned('0' & ctrl_r(4 downto 3));
    gain_shift <= unsigned(gain_r(4 downto 0));
    debug_x2   <= gain_r(5);

    xp_q6     <= signed(xp_r);
    z_q6      <= unsigned(z_r);
    pitch_q6  <= signed(pitch_r);
    two_fnum  <= unsigned(fnum_r);
    inv_z     <= unsigned(invz_r);
    tx_q6     <= signed(tx_r);
    cos_q21   <= signed(cos_r);
    sin_q21   <= signed(sin_r);
    x_first   <= xf;
    log_ref   <= unsigned(logref_r);
    row_index <= unsigned(row_r);
    col_index <= unsigned(col_r);

    -- Shadow write strobes are combinational on the bus cycle. The lane and
    -- index travel in the same APOD_WR word as the trigger, so they must come
    -- from the live WDATA, not from the register written at the same edge;
    -- otherwise the LUT records the previous lane every time.
    apod_we   <= '1' when we = '1' and addr_i = 16#0A8# and
                          strb(0) = '1' and strb(1) = '1' and
                          wdata(15) = '1' else '0';
    apod_lane <= unsigned(wdata(3 downto 0)) when (we = '1' and addr_i = 16#0A8#)
                 else unsigned(apod_wr_r(3 downto 0));
    apod_addr <= unsigned(wdata(10 downto 4)) when (we = '1' and addr_i = 16#0A8#)
                 else unsigned(apod_wr_r(10 downto 4));
    apod_data <= unsigned(apod_d_r);

    geom_we   <= '1' when we = '1' and addr_i = 16#0BC# and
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

    irq0 <= status_r(0) or status_r(1);

end architecture rtl;
