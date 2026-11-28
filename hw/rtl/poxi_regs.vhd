-- poxi_regs.vhd
--
-- AXI4-Lite peripheral for the pulse-oximeter front end.
-- Wraps spi_master and routes its chip select to the DAC, PGA or ADC.
--
-- Register map (32-bit, byte offsets):
--   0x00 CTRL    RW  [0] START (write 1, reads 0)
--                    [2:1] DEV   01 = DAC, 10 = PGA, 11 = ADC
--                    [3] CPOL  [4] CPHA  [5] LEN24 (0: 16 bit, 1: 24 bit)
--   0x04 STATUS  R/W1C
--                    [0] BUSY          read only 
--                    [1] DONE          sticky, cleared by START or W1C
--                    [2] OVERRUN       START written while busy (ignored)
--                    [3] LED_CONFLICT  both LEDs requested (both forced off)
--                    [4] CFG_ERR       START written with DEV = 00
--   0x08 TXDATA  RW  frame to send, LSB-aligned
--   0x0C RXDATA  RO  frame received by the last transfer, LSB-aligned
--   0x10 LED     RW  [0] IR  [1] RED   (both set -> both outputs off)
--   0x14 ID      RO  G_ID
--
-- The red and IR LEDs share one H-bridge. Driving both bridge legs at once
-- would short the supply through the MOSFETs, so the outputs are interlocked
-- in hardware and do not depend on software behaving.

library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity poxi_regs is
  generic (
    G_CLK_DIV : positive := 50;
    G_ID      : std_logic_vector(31 downto 0) := x"50580200"
  );
  port (
    s_axi_aclk    : in  std_logic;
    s_axi_aresetn : in  std_logic;
    s_axi_awaddr  : in  std_logic_vector(5 downto 0);
    s_axi_awvalid : in  std_logic;
    s_axi_awready : out std_logic;
    s_axi_wdata   : in  std_logic_vector(31 downto 0);
    s_axi_wstrb   : in  std_logic_vector(3 downto 0);
    s_axi_wvalid  : in  std_logic;
    s_axi_wready  : out std_logic;
    s_axi_bresp   : out std_logic_vector(1 downto 0);
    s_axi_bvalid  : out std_logic;
    s_axi_bready  : in  std_logic;
    s_axi_araddr  : in  std_logic_vector(5 downto 0);
    s_axi_arvalid : in  std_logic;
    s_axi_arready : out std_logic;
    s_axi_rdata   : out std_logic_vector(31 downto 0);
    s_axi_rresp   : out std_logic_vector(1 downto 0);
    s_axi_rvalid  : out std_logic;
    s_axi_rready  : in  std_logic;

    spi_sclk : out std_logic;
    spi_mosi : out std_logic;
    spi_miso : in  std_logic;
    cs_dac_n : out std_logic;
    cs_pga_n : out std_logic;
    cs_adc_n : out std_logic;
    led_red  : out std_logic;
    led_ir   : out std_logic
  );
end entity poxi_regs;

architecture rtl of poxi_regs is

  constant C_CTRL   : unsigned(3 downto 0) := x"0";
  constant C_STATUS : unsigned(3 downto 0) := x"1";
  constant C_TXDATA : unsigned(3 downto 0) := x"2";
  constant C_RXDATA : unsigned(3 downto 0) := x"3";
  constant C_LED    : unsigned(3 downto 0) := x"4";
  constant C_ID     : unsigned(3 downto 0) := x"5";

  -- AXI handshake state
  signal awready_r : std_logic := '0';
  signal wready_r  : std_logic := '0';
  signal bvalid_r  : std_logic := '0';
  signal arready_r : std_logic := '0';
  signal rvalid_r  : std_logic := '0';
  signal rdata_r   : std_logic_vector(31 downto 0) := (others => '0');
  signal waddr_l   : unsigned(3 downto 0) := (others => '0');
  signal wdata_l   : std_logic_vector(31 downto 0) := (others => '0');
  signal wstrb_l   : std_logic_vector(3 downto 0) := (others => '0');
  signal raddr_l   : unsigned(3 downto 0) := (others => '0');

  -- registers
  signal cfg_dev   : std_logic_vector(1 downto 0) := "00";
  signal cfg_cpol  : std_logic := '0';
  signal cfg_cpha  : std_logic := '0';
  signal cfg_len24 : std_logic := '0';
  signal txdata    : std_logic_vector(31 downto 0) := (others => '0');
  signal led_req   : std_logic_vector(1 downto 0) := "00";
  signal st_done   : std_logic := '0';
  signal st_ovr    : std_logic := '0';
  signal st_ledc   : std_logic := '0';
  signal st_cfg    : std_logic := '0';

  -- SPI core interface
  signal spi_start : std_logic := '0';
  signal spi_busy  : std_logic;
  signal spi_done  : std_logic;
  signal spi_rx    : std_logic_vector(31 downto 0);
  signal spi_cs_n  : std_logic;
  signal spi_nbits : unsigned(5 downto 0);
  signal dev_l     : std_logic_vector(1 downto 0) := "00";

  function apply_strb(old_v, new_v : std_logic_vector(31 downto 0);
                      strb         : std_logic_vector(3 downto 0))
    return std_logic_vector is
    variable r : std_logic_vector(31 downto 0) := old_v;
  begin
    for i in 0 to 3 loop
      if strb(i) = '1' then
        r(8*i+7 downto 8*i) := new_v(8*i+7 downto 8*i);
      end if;
    end loop;
    return r;
  end function;

begin

  s_axi_awready <= awready_r;
  s_axi_wready  <= wready_r;
  s_axi_bvalid  <= bvalid_r;
  s_axi_bresp   <= "00";
  s_axi_arready <= arready_r;
  s_axi_rvalid  <= rvalid_r;
  s_axi_rdata   <= rdata_r;
  s_axi_rresp   <= "00";

  spi_nbits <= to_unsigned(24, 6) when cfg_len24 = '1' else to_unsigned(16, 6);

  u_spi : entity work.spi_master
    generic map (G_CLK_DIV => G_CLK_DIV, G_WIDTH => 32)
    port map (
      clk     => s_axi_aclk,
      rst_n   => s_axi_aresetn,
      start   => spi_start,
      cpol    => cfg_cpol,
      cpha    => cfg_cpha,
      nbits   => spi_nbits,
      tx_data => txdata,
      rx_data => spi_rx,
      busy    => spi_busy,
      done    => spi_done,
      sclk    => spi_sclk,
      mosi    => spi_mosi,
      miso    => spi_miso,
      cs_n    => spi_cs_n
    );

  -- chip select follows the device latched at START, not the live register
  cs_dac_n <= spi_cs_n when dev_l = "01" else '1';
  cs_pga_n <= spi_cs_n when dev_l = "10" else '1';
  cs_adc_n <= spi_cs_n when dev_l = "11" else '1';

  -- LED interlock
  led_red <= led_req(1) and not led_req(0);
  led_ir  <= led_req(0) and not led_req(1);

  p_regs : process (s_axi_aclk)
    variable v_ctrl   : std_logic_vector(31 downto 0);
    variable v_status : std_logic_vector(31 downto 0);
    variable v_led    : std_logic_vector(31 downto 0);
    variable v_busy   : std_logic;
  begin
    if rising_edge(s_axi_aclk) then
      if s_axi_aresetn = '0' then
        awready_r <= '0';
        wready_r  <= '0';
        bvalid_r  <= '0';
        arready_r <= '0';
        rvalid_r  <= '0';
        rdata_r   <= (others => '0');
        cfg_dev   <= "00";
        cfg_cpol  <= '0';
        cfg_cpha  <= '0';
        cfg_len24 <= '0';
        txdata    <= (others => '0');
        led_req   <= "00";
        st_done   <= '0';
        st_ovr    <= '0';
        st_ledc   <= '0';
        st_cfg    <= '0';
        spi_start <= '0';
        dev_l     <= "00";
      else
        spi_start <= '0';
        v_busy    := spi_busy or spi_start;

        if spi_done = '1' then
          st_done <= '1';
        end if;

        ------------------------------------------------------------------
        -- write channel: accept AW and W together, respond after handshake
        ------------------------------------------------------------------
        awready_r <= '0';
        wready_r  <= '0';
        if s_axi_awvalid = '1' and s_axi_wvalid = '1' and
           awready_r = '0' and bvalid_r = '0' then
          awready_r <= '1';
          wready_r  <= '1';
          waddr_l   <= unsigned(s_axi_awaddr(5 downto 2));
          wdata_l   <= s_axi_wdata;
          wstrb_l   <= s_axi_wstrb;
        end if;

        if awready_r = '1' then
          bvalid_r <= '1';
          case waddr_l is
            when C_CTRL =>
              v_ctrl    := apply_strb(x"000000" & "00" & cfg_len24 & cfg_cpha &
                                      cfg_cpol & cfg_dev & '0', wdata_l, wstrb_l);
              cfg_dev   <= v_ctrl(2 downto 1);
              cfg_cpol  <= v_ctrl(3);
              cfg_cpha  <= v_ctrl(4);
              cfg_len24 <= v_ctrl(5);
              if wstrb_l(0) = '1' and wdata_l(0) = '1' then
                if v_busy = '1' then
                  st_ovr <= '1';
                elsif v_ctrl(2 downto 1) = "00" then
                  st_cfg <= '1';
                else
                  spi_start <= '1';
                  dev_l     <= v_ctrl(2 downto 1);
                  st_done   <= '0';
                end if;
              end if;
            when C_STATUS =>
              if wstrb_l(0) = '1' then
                if wdata_l(1) = '1' then st_done <= '0'; end if;
                if wdata_l(2) = '1' then st_ovr  <= '0'; end if;
                if wdata_l(3) = '1' then st_ledc <= '0'; end if;
                if wdata_l(4) = '1' then st_cfg  <= '0'; end if;
              end if;
            when C_TXDATA =>
              txdata <= apply_strb(txdata, wdata_l, wstrb_l);
            when C_LED =>
              v_led   := apply_strb(x"0000000" & "00" & led_req, wdata_l, wstrb_l);
              led_req <= v_led(1 downto 0);
              if v_led(1 downto 0) = "11" then
                st_ledc <= '1';
              end if;
            when others =>
              null;
          end case;
        end if;

        if bvalid_r = '1' and s_axi_bready = '1' then
          bvalid_r <= '0';
        end if;

        ------------------------------------------------------------------
        -- read channel: ARREADY first, RVALID after the handshake
        ------------------------------------------------------------------
        arready_r <= '0';
        if s_axi_arvalid = '1' and arready_r = '0' and rvalid_r = '0' then
          arready_r <= '1';
          raddr_l   <= unsigned(s_axi_araddr(5 downto 2));
        end if;

        if arready_r = '1' then
          rvalid_r <= '1';
          v_status := (others => '0');
          v_status(0) := v_busy;
          v_status(1) := st_done;
          v_status(2) := st_ovr;
          v_status(3) := st_ledc;
          v_status(4) := st_cfg;
          case raddr_l is
            when C_CTRL   => rdata_r <= x"000000" & "00" & cfg_len24 & cfg_cpha &
                                        cfg_cpol & cfg_dev & '0';
            when C_STATUS => rdata_r <= v_status;
            when C_TXDATA => rdata_r <= txdata;
            when C_RXDATA => rdata_r <= spi_rx;
            when C_LED    => rdata_r <= x"0000000" & "00" & led_req;
            when C_ID     => rdata_r <= G_ID;
            when others   => rdata_r <= (others => '0');
          end case;
        end if;

        if rvalid_r = '1' and s_axi_rready = '1' then
          rvalid_r <= '0';
        end if;
      end if;
    end if;
  end process p_regs;

end architecture rtl;
