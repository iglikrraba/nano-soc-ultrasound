-- SPDX-License-Identifier: CERN-OHL-S-2.0
--
-- rf_ring - the 128-M10K RF ring, 16 lanes x (4 Even + 4 Odd) blocks.
--
--   per lane : 512 samples x 8 channels x int16 = 65,536 bit
--   total    : 1,048,576 bit = 128 KiB of RF, 128 M10K of 270
--
-- Each lane owns eight channels (lane = channel/8), so the fill port is
-- distributed by channel and the delay port is per lane. The interpolator pair
-- (n, n+1) is formed by reading the two parity arrays at the two addresses
-- described in rf_lane_bank; `a` is the tap n sample and `b` the tap n+1
-- sample, which is what the lane's 2-tap interpolation expects.
--
-- Fill and delay read are separate ports on every M10K, so a write never
-- stalls a delay read (AGENTS.md invariant 5).
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library work;
use work.cpcw_pkg.all;

entity rf_ring is
    port (
        clk      : in  std_logic;

        -- Fill port: one int16 sample per clock, channel-major across 128
        -- channels, sample index `wr_k` 0..511.
        wr_en    : in  std_logic;
        wr_k     : in  unsigned(8 downto 0);            -- sample index
        wr_ch    : in  unsigned(C_CHANNELS_AW-1 downto 0);
        wr_data  : in  t_rf;

        -- Delay port.
        rd_tap   : in  t_tap_arr;                       -- 9-bit, UQ12.6
        rd_ch    : in  t_charr;
        rd_a     : out t_rf_arr;                        -- tap n
        rd_b     : out t_rf_arr                          -- tap n+1
    );
end entity rf_ring;

architecture rtl of rf_ring is

    constant C_LANE_AW : natural := C_CHANNELS_AW - C_CH_AW;   -- 4

    signal lane_sel : unsigned(C_LANE_AW-1 downto 0) := (others => '0');
    signal ch_sel   : unsigned(C_CH_AW-1 downto 0) := (others => '0');

    signal ev : t_rf_arr;
    signal od : t_rf_arr;

begin

    ---------------------------------------------------------------------------
    -- Fill decode: lane = channel/8, channel-in-lane = channel mod 8.
    ---------------------------------------------------------------------------
    lane_sel <= resize(wr_ch(C_CHANNELS_AW-1 downto C_CH_AW), C_LANE_AW);
    ch_sel   <= resize(wr_ch, C_CH_AW);

    gen_banks : for l in 0 to C_LANES-1 generate
        signal wr_hit : std_logic;
        signal ev_row : unsigned(C_ROW_AW-1 downto 0);
        signal od_row : unsigned(C_ROW_AW-1 downto 0);
        signal n_row  : unsigned(C_ROW_AW-1 downto 0);
        -- The bank output is registered, so the mux select must be registered
        -- with it. Selecting with the *current* rd_tap picks the parity of the
        -- next contribution and swaps a and b whenever the tap parity
        -- alternates, which it does on almost every channel change.
        signal par_q  : std_logic := '0';
    begin
        wr_hit <= wr_en when lane_sel = to_unsigned(l, C_LANE_AW) else '0';

        process (clk)
        begin
            if rising_edge(clk) then
                par_q <= rd_tap(l)(0);
            end if;
        end process;

        -- Delay read addresses. Even array: (n+1)>>1, odd array: n>>1, so an
        -- odd tap pair (n, n+1) is still one sample per parity array. The
        -- +1 wraps mod 256 by truncation, which is the circular ring.
        n_row  <= rd_tap(l)(C_ROW_AW downto 1);
        od_row <= n_row;
        ev_row <= n_row + 1 when rd_tap(l)(0) = '1' else n_row;

        u_bank : entity work.rf_lane_bank
            port map (
                clk         => clk,
                wr_en       => wr_hit,
                wr_row      => wr_k(8 downto 1),
                wr_par      => wr_k(0),
                wr_ch       => ch_sel,
                wr_data     => wr_data,
                rd_even_row => ev_row,
                rd_odd_row  => od_row,
                rd_ch       => rd_ch(l),
                rd_even     => ev(l),
                rd_odd      => od(l)
            );

        -- Parity select: tap n even -> (even, odd); tap n odd -> (odd, even).
        -- par_q is the parity of the address that produced ev/od this cycle.
        rd_a(l) <= od(l) when par_q = '1' else ev(l);
        rd_b(l) <= ev(l) when par_q = '1' else od(l);
    end generate gen_banks;

end architecture rtl;
