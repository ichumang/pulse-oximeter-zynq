# Architecture
 
## Signal chain

```mermaid
flowchart LR
  subgraph probe[Finger probe]
    LED[Red 660 nm / IR LEDs<br/>anti-parallel]
    PD[Photodiode]
  end
  subgraph board[Pmod interface board]
    HB[H-bridge]
    TIA[TIA + ambient<br/>subtraction]
    PGA[MCP6S2x PGA]
    ADC[AD7887 12-bit ADC]
    DAC[AD5624R 4-ch DAC]
  end
  subgraph pl[Zynq PL]
    REGS[poxi_regs<br/>AXI4-Lite, LED interlock]
    SPI[spi_master]
  end
  subgraph ps[Zynq PS, Cortex-A9]
    ISR[timer ISR 500 Hz<br/>frontend + acq]
    RING[(SPSC queue)]
    MAIN[main loop<br/>ppg_proc + framing]
  end
  HOST[Host: decoder, monitor,<br/>test tools]

  DAC -->|LED intensity| HB --> LED
  LED -. light through finger .-> PD --> TIA --> PGA --> ADC
  ADC <-->|SPI| SPI
  DAC <-->|SPI| SPI
  PGA <-->|SPI| SPI
  SPI --- REGS
  REGS -->|RED / IR| HB
  REGS <-->|M_AXI_GP0| ISR
  ISR --> RING --> MAIN -->|UART frames| HOST
```

The interface board and probe are the prototype hardware; this project
covers everything from the FPGA pins upwards.

## Timing

One 2 ms slot per timer interrupt, four slots per cycle:

| Slot | LED during slot | ADC result read at the end of the slot |
|---|---|---|
| 0 | red | red level |
| 1 | off | dark level after red |
| 2 | IR | IR level |
| 3 | off | dark level after IR |

Each channel is sampled at 125 Hz. The ISR reads the ADC first (the AD7887
samples on the second rising SCLK edge, before the LEDs change), then
switches the LEDs for the next slot.

Calculated SPI frame times at 1 MHz SCLK, including setup, hold and CS gap
(one half period each): ADC 17.5 us, DAC 25.5 us. ISR execution time on
the Zynq has not been measured.

## FPGA

`hw/rtl/poxi_regs.vhd` is an AXI4-Lite slave with six registers (map in the
file header). It wraps `hw/rtl/spi_master.vhd`, routes chip select to the
device latched at START, and interlocks the two LED outputs. Software sees
BUSY, DONE and sticky error flags (OVERRUN, LED_CONFLICT, CFG_ERR).

## Firmware

| Module | Responsibility | Runs in |
|---|---|---|
| `poxi_spi` | register access, one SPI frame with timeout and error check | ISR, init |
| `afe_devices` | DAC / ADC / PGA command words (pure functions) | ISR, init |
| `acq` | slot schedule, saturation flags | ISR |
| `frontend` | bring-up sequence, per-slot service, fault latch, shutdown | ISR, init |
| `ring` | lock-free single-producer / single-consumer queue | ISR to main |
| `biquad` (core) | 2nd-order IIR, transposed direct form II | main |
| `ppg_proc` (core) | ambient subtraction, band-pass, beat detection, HR, R, SpO2, quality flags | main |
| `poxi_proto` | telemetry frames with sequence number and CRC-16 | main |
| `firmware/port/zynq/main_zynq.c` | timer, interrupt controller, UART output | target only |

All hardware access goes through `poxi_bus_t` (two function pointers), so
the same modules run on the Zynq and on a PC against
`firmware/tests/fake_poxi.c`, a register model of the FPGA peripheral. No
dynamic memory, no recursion, no OS.

Modules marked *core* are implemented in the private core repository; their
interfaces (`firmware/include/biquad.h`, `ppg_proc.h`, `poxi_types.h`) and
their test results are public.

## Design decisions

| # | Decision | Reason | Alternative rejected |
|---|---|---|---|
| D-1 | SPI master in programmable logic, per-transfer mode and length | Three devices with different modes and frame lengths; the CPU only writes a word and polls | PS SPI controller: fixed pins through EMIO and per-device reconfiguration in software |
| D-2 | SCLK 1 MHz | The AD7887 is rated for 2 MHz maximum; one conversion per slot needs far less | 2 MHz as on the prototype: no margin |
| D-3 | Dark sample after each LED pulse, subtracted per channel | Removes constant ambient light | Hardware ambient cancellation only (DAC channel D): needs per-site tuning |
| D-4 | Filter coefficients generated from the schedule's sample rate | The prototype used 500 Hz coefficients at 125 Hz (PR-03) | Hand-typed constants |
| D-5 | Double precision, TDF-II | The Cortex-A9 has a double-precision FPU; two states per stage | Fixed point: no gain on this CPU, harder to verify |
| D-6 | Rule-based quality gating in firmware, ML only on the host | Deterministic, testable, explainable; learned gating needs clinical data (see SQI experiment) | ML classifier in the device |
| D-7 | LED interlock in hardware and in the API | A software bug must not be able to drive both bridge legs | Software check only |
| D-8 | Reading valid only after five clean beats, history cleared on any event | Never mix data from before and after a probe or signal event | Exponential averaging |
