# Product brief: signal-chain increment

## Problem 

The prototype acquired and plotted the PPG waveform but did not compute
SpO2 or pulse rate, and a review found defects that would make any such
value wrong (filter reset on every sample, filters designed for the wrong
rate, channels mixed in one filter, a wait loop that never waits).

## Goal of this increment

A signal chain whose behaviour is defined by requirements, reproducible
on any PC, and safe in the sense that it shows no value when it cannot
trust one.

## Users of this increment

- Firmware and FPGA engineers continuing the design (hardware bring-up).
- A test engineer who needs host tools to record and check device output.
- Regulatory / quality colleagues who need traceability and a risk file to
  build on.

## In scope

FPGA SPI peripheral, firmware core, Zynq glue, host decoder and monitor,
software-in-the-loop test bench, requirements, risk excerpt, verification
evidence.

## Out of scope

Hardware redesign, probe, calibration, clinical evaluation, alarm system,
user interface beyond the host monitor.

## Done criteria and status

| Criterion | Status |
|---|---|
| Every requirement has a passing automated test | met ([traceability](results/traceability.md)) |
| All prototype findings reproduced and fixed | met, PR-08 and PR-09 by review ([prototype review](prototype-review.md)) |
| No valid reading outside tolerance in the probe, motion and perfusion scenarios | met on synthetic data ([characterisation](results/characterisation.md)) |
| Known limits written down, not hidden | met ([risk analysis](regulatory/risk-analysis.md), open items) |
| Runs on the board | not started |

## Next increments

| # | Increment | Closes | First measurable result |
|---|---|---|---|
| 1 | Hardware bring-up with this firmware | verification gap | ISR time, SPI waveforms, TIA settling after LED switch |
| 2 | Ambient flicker mitigation | H-06 | SpO2 bias under 100 Hz flicker below 0.5 points |
| 3 | Motion detection not based on rhythm | H-01, H-10 | readings available at 20 % beat variation without accepting motion |
| 4 | Report fault cause and dropped samples in telemetry | H-04 | host shows FAULT reason and loss count |
| 5 | Calibration study preparation | H-07 | study protocol draft against ISO 80601-2-61 |
