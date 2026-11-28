-- spi_slave_model.vhd  (simulation only) 
--
-- Behavioural SPI slave used by the testbenches. It is described by the
-- datasheet edge behaviour of the device rather than by CPOL/CPHA:
--   sample_rising = true  -> MOSI is latched on rising SCLK edges and MISO
--                            changes on falling edges (AD7887, MCP6S2x)
--   sample_rising = false -> MOSI is latched on falling edges (AD5624R)
--
-- Checks per frame:
--   * MOSI must have been stable for G_T_SETUP before every sampling edge
--     (counted in 'violations', so a testbench can also prove that a wrong
--     mode IS detected)
--   * shortest interval between CS fall, SCLK edges and CS rise ('min_half')

library ieee;
use ieee.std_logic_1164.all;

entity spi_slave_model is
  generic (
    G_T_SETUP : time := 100 ns;
    G_T_CO    : time := 15 ns
  );
  port (
    cs_n          : in  std_logic;
    sclk          : in  std_logic;
    mosi          : in  std_logic;
    miso          : out std_logic;
    sample_rising : in  boolean;
    nbits         : in  natural;
    reply         : in  std_logic_vector(31 downto 0);
    rx_word       : out std_logic_vector(31 downto 0);
    rx_bits       : out natural;
    frames        : out natural;
    violations    : out natural;
    min_half      : out time
  );
end entity spi_slave_model;

architecture sim of spi_slave_model is
begin

  p_slave : process
    variable v_rx      : std_logic_vector(31 downto 0);
    variable v_n       : natural;
    variable v_idx     : integer;
    variable v_sampled : boolean;
    variable v_last    : time;
    variable v_min     : time := 1 sec;
    variable v_frames  : natural := 0;
    variable v_viol    : natural := 0;
    variable v_rise    : boolean;
  begin
    miso       <= '0';
    frames     <= 0;
    violations <= 0;
    min_half   <= 1 sec;
    rx_bits    <= 0;
    rx_word    <= (others => '0');

    loop
      wait until cs_n = '0';
      v_rx      := (others => '0');
      v_n       := 0;
      v_idx     := nbits - 1;
      v_sampled := false;
      v_last    := now;
      if v_idx >= 0 then
        miso <= reply(v_idx) after G_T_CO;
      end if;

      loop
        wait on sclk, cs_n;
        exit when cs_n = '1';
        if sclk'event then
          if now - v_last < v_min then
            v_min := now - v_last;
          end if;
          v_last := now;
          v_rise := (sclk = '1');

          if v_rise = sample_rising then
            if not mosi'stable(G_T_SETUP) then
              v_viol := v_viol + 1;
            end if;
            v_rx      := v_rx(30 downto 0) & mosi;
            v_n       := v_n + 1;
            v_sampled := true;
          elsif v_sampled then
            v_idx := v_idx - 1;
            if v_idx >= 0 then
              miso <= reply(v_idx) after G_T_CO;
            end if;
          end if;
        end if;
      end loop;

      if now - v_last < v_min then
        v_min := now - v_last;
      end if;
      v_frames   := v_frames + 1;
      rx_word    <= v_rx;
      rx_bits    <= v_n;
      frames     <= v_frames;
      violations <= v_viol;
      min_half   <= v_min;
      miso       <= '0';
    end loop;
  end process p_slave;

end architecture sim;
