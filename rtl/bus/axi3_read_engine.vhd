-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- axi3_read_engine - F2S_0 style AXI3 read master stub.
--
-- Issues one INCR burst of `beats` (1..16) 64-bit reads from a CSR-programmed
-- address and streams the beats out as (data, valid). AXI3 caps a burst at 16
-- beats (AGENTS.md invariant 7); the caller issues two bursts for a 256-byte
-- depth row, which also keeps every burst inside one 4 KB page.
--
-- The registered address/valid paths are what the fit gate is buying: they are
-- the F2S_0 timing domain, and Quartus must place them at 100 MHz.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity axi3_read_engine is
    port (
        clk       : in  std_logic;
        rst_n     : in  std_logic;

        start     : in  std_logic;
        base_addr : in  unsigned(31 downto 0);   -- byte address, 8-byte aligned
        beats     : in  unsigned(4 downto 0);    -- 1..16

        -- AR channel
        m_araddr  : out std_logic_vector(31 downto 0);
        m_arlen   : out std_logic_vector(3 downto 0);
        m_arid    : out std_logic_vector(C_AXI_ID_BITS-1 downto 0);
        m_arsize  : out std_logic_vector(2 downto 0);
        m_arburst : out std_logic_vector(1 downto 0);
        m_arlock  : out std_logic_vector(1 downto 0);
        m_arcache : out std_logic_vector(3 downto 0);
        m_arprot  : out std_logic_vector(2 downto 0);
        m_arvalid : out std_logic;
        m_arready : in  std_logic;

        -- R channel
        m_rdata   : in  std_logic_vector(63 downto 0);
        m_rresp   : in  std_logic_vector(1 downto 0);
        m_rlast   : in  std_logic;
        m_rid     : in  std_logic_vector(C_AXI_ID_BITS-1 downto 0);
        m_rvalid  : in  std_logic;
        m_rready  : out std_logic;

        -- Data out
        dout      : out std_logic_vector(63 downto 0);
        dout_valid: out std_logic;
        busy      : out std_logic;
        done      : out std_logic;
        err       : out std_logic
    );
end entity axi3_read_engine;

architecture rtl of axi3_read_engine is

    type t_state is (IDLE, ADDR, DATA, FINISH);
    signal state : t_state := IDLE;

    signal addr_r : unsigned(31 downto 0) := (others => '0');
    signal len_r  : unsigned(3 downto 0) := (others => '0');
    signal arv    : std_logic := '0';
    signal rrdy   : std_logic := '0';
    signal dout_r : std_logic_vector(63 downto 0) := (others => '0');
    signal dv     : std_logic := '0';
    signal done_r : std_logic := '0';
    signal err_r  : std_logic := '0';

    attribute preserve : boolean;
    attribute preserve of dout_r, dv : signal is true;

begin

    process (clk)
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                state  <= IDLE;
                arv    <= '0';
                rrdy   <= '0';
                dv     <= '0';
                done_r <= '0';
                err_r  <= '0';
                addr_r <= (others => '0');
                len_r  <= (others => '0');
            else
                dv     <= '0';
                done_r <= '0';

                case state is
                    when IDLE =>
                        if start = '1' then
                            addr_r <= base_addr;
                            len_r  <= resize(beats - 1, 4);
                            arv    <= '1';
                            state  <= ADDR;
                        end if;

                    when ADDR =>
                        if arv = '1' and m_arready = '1' then
                            arv   <= '0';
                            rrdy  <= '1';
                            state <= DATA;
                        end if;

                    when DATA =>
                        if m_rvalid = '1' and rrdy = '1' then
                            dout_r <= m_rdata;
                            dv     <= '1';
                            if m_rresp /= "00" then
                                err_r <= '1';
                            end if;
                            if m_rlast = '1' then
                                rrdy   <= '0';
                                state  <= FINISH;
                            end if;
                        end if;

                    when FINISH =>
                        done_r <= '1';
                        state  <= IDLE;

                    when others =>
                        state <= IDLE;
                end case;
            end if;
        end if;
    end process;

    m_araddr  <= std_logic_vector(addr_r);
    m_arlen   <= std_logic_vector(len_r);
    m_arid    <= (others => '0');
    m_arsize  <= "011";        -- 2^3 = 8 bytes
    m_arburst <= "01";         -- INCR
    m_arlock  <= "00";
    m_arcache <= "1111";       -- modifiable, bufferable
    m_arprot  <= "000";
    m_arvalid <= arv;
    m_rready  <= rrdy;

    dout       <= dout_r;
    dout_valid <= dv;
    busy       <= '0' when state = IDLE else '1';
    done       <= done_r;
    err        <= err_r;

end architecture rtl;
