-- tb_spi_master.vhd 
--
-- Self-checking testbench for spi_master.
-- All four SPI modes x frame lengths 8/16/24/32 x 4 random words.
-- Per transfer it checks: MOSI word seen by the slave, MISO word returned to
-- the master, bit count, MOSI setup timing, minimum half period, SCLK idle
-- level, and that a start request while busy is ignored.

library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;
use ieee.math_real.all;
use std.textio.all;

entity tb_spi_master is
end entity tb_spi_master;

architecture sim of tb_spi_master is

  constant C_TCLK    : time     := 10 ns;      -- 100 MHz
  constant C_CLK_DIV : positive := 50;
  constant C_THALF   : time     := C_CLK_DIV * C_TCLK;

  signal clk     : std_logic := '0';
  signal rst_n   : std_logic := '0';
  signal start   : std_logic := '0';
  signal cpol    : std_logic := '0';
  signal cpha    : std_logic := '0';
  signal nbits   : unsigned(5 downto 0) := to_unsigned(16, 6);
  signal tx_data : std_logic_vector(31 downto 0) := (others => '0');
  signal rx_data : std_logic_vector(31 downto 0);
  signal busy    : std_logic;
  signal done    : std_logic;
  signal sclk    : std_logic;
  signal mosi    : std_logic;
  signal miso    : std_logic;
  signal cs_n    : std_logic;

  signal s_sample_rising : boolean := true;
  signal s_nbits         : natural := 16;
  signal s_reply         : std_logic_vector(31 downto 0) := (others => '0');
  signal s_rx_word       : std_logic_vector(31 downto 0);
  signal s_rx_bits       : natural;
  signal s_frames        : natural;
  signal s_viol          : natural;
  signal s_min_half      : time;

  signal sim_done : boolean := false;

begin

  clk <= not clk after C_TCLK / 2 when not sim_done;

  dut : entity work.spi_master
    generic map (G_CLK_DIV => C_CLK_DIV, G_WIDTH => 32)
    port map (clk, rst_n, start, cpol, cpha, nbits, tx_data, rx_data,
              busy, done, sclk, mosi, miso, cs_n);

  slave : entity work.spi_slave_model
    generic map (G_T_SETUP => 100 ns, G_T_CO => 15 ns)
    port map (cs_n, sclk, mosi, miso, s_sample_rising, s_nbits, s_reply,
              s_rx_word, s_rx_bits, s_frames, s_viol, s_min_half);

  p_stim : process
    variable l        : line;
    variable seed1    : positive := 17;
    variable seed2    : positive := 4242;
    variable r        : real;
    variable fails    : natural := 0;
    variable checks   : natural := 0;
    variable v_tx     : std_logic_vector(31 downto 0);
    variable v_rep    : std_logic_vector(31 downto 0);
    variable v_mask   : std_logic_vector(31 downto 0);
    variable v_frames : natural;
    type t_len_arr is array (natural range <>) of natural;
    constant C_LENS   : t_len_arr := (8, 16, 24, 32);

    procedure log(msg : string) is
    begin
      write(l, msg);
      writeline(output, l);
    end procedure;

    procedure check(cond : boolean; msg : string) is
    begin
      checks := checks + 1;
      if not cond then
        fails := fails + 1;
        log("FAIL: " & msg);
      end if;
    end procedure;

    impure function rand32 return std_logic_vector is
      variable v : std_logic_vector(31 downto 0);
    begin
      for i in 0 to 3 loop
        uniform(seed1, seed2, r);
        v(8*i+7 downto 8*i) := std_logic_vector(to_unsigned(integer(trunc(r * 256.0)) mod 256, 8));
      end loop;
      return v;
    end function;

  begin
    wait for 5 * C_TCLK;
    rst_n <= '1';
    wait until rising_edge(clk);

    for mode in 0 to 3 loop
      for li in C_LENS'range loop
        for rep in 1 to 4 loop
          cpol            <= '1' when (mode / 2) = 1 else '0';
          cpha            <= '1' when (mode mod 2) = 1 else '0';
          -- leading edge samples when CPHA = 0; leading edge is rising when CPOL = 0
          s_sample_rising <= ((mode / 2) = 1) = ((mode mod 2) = 1);
          nbits           <= to_unsigned(C_LENS(li), 6);
          s_nbits         <= C_LENS(li);
          v_mask          := (others => '0');
          v_mask(C_LENS(li) - 1 downto 0) := (others => '1');
          v_tx            := rand32 and v_mask;
          v_rep           := rand32 and v_mask;
          tx_data         <= v_tx;
          s_reply         <= v_rep;
          wait until rising_edge(clk);
          wait until rising_edge(clk);
          v_frames := s_frames;

          start <= '1';
          wait until rising_edge(clk);
          start <= '0';
          -- second request while busy: must be ignored
          wait for 3 * C_THALF;
          start <= '1';
          wait until rising_edge(clk);
          start <= '0';

          wait until rising_edge(clk) and done = '1';
          wait for 2 * C_THALF;   -- longer than any second frame would need to begin

          check(s_frames = v_frames + 1,
                "mode " & integer'image(mode) & " len " & integer'image(C_LENS(li)) &
                ": expected exactly one frame");
          check(s_rx_bits = C_LENS(li), "bit count");
          check(s_rx_word = v_tx, "MOSI word mode " & integer'image(mode) &
                " len " & integer'image(C_LENS(li)) &
                " sent " & to_hstring(v_tx) & " got " & to_hstring(s_rx_word));
          check(rx_data = v_rep, "MISO word mode " & integer'image(mode) &
                " expected " & to_hstring(v_rep) & " got " & to_hstring(rx_data));
          check(s_viol = 0, "MOSI setup violation in mode " & integer'image(mode));
          check(s_min_half >= C_THALF, "half period shorter than " & time'image(C_THALF));
          check(sclk = cpol, "SCLK idle level");
          check(cs_n = '1' and busy = '0', "idle after transfer");
        end loop;
      end loop;
    end loop;

    if fails = 0 then
      log("PASS TB-SPI [SWR-04]: 4 modes x 4 lengths x 4 words, setup timing and busy handling");
    else
      log("FAIL TB-SPI [SWR-04]: see failures above");
    end if;
    log("tb_spi_master: " & integer'image(checks) & " checks, " &
        integer'image(fails) & " failures, min half period " & to_string(s_min_half, ns));
    if fails /= 0 then
      report "tb_spi_master FAILED" severity failure;
    end if;
    sim_done <= true;
    wait;
  end process p_stim;

end architecture sim;
