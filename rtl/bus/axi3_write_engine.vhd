-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- axi3_write_engine - F2S_2 style AXI3 write master stub with the BVALID barrier.
--
-- Issues one INCR burst of `beats` (1..16) 64-bit writes from a stream and
-- reports completion on the *write response*, not on WLAST (AGENTS.md
-- invariant 3, ADR-0003 section 5). The stream is not accepted again until the
-- final BRESP arrives, which is the drained boundary the accumulator/pixel
-- stream switch needs.
--
-- The write engine never starts a burst while one is outstanding, so an ACC
-- burst and a pixel burst cannot be interleaved, split or coalesced.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity axi3_write_engine is
    port (
        clk       : in  std_logic;
        rst_n     : in  std_logic;

        start     : in  std_logic;
        base_addr : in  unsigned(31 downto 0);
        beats     : in  unsigned(4 downto 0);    -- 1..16

        -- AW channel
        m_awaddr  : out std_logic_vector(31 downto 0);
        m_awlen   : out std_logic_vector(3 downto 0);
        m_awid    : out std_logic_vector(C_AXI_ID_BITS-1 downto 0);
        m_awsize  : out std_logic_vector(2 downto 0);
        m_awburst : out std_logic_vector(1 downto 0);
        m_awlock  : out std_logic_vector(1 downto 0);
        m_awcache : out std_logic_vector(3 downto 0);
        m_awprot  : out std_logic_vector(2 downto 0);
        m_awvalid : out std_logic;
        m_awready : in  std_logic;

        -- W channel
        m_wdata   : out std_logic_vector(63 downto 0);
        m_wstrb   : out std_logic_vector(7 downto 0);
        m_wlast   : out std_logic;
        m_wvalid  : out std_logic;
        m_wready  : in  std_logic;
        m_wid     : out std_logic_vector(C_AXI_ID_BITS-1 downto 0);

        -- B channel
        m_bresp   : in  std_logic_vector(1 downto 0);
        m_bvalid  : in  std_logic;
        m_bready  : out std_logic;

        -- Data in
        din       : in  std_logic_vector(63 downto 0);
        din_valid : in  std_logic;
        din_ready : out std_logic;

        busy      : out std_logic;
        done      : out std_logic;
        err       : out std_logic
    );
end entity axi3_write_engine;

architecture rtl of axi3_write_engine is

    type t_state is (IDLE, AW, WDATA, WAIT_B);
    signal state : t_state := IDLE;

    signal addr_r : unsigned(31 downto 0) := (others => '0');
    signal len_r  : unsigned(3 downto 0) := (others => '0');
    signal cnt    : unsigned(4 downto 0) := (others => '0');
    signal awv    : std_logic := '0';
    signal wv     : std_logic := '0';
    signal brdy   : std_logic := '0';
    signal done_r : std_logic := '0';
    signal err_r  : std_logic := '0';

    signal wdata_r : std_logic_vector(63 downto 0) := (others => '0');
    signal wlast_r : std_logic := '0';
    signal wid_r   : std_logic_vector(C_AXI_ID_BITS-1 downto 0) := (others => '0');

    attribute preserve : boolean;
    attribute preserve of wdata_r, wlast_r : signal is true;

begin

    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                state  <= IDLE;
                awv    <= '0';
                wv     <= '0';
                brdy   <= '0';
                done_r <= '0';
                err_r  <= '0';
                cnt    <= (others => '0');
            else
                done_r <= '0';

                case state is
                    when IDLE =>
                        if start = '1' then
                            addr_r <= base_addr;
                            len_r  <= resize(beats - 1, 4);
                            cnt    <= (others => '0');
                            awv    <= '1';
                            state  <= AW;
                        end if;

                    when AW =>
                        if awv = '1' and m_awready = '1' then
                            awv   <= '0';
                            state <= WDATA;
                        end if;

                    when WDATA =>
                        if wv = '0' and din_valid = '1' then
                            wdata_r <= din;
                            if cnt = len_r then
                                wlast_r <= '1';
                            else
                                wlast_r <= '0';
                            end if;
                            wid_r   <= (others => '0');
                            wv      <= '1';
                        elsif wv = '1' and m_wready = '1' then
                            wv <= '0';
                            if cnt = len_r then
                                brdy  <= '1';
                                state <= WAIT_B;
                            else
                                cnt <= cnt + 1;
                            end if;
                        end if;

                    when WAIT_B =>
                        -- The barrier: completion is the write response.
                        if m_bvalid = '1' then
                            brdy <= '0';
                            if m_bresp /= "00" then
                                err_r <= '1';
                            end if;
                            done_r <= '1';
                            state  <= IDLE;
                        end if;

                    when others =>
                        state <= IDLE;
                end case;
            end if;
        end if;
    end process;

    m_awaddr  <= std_logic_vector(addr_r);
    m_awlen   <= std_logic_vector(len_r);
    m_awid    <= (others => '0');
    m_awsize  <= "011";        -- 8 bytes
    m_awburst <= "01";         -- INCR
    m_awlock  <= "00";
    m_awcache <= "1111";
    m_awprot  <= "000";
    m_awvalid <= awv;

    m_wdata   <= wdata_r;
    m_wstrb   <= (others => '1');
    m_wlast   <= wlast_r;
    m_wvalid  <= wv;
    m_wid     <= wid_r;

    m_bready  <= brdy;

    din_ready <= '1' when state = WDATA and wv = '0' else '0';
    busy      <= '0' when state = IDLE else '1';
    done      <= done_r;
    err       <= err_r;

end architecture rtl;
