# pulse-oximeter-zynq

[![ci](https://github.com/ichumang/pulse-oximeter-zynq/actions/workflows/ci.yml/badge.svg)](https://github.com/ichumang/pulse-oximeter-zynq/actions/workflows/ci.yml)

Signal chain of a two-wavelength transmission pulse oximeter on a Xilinx
Zynq-7000 (XC7Z020): a VHDL SPI peripheral for the analog front end,
bare-metal C firmware, host tools, and the requirements, risk and
verification records that go with them.

> **Status:** engineering reference, not a medical device. Verified in
> simulation and on a PC only (unit tests, FPGA simulation,
> software-in-the-loop). This version has not run on the board. The SpO2
> curve is uncalibrated.

## Background

The design started as a prototype: an XC7Z020
board with a Pmod DA/AD/PGA interface board, a red / IR finger probe, a
custom SPI IP in VHDL, bare-metal C and a Java GUI. I contributed to all
parts of it: the SPI VHDL and AXI IP, the Zynq firmware and filters, the
GUI, board bring-up and Python test tools. The prototype acquired and
plotted the PPG waveform; it did not compute SpO2 or heart rate.

This project is a new implementation written from the device datasheets.
It fixes the nine findings of a review of the prototype listing
([prototype review](docs/prototype-review.md)), adds SpO2 and heart-rate
estimation with signal-quality gating, and puts every requirement under an
automated test.

## What is here and what is not

This repository is the public part of the project. Everything in it builds
and runs here:

- the FPGA peripheral in VHDL (SPI master, AXI4-Lite register block with a hardware LED interlock), with testbenches, an SPI device model that checks setup times, and a mutation check;
- the firmware front end: SPI driver, DAC / PGA / ADC command words, acquisition schedule, interrupt-to-main-loop queue, bring-up and shutdown, telemetry frames, with unit tests against a register model of the FPGA peripheral;
- the Zynq application (timer interrupt, interrupt controller, main loop), compile-checked against BSP stubs, and the interfaces of the signal processing (`firmware/include/ppg_proc.h`, `poxi_types.h`);
- the host decoder and monitor, tested against the firmware's own frame encoder and through a pseudo-terminal;
- the ML signal-quality experiment, rebuilt here from the published data set;
- requirements, architecture, prototype review, intended use, risk analysis and the results.

The signal processing (filters, beat detection, heart rate, ratio R and
SpO2, quality gating), the filter design, the synthetic signal model and the
software-in-the-loop harness are in a private core repository. Their
results are published here: the
[characterisation](docs/results/characterisation.md), the
[prototype review values](docs/results/prototype_review.md) and the core
column of the [traceability matrix](docs/results/traceability.md). The core
is available for review on request.

## Results

Runs in this repository (`make all`):

| Check | Result |
|---|---|
| Firmware unit tests of the public modules (C99, `-Werror`, AddressSanitizer + UBSan) | 93 checks pass |
| FPGA testbenches (GHDL) | SPI core 512 checks, AXI peripheral with device models 18 checks, all pass; 5 of 5 injected RTL faults detected |
| Host tests: decoder against the firmware encoder (fuzzed), serial path through a pseudo-terminal, ML study | 11 pass, 1 skipped (needs a device) |
| Coverage of the public firmware sources | 94.1 % lines, 76.7 % branches |
| Static analysis (cppcheck), compile check of the Zynq glue | clean |
| ML study: unreliable readings accepted by the firmware flag alone / by the flag AND a gradient-boosting model | 25 % / 16 %, at 79 % / 67 % availability |

From the private core repository, commit `d42d5f397d8c` (published results):

| Check | Result |
|---|---|
| All tests of the core | 102 C checks, 46 host tests; coverage 95.2 % lines, 81.6 % branches |
| Heart rate, 40 to 180 bpm, clean synthetic signal | max error 0.6 bpm |
| R and SpO2 mapping, 70 to 100 % | max error 1.0 point against the same uncalibrated curve (consistency, not accuracy) |
| Motion, probe off, saturation, low perfusion, lost pulse | reading blocked; 0 valid readings outside tolerance |
| Requirements and prototype findings without a passing test, here or in the core | none ([traceability](docs/results/traceability.md)) |

Known limits, kept as open items in the
[risk analysis](docs/regulatory/risk-analysis.md): noise from 4 ADC codes
rms and 100 Hz light flicker from 50 codes bias SpO2 by up to 2.2 and
1.9 points without being flagged, and an irregular heart rhythm
blocks readings ([characterisation](docs/results/characterisation.md)).
All of these hold for simulation and synthetic signals only.

![Reading blocked during motion and probe-off](docs/results/figures/sqi_timeline.png)

## Architecture

```mermaid
flowchart LR
  AFE[DAC / PGA / ADC<br/>interface board] <-->|SPI| PL[FPGA: poxi_regs<br/>spi_master, LED interlock]
  PL <-->|AXI4-Lite| ISR[Cortex-A9 timer ISR<br/>500 Hz slots]
  ISR --> Q[(queue)] --> MAIN[main loop<br/>filters, beats, HR, SpO2, quality]
  MAIN -->|UART frames, CRC-16| HOST[host monitor / test tools]
```

All hardware access goes through two function pointers, so the same
firmware modules run on the Zynq and on a PC against a register model of
the FPGA peripheral. Details, timing and design decisions:
[docs/architecture.md](docs/architecture.md).

## Where to look

| Topic | Files |
|---|---|
| FPGA peripheral and its verification | `hw/rtl/poxi_regs.vhd`, `hw/rtl/spi_master.vhd`, `hw/sim/tb_poxi_regs.vhd`, `hw/sim/spi_slave_model.vhd`, `hw/sim/mutation_check.py` |
| Front-end firmware: SPI with timeout and error checks, device commands, slot schedule | `firmware/src/poxi_spi.c`, `afe_devices.c`, `acq.c`, `frontend.c` |
| Interrupt-to-main-loop queue, telemetry frames | `firmware/src/ring.c`, `poxi_proto.c` |
| Zynq application | `firmware/port/zynq/main_zynq.c` |
| Interfaces of the signal processing | `firmware/include/ppg_proc.h`, `poxi_types.h` |
| Host decoder and monitor, tested against the firmware code | `python/poxi/proto.py`, `host.py`, `python/tests/test_protocol.py`, `test_host.py` |
| ML signal-quality experiment | `python/poxi/sqi.py`, `data/`, [results](docs/results/sqi_experiment.md) |
| Requirements and traceability | [requirements](docs/requirements.md), [traceability](docs/results/traceability.md), `tools/trace.py` |
| Medical-device side | [intended use and regulatory position](docs/regulatory/intended-use.md), [risk analysis excerpt](docs/regulatory/risk-analysis.md) |
| Product | [product brief and next increments](docs/product-brief.md), [prototype review](docs/prototype-review.md) |

## Running it

Linux with gcc, make, GHDL, cppcheck and Python 3.10 or newer:

```sh
sudo apt-get install ghdl cppcheck
pip install -r requirements.txt
make all
```

`make all` fails if a test fails or a requirement has neither a passing test
here nor a passing test in the published core summary. Host monitor for a
real device: `python -m poxi.host --port /dev/ttyUSB0` (run from `python/`).

## Not in this project

The original prototype code, the Vivado project and the interface-board
design are shared work of the project team and are not published.

## Tooling

Developed with AI coding assistance. All results above come from the
automated tests of this repository and of the core repository.

## License

MIT for the contents of this repository, see [LICENSE](LICENSE). Not for
use on people.
