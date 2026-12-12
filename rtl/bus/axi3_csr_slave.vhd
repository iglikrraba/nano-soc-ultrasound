-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- axi3_csr_slave - single-beat AXI3 slave for the LWH2F CSR window.
--
-- The HPS lightweight bridge is AXI3 with an 11-bit ID, a 20-bit address and
-- 32-bit data (hps_subsys.vhd). CSR traffic is one word per access, so this
-- slave accepts AWLEN=ARLEN=0 only. A burst request is answered with SLVERR
-- (ADR-0003 amendment 2026-12-12, A5) instead of being silently served as its
-- first beat: a burst read returns one beat with RRESP=SLVERR and RLAST=1, a
-- burst write drains every W beat, commits nothing, and returns BRESP=SLVERR.
-- The drain matters — a slave that stopped accepting W beats would hang the
-- bridge, and one that committed beat 0 would corrupt a register quietly.
--
-- The register side is deliberately dumb: one-cycle write strobe with byte
-- enables, a separate read address, and a combinational read. The write and
-- read addresses are distinct signals because AW and AR are captured
-- independently; sharing one register address made a read return whatever
-- offset was written last. That keeps the register file free of bus protocol
-- and the bus free of register semantics.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity axi3_csr_slave is
    generic (
        c_addr_bits : natural := 20;
        c_id_bits   : natural := 12
    );
    port (
        clk       : in  std_logic;
        rst_n     : in  std_logic;

        -- AXI3 slave, write address channel
        s_awid    : in  std_logic_vector(c_id_bits-1 downto 0);
        s_awaddr  : in  std_logic_vector(c_addr_bits-1 downto 0);
        s_awlen   : in  std_logic_vector(3 downto 0);
        s_awsize  : in  std_logic_vector(2 downto 0);
        s_awburst : in  std_logic_vector(1 downto 0);
        s_awlock  : in  std_logic_vector(1 downto 0);
        s_awcache : in  std_logic_vector(3 downto 0);
        s_awprot  : in  std_logic_vector(2 downto 0);
        s_awvalid : in  std_logic;
        s_awready : out std_logic;

        -- write data channel
        s_wid     : in  std_logic_vector(c_id_bits-1 downto 0);
        s_wdata   : in  std_logic_vector(31 downto 0);
        s_wstrb   : in  std_logic_vector(3 downto 0);
        s_wlast   : in  std_logic;
        s_wvalid  : in  std_logic;
        s_wready  : out std_logic;

        -- write response channel
        s_bid     : out std_logic_vector(c_id_bits-1 downto 0);
        s_bresp   : out std_logic_vector(1 downto 0);
        s_bvalid  : out std_logic;
        s_bready  : in  std_logic;

        -- read address channel
        s_arid    : in  std_logic_vector(c_id_bits-1 downto 0);
        s_araddr  : in  std_logic_vector(c_addr_bits-1 downto 0);
        s_arlen   : in  std_logic_vector(3 downto 0);
        s_arsize  : in  std_logic_vector(2 downto 0);
        s_arburst : in  std_logic_vector(1 downto 0);
        s_arlock  : in  std_logic_vector(1 downto 0);
        s_arcache : in  std_logic_vector(3 downto 0);
        s_arprot  : in  std_logic_vector(2 downto 0);
        s_arvalid : in  std_logic;
        s_arready : out std_logic;

        -- read data channel
        s_rid     : out std_logic_vector(c_id_bits-1 downto 0);
        s_rdata   : out std_logic_vector(31 downto 0);
        s_rresp   : out std_logic_vector(1 downto 0);
        s_rlast   : out std_logic;
        s_rvalid  : out std_logic;
        s_rready  : in  std_logic;

        -- register side
        reg_we    : out std_logic;
        reg_addr  : out unsigned(11 downto 0);
        reg_raddr : out unsigned(11 downto 0);
        reg_wdata : out std_logic_vector(31 downto 0);
        reg_strb  : out std_logic_vector(3 downto 0);
        reg_rdata : in  std_logic_vector(31 downto 0)
    );
end entity axi3_csr_slave;

architecture rtl of axi3_csr_slave is

    -- Write state
    signal aw_hit  : std_logic := '0';
    signal aw_addr : std_logic_vector(c_addr_bits-1 downto 0) := (others => '0');
    signal aw_id   : std_logic_vector(c_id_bits-1 downto 0) := (others => '0');
    signal aw_bad  : std_logic := '0';   -- AWLEN /= 0: illegal burst, answer SLVERR
    signal w_hit   : std_logic := '0';
    signal w_drain : std_logic := '0';   -- swallowing the tail of a multi-beat W
    signal w_data  : std_logic_vector(31 downto 0) := (others => '0');
    signal w_strb  : std_logic_vector(3 downto 0) := (others => '0');
    signal bvalid  : std_logic := '0';
    signal bresp_r : std_logic_vector(1 downto 0) := (others => '0');
    signal bid     : std_logic_vector(c_id_bits-1 downto 0) := (others => '0');

    -- Read state
    signal ar_hit  : std_logic := '0';
    signal ar_addr : std_logic_vector(c_addr_bits-1 downto 0) := (others => '0');
    signal ar_id   : std_logic_vector(c_id_bits-1 downto 0) := (others => '0');
    signal ar_bad  : std_logic := '0';
    signal rvalid  : std_logic := '0';
    signal rdata   : std_logic_vector(31 downto 0) := (others => '0');
    signal rid     : std_logic_vector(c_id_bits-1 downto 0) := (others => '0');

    signal we_r    : std_logic := '0';

begin

    ---------------------------------------------------------------------------
    -- Write channel: capture address and data independently (the bridge may
    -- present W before AW), drain all W beats, commit once both are present,
    -- then respond. A burst's W tail is swallowed so the bridge never stalls.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                aw_hit  <= '0';
                aw_bad  <= '0';
                w_hit   <= '0';
                w_drain <= '0';
                bvalid  <= '0';
                bresp_r <= "00";
                we_r    <= '0';
            else
                we_r <= '0';

                if s_awvalid = '1' and s_awready = '1' and aw_hit = '0' then
                    aw_addr <= s_awaddr;
                    aw_id   <= s_awid;
                    if unsigned(s_awlen) /= 0 then
                        aw_bad <= '1';
                    else
                        aw_bad <= '0';
                    end if;
                    aw_hit  <= '1';
                end if;

                if s_wvalid = '1' and s_wready = '1' then
                    if w_drain = '1' then
                        -- Discard the rest of an illegal burst; the final beat
                        -- marks the W side complete.
                        if s_wlast = '1' then
                            w_drain <= '0';
                            w_hit   <= '1';
                        end if;
                    else
                        w_data <= s_wdata;
                        w_strb <= s_wstrb;
                        if s_wlast = '1' then
                            w_hit <= '1';
                        else
                            w_drain <= '1';
                        end if;
                    end if;
                end if;

                if aw_hit = '1' and w_hit = '1' and bvalid = '0' then
                    if aw_bad = '0' then
                        we_r <= '1';
                    end if;
                    if aw_bad = '1' then
                        bresp_r <= "10";
                    else
                        bresp_r <= "00";
                    end if;
                    bid     <= aw_id;
                    bvalid  <= '1';
                    aw_hit  <= '0';
                    w_hit   <= '0';
                elsif bvalid = '1' and s_bready = '1' then
                    bvalid <= '0';
                end if;
            end if;
        end if;
    end process;

    s_awready <= '1' when aw_hit = '0' else '0';
    s_wready  <= '1' when w_hit = '0' or w_drain = '1' else '0';
    s_bvalid  <= bvalid;
    s_bid     <= bid;
    s_bresp   <= bresp_r;

    reg_we    <= we_r;
    reg_addr  <= unsigned(aw_addr(11 downto 0));
    reg_raddr <= unsigned(ar_addr(11 downto 0));
    reg_wdata <= w_data;
    reg_strb  <= w_strb;

    ---------------------------------------------------------------------------
    -- Read channel: one address, one data beat. A burst AR is answered with
    -- one beat carrying RRESP=SLVERR and RLAST=1, which is the AXI error
    -- termination for a transfer the slave will not serve.
    ---------------------------------------------------------------------------
    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                ar_hit <= '0';
                ar_bad <= '0';
                rvalid <= '0';
            else
                if s_arvalid = '1' and s_arready = '1' and ar_hit = '0' and rvalid = '0' then
                    ar_addr <= s_araddr;
                    ar_id   <= s_arid;
                    if unsigned(s_arlen) /= 0 then
                        ar_bad <= '1';
                    else
                        ar_bad <= '0';
                    end if;
                    ar_hit  <= '1';
                end if;

                if ar_hit = '1' and rvalid = '0' then
                    rdata  <= reg_rdata;
                    rid    <= ar_id;
                    rvalid <= '1';
                    ar_hit <= '0';
                elsif rvalid = '1' and s_rready = '1' then
                    rvalid <= '0';
                end if;
            end if;
        end if;
    end process;

    s_arready <= not ar_hit and not rvalid;
    s_rvalid  <= rvalid;
    s_rdata   <= rdata;
    s_rid     <= rid;
    s_rresp   <= "10" when ar_bad = '1' else "00";
    s_rlast   <= '1';

end architecture rtl;
