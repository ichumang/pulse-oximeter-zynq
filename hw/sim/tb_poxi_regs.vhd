-- tb_poxi_regs.vhd 
--
-- Self-checking testbench for the AXI4-Lite peripheral with three device
-- models on the shared SPI bus:
--   DAC  AD5624R  24 bit, latches DIN on falling SCLK edges, no readback
--   PGA  MCP6S2x  16 bit, latches SI on rising edges
--   ADC  AD7887   16 bit, latches DIN on rising edges, DOUT on falling edges
--
-- Test IDs (referenced in docs/traceability):
--   HW-01 ID register
--   HW-02 DAC init words arrive unchanged, only DAC chip select toggles
--   HW-03 PGA gain word in SPI mode (1,1)
--   HW-04 ADC conversion read back through RXDATA in SPI mode (1,1)
--   HW-05 START while busy sets OVERRUN and is not transmitted
--   HW-06 LED interlock: both requested -> both off + LED_CONFLICT
--   HW-07 START with DEV = 00 sets CFG_ERR, no bus activity
--   HW-08 prototype ADC mode (1,0) is detected as a MOSI setup violation

library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;
use std.textio.all;

entity tb_poxi_regs is
end entity tb_poxi_regs;

architecture sim of tb_poxi_regs is

  constant C_TCLK : time := 10 ns;

  constant A_CTRL   : std_logic_vector(5 downto 0) := "000000";
  constant A_STATUS : std_logic_vector(5 downto 0) := "000100";
  constant A_TXDATA : std_logic_vector(5 downto 0) := "001000";
  constant A_RXDATA : std_logic_vector(5 downto 0) := "001100";
  constant A_LED    : std_logic_vector(5 downto 0) := "010000";
  constant A_ID     : std_logic_vector(5 downto 0) := "010100";

  -- CTRL words: DEV in [2:1], CPOL [3], CPHA [4], LEN24 [5], START [0]
  constant CTRL_DAC_START   : std_logic_vector(31 downto 0) := x"0000002B"; -- 24b (1,0) DAC
  constant CTRL_PGA_START   : std_logic_vector(31 downto 0) := x"0000001D"; -- 16b (1,1) PGA
  constant CTRL_ADC_START   : std_logic_vector(31 downto 0) := x"0000001F"; -- 16b (1,1) ADC
  constant CTRL_ADC_PROTO   : std_logic_vector(31 downto 0) := x"0000000F"; -- 16b (1,0) ADC
  constant CTRL_NODEV_START : std_logic_vector(31 downto 0) := x"00000009";

  signal clk     : std_logic := '0';
  signal aresetn : std_logic := '0';
  signal awaddr  : std_logic_vector(5 downto 0) := (others => '0');
  signal awvalid : std_logic := '0';
  signal awready : std_logic;
  signal wdata   : std_logic_vector(31 downto 0) := (others => '0');
  signal wstrb   : std_logic_vector(3 downto 0) := "1111";
  signal wvalid  : std_logic := '0';
  signal wready  : std_logic;
  signal bresp   : std_logic_vector(1 downto 0);
  signal bvalid  : std_logic;
  signal bready  : std_logic := '0';
  signal araddr  : std_logic_vector(5 downto 0) := (others => '0');
  signal arvalid : std_logic := '0';
  signal arready : std_logic;
  signal rdata   : std_logic_vector(31 downto 0);
  signal rresp   : std_logic_vector(1 downto 0);
  signal rvalid  : std_logic;
  signal rready  : std_logic := '0';

  signal sclk, mosi, miso       : std_logic;
  signal cs_dac, cs_pga, cs_adc : std_logic;
  signal led_red, led_ir        : std_logic;

  signal miso_pga, miso_adc, miso_dac : std_logic;

  -- device model observation
  signal dac_rx, pga_rx, adc_rx                : std_logic_vector(31 downto 0);
  signal dac_bits, pga_bits, adc_bits          : natural;
  signal dac_frames, pga_frames, adc_frames    : natural;
  signal dac_viol, pga_viol, adc_viol          : natural;
  signal dac_min, pga_min, adc_min             : time;
  signal adc_reply : std_logic_vector(31 downto 0) := x"00000ABC";

  signal sim_done : boolean := false;

begin

  clk <= not clk after C_TCLK / 2 when not sim_done;

  miso <= miso_pga when cs_pga = '0' else
          miso_adc when cs_adc = '0' else
          '0';

  dut : entity work.poxi_regs
    generic map (G_CLK_DIV => 50)
    port map (
      s_axi_aclk => clk, s_axi_aresetn => aresetn,
      s_axi_awaddr => awaddr, s_axi_awvalid => awvalid, s_axi_awready => awready,
      s_axi_wdata => wdata, s_axi_wstrb => wstrb, s_axi_wvalid => wvalid,
      s_axi_wready => wready, s_axi_bresp => bresp, s_axi_bvalid => bvalid,
      s_axi_bready => bready, s_axi_araddr => araddr, s_axi_arvalid => arvalid,
      s_axi_arready => arready, s_axi_rdata => rdata, s_axi_rresp => rresp,
      s_axi_rvalid => rvalid, s_axi_rready => rready,
      spi_sclk => sclk, spi_mosi => mosi, spi_miso => miso,
      cs_dac_n => cs_dac, cs_pga_n => cs_pga, cs_adc_n => cs_adc,
      led_red => led_red, led_ir => led_ir);

  m_dac : entity work.spi_slave_model
    port map (cs_dac, sclk, mosi, miso_dac, false, 24, x"00000000",
              dac_rx, dac_bits, dac_frames, dac_viol, dac_min);

  m_pga : entity work.spi_slave_model
    port map (cs_pga, sclk, mosi, miso_pga, true, 16, x"00000000",
              pga_rx, pga_bits, pga_frames, pga_viol, pga_min);

  m_adc : entity work.spi_slave_model
    port map (cs_adc, sclk, mosi, miso_adc, true, 16, adc_reply,
              adc_rx, adc_bits, adc_frames, adc_viol, adc_min);

  p_stim : process
    variable l      : line;
    variable fails  : natural := 0;
    variable checks : natural := 0;
    variable rd     : std_logic_vector(31 downto 0);
    variable n_dac, n_pga, n_adc, v_viol : natural;

    type t_words is array (natural range <>) of std_logic_vector(31 downto 0);
    constant C_DAC_INIT : t_words := (x"00280000", x"0020000F", x"00300000",
                                      x"00380001", x"00181230");

    procedure log(msg : string) is
    begin
      write(l, msg);
      writeline(output, l);
    end procedure;

    procedure check(id : string; req : string; cond : boolean; msg : string) is
    begin
      checks := checks + 1;
      if cond then
        log("PASS " & id & " [" & req & "]: " & msg);
      else
        fails := fails + 1;
        log("FAIL " & id & " [" & req & "]: " & msg);
      end if;
    end procedure;

    procedure axi_write(addr : std_logic_vector(5 downto 0);
                        data : std_logic_vector(31 downto 0)) is
    begin
      awaddr  <= addr;
      wdata   <= data;
      awvalid <= '1';
      wvalid  <= '1';
      bready  <= '1';
      wait until rising_edge(clk) and awready = '1';
      awvalid <= '0';
      wvalid  <= '0';
      wait until rising_edge(clk) and bvalid = '1';
      bready  <= '0';
    end procedure;

    procedure axi_read(addr : std_logic_vector(5 downto 0);
                       data : out std_logic_vector(31 downto 0)) is
    begin
      araddr  <= addr;
      arvalid <= '1';
      rready  <= '1';
      wait until rising_edge(clk) and arready = '1';
      arvalid <= '0';
      wait until rising_edge(clk) and rvalid = '1';
      data    := rdata;
      rready  <= '0';
    end procedure;

    procedure wait_not_busy is
      variable s : std_logic_vector(31 downto 0);
    begin
      loop
        axi_read(A_STATUS, s);
        exit when s(0) = '0';
      end loop;
    end procedure;

    procedure spi(ctrl : std_logic_vector(31 downto 0);
                  tx   : std_logic_vector(31 downto 0)) is
    begin
      axi_write(A_TXDATA, tx);
      axi_write(A_CTRL, ctrl);
      wait_not_busy;
    end procedure;

  begin
    wait for 5 * C_TCLK;
    aresetn <= '1';
    wait until rising_edge(clk);

    -- HW-01
    axi_read(A_ID, rd);
    check("HW-01", "SWR-05", rd = x"50580200", "ID register = 0x" & to_hstring(rd));

    -- HW-02
    n_pga := pga_frames;
    n_adc := adc_frames;
    for i in C_DAC_INIT'range loop
      n_dac := dac_frames;
      spi(CTRL_DAC_START, C_DAC_INIT(i));
      wait for 1 ns;
      check("HW-02", "SWR-03", dac_frames = n_dac + 1 and dac_bits = 24 and
            dac_rx(23 downto 0) = C_DAC_INIT(i)(23 downto 0),
            "DAC word 0x" & to_hstring(C_DAC_INIT(i)(23 downto 0)) &
            " received as 0x" & to_hstring(dac_rx(23 downto 0)));
    end loop;
    check("HW-02", "SWR-03", dac_viol = 0, "DAC MOSI setup violations = " & integer'image(dac_viol));
    check("HW-02", "SWR-03", pga_frames = n_pga and adc_frames = n_adc,
          "PGA and ADC chip selects stayed high during DAC writes");

    -- HW-03
    n_pga := pga_frames;
    spi(CTRL_PGA_START, x"00004001");
    wait for 1 ns;
    check("HW-03", "SWR-03", pga_frames = n_pga + 1 and pga_bits = 16 and
          pga_rx(15 downto 0) = x"4001" and pga_viol = 0,
          "PGA gain word 0x4001 received, violations = " & integer'image(pga_viol));

    -- HW-04
    n_adc := adc_frames;
    spi(CTRL_ADC_START, x"00002100");
    axi_read(A_RXDATA, rd);
    check("HW-04", "SWR-04", adc_frames = n_adc + 1 and adc_rx(15 downto 0) = x"2100" and
          rd = x"00000ABC" and adc_viol = 0,
          "ADC control 0x2100 sent, RXDATA = 0x" & to_hstring(rd) &
          ", violations = " & integer'image(adc_viol));
    check("HW-04", "SWR-04", adc_min >= 500 ns, "minimum SCLK half period " & to_string(adc_min, ns));

    -- HW-05
    n_adc := adc_frames;
    axi_write(A_TXDATA, x"00002100");
    axi_write(A_CTRL, CTRL_ADC_START);
    axi_write(A_CTRL, CTRL_ADC_START);          -- while the first frame runs
    wait_not_busy;
    wait for 2 us;
    axi_read(A_STATUS, rd);
    check("HW-05", "SWR-05", rd(2) = '1' and adc_frames = n_adc + 1,
          "OVERRUN set, frames sent = " & integer'image(adc_frames - n_adc));
    axi_write(A_STATUS, x"00000004");
    axi_read(A_STATUS, rd);
    check("HW-05", "SWR-05", rd(2) = '0', "OVERRUN cleared by write-1-to-clear");

    -- HW-06
    axi_write(A_LED, x"00000003");
    wait until rising_edge(clk);
    axi_read(A_STATUS, rd);
    check("HW-06", "SWR-02,PR-07", led_red = '0' and led_ir = '0' and rd(3) = '1',
          "both LEDs requested: outputs off, LED_CONFLICT set");
    axi_write(A_LED, x"00000002");
    wait until rising_edge(clk);
    check("HW-06", "SWR-02,PR-07", led_red = '1' and led_ir = '0', "RED only");
    axi_write(A_LED, x"00000001");
    wait until rising_edge(clk);
    check("HW-06", "SWR-02,PR-07", led_red = '0' and led_ir = '1', "IR only");
    axi_write(A_LED, x"00000000");

    -- HW-07
    n_dac := dac_frames;
    n_pga := pga_frames;
    n_adc := adc_frames;
    axi_write(A_CTRL, CTRL_NODEV_START);
    wait for 5 us;
    axi_read(A_STATUS, rd);
    check("HW-07", "SWR-05", rd(4) = '1' and rd(0) = '0' and dac_frames = n_dac and
          pga_frames = n_pga and adc_frames = n_adc,
          "CFG_ERR set and no chip select asserted");
    axi_write(A_STATUS, x"00000010");

    -- HW-08: reproduce the prototype ADC configuration CPOL = 1, CPHA = 0
    v_viol := adc_viol;
    spi(CTRL_ADC_PROTO, x"00002100");
    wait for 1 ns;
    check("HW-08", "PR-05", adc_viol > v_viol,
          "prototype mode (1,0): MOSI changed on the AD7887 latch edge " &
          integer'image(adc_viol - v_viol) & " times in one 0x2100 frame");

    log("tb_poxi_regs: " & integer'image(checks) & " checks, " &
        integer'image(fails) & " failures");
    if fails /= 0 then
      report "tb_poxi_regs FAILED" severity failure;
    end if;
    sim_done <= true;
    wait;
  end process p_stim;

end architecture sim;
