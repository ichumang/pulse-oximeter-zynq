-- spi_master.vhd
--
-- Single-slave SPI master, configurable per transfer.
--   * frame length 1..G_WIDTH bits, MSB first
--   * CPOL / CPHA selectable per transfer (latched at start)
--   * SCLK half period = G_CLK_DIV system clock cycles
--   * one setup half period between CS assertion and the first SCLK edge,
--     one hold half period after the last edge and one CS-high gap before
--     the next transfer can start
--
-- tx_data and rx_data are LSB-aligned: for a 16-bit frame, tx_data(15) is the
-- first bit on MOSI and the last bit sampled from MISO ends up in rx_data(0).
--
-- A start request while busy = '1' is ignored here. The register block
-- reports it to software as an overrun. 

library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity spi_master is
  generic (
    G_CLK_DIV : positive := 50;   -- 100 MHz / (2 * 50) = 1 MHz SCLK
    G_WIDTH   : positive := 32
  );
  port (
    clk     : in  std_logic;
    rst_n   : in  std_logic;
    start   : in  std_logic;
    cpol    : in  std_logic;
    cpha    : in  std_logic;
    nbits   : in  unsigned(5 downto 0);
    tx_data : in  std_logic_vector(G_WIDTH-1 downto 0);
    rx_data : out std_logic_vector(G_WIDTH-1 downto 0);
    busy    : out std_logic;
    done    : out std_logic;
    sclk    : out std_logic;
    mosi    : out std_logic;
    miso    : in  std_logic;
    cs_n    : out std_logic
  );
end entity spi_master;

architecture rtl of spi_master is

  type t_state is (S_IDLE, S_SHIFT, S_HOLD, S_GAP);

  signal state    : t_state := S_IDLE;
  signal div_cnt  : natural range 0 to G_CLK_DIV-1 := 0;
  signal edges    : natural range 0 to 2*G_WIDTH := 0;
  signal bit_idx  : natural range 0 to G_WIDTH-1 := 0;
  signal tx_l     : std_logic_vector(G_WIDTH-1 downto 0) := (others => '0');
  signal rx_sh    : std_logic_vector(G_WIDTH-1 downto 0) := (others => '0');
  signal cpol_l   : std_logic := '0';
  signal cpha_l   : std_logic := '0';
  signal sclk_r   : std_logic := '0';
  signal mosi_r   : std_logic := '0';
  signal cs_r     : std_logic := '1';
  signal busy_r   : std_logic := '0';
  signal done_r   : std_logic := '0';
  signal rx_r     : std_logic_vector(G_WIDTH-1 downto 0) := (others => '0');

begin

  sclk    <= sclk_r;
  mosi    <= mosi_r;
  cs_n    <= cs_r;
  busy    <= busy_r;
  done    <= done_r;
  rx_data <= rx_r;

  p_main : process (clk)
    variable v_tick    : boolean;
    variable v_len     : natural range 0 to 63;
    variable v_leading : boolean;
  begin
    if rising_edge(clk) then
      done_r <= '0';

      if rst_n = '0' then
        state   <= S_IDLE;
        div_cnt <= 0;
        edges   <= 0;
        bit_idx <= 0;
        sclk_r  <= '0';
        mosi_r  <= '0';
        cs_r    <= '1';
        busy_r  <= '0';
        rx_sh   <= (others => '0');
        rx_r    <= (others => '0');
      else
        -- half-period tick, only counted while a transfer is active
        v_tick := false;
        if state = S_IDLE then
          div_cnt <= 0;
        elsif div_cnt = G_CLK_DIV-1 then
          div_cnt <= 0;
          v_tick  := true;
        else
          div_cnt <= div_cnt + 1;
        end if;

        case state is

          when S_IDLE =>
            sclk_r <= cpol;
            v_len  := to_integer(nbits);
            if start = '1' and v_len >= 1 and v_len <= G_WIDTH then
              tx_l    <= tx_data;
              cpol_l  <= cpol;
              cpha_l  <= cpha;
              bit_idx <= v_len - 1;
              edges   <= 2 * v_len;
              rx_sh   <= (others => '0');
              cs_r    <= '0';
              busy_r  <= '1';
              if cpha = '0' then
                mosi_r <= tx_data(v_len - 1);   -- first bit valid before edge 1
              else
                mosi_r <= '0';
              end if;
              state <= S_SHIFT;
            end if;

          when S_SHIFT =>
            if v_tick then
              sclk_r    <= not sclk_r;
              v_leading := (sclk_r = cpol_l);   -- leaving the idle level

              if cpha_l = '0' then
                if v_leading then
                  rx_sh <= rx_sh(G_WIDTH-2 downto 0) & miso;
                elsif bit_idx /= 0 then
                  bit_idx <= bit_idx - 1;
                  mosi_r  <= tx_l(bit_idx - 1);
                end if;
              else
                if v_leading then
                  mosi_r <= tx_l(bit_idx);
                else
                  rx_sh <= rx_sh(G_WIDTH-2 downto 0) & miso;
                  if bit_idx /= 0 then
                    bit_idx <= bit_idx - 1;
                  end if;
                end if;
              end if;

              if edges = 1 then
                state <= S_HOLD;
              end if;
              edges <= edges - 1;
            end if;

          when S_HOLD =>
            if v_tick then
              cs_r  <= '1';
              rx_r  <= rx_sh;
              state <= S_GAP;
            end if;

          when S_GAP =>
            if v_tick then
              busy_r <= '0';
              done_r <= '1';
              state  <= S_IDLE;
            end if;

        end case;
      end if;
    end if;
  end process p_main;

end architecture rtl;
