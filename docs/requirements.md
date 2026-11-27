# Software and FPGA requirements

Scope: the re-engineered signal chain of this project. Each requirement
traces to a hazard in [risk-analysis.md](regulatory/risk-analysis.md) and to
tests through [results/traceability.md](results/traceability.md), which is
generated from the test logs. A requirement without a passing test fails the
build.

| ID | Requirement | Hazard |
|---|---|---|
| SWR-01 | Sample red and IR at 125 Hz each, with a dark (LED off) sample after each LED pulse, in the fixed order RED, dark, IR, dark. | H-06 |
| SWR-02 | Never drive both LEDs at the same time. Enforced in the FPGA (interlock) and rejected by the software API. | H-05 |
| SWR-03 | Configure DAC, PGA and ADC with command words that match the device datasheets. | H-04 |
| SWR-04 | Use, per device, the SPI mode that matches the datasheet latch and output edges; MOSI stable for at least 100 ns before every latch edge. | H-04 |
| SWR-05 | Detect SPI failures (timeout, overrun, configuration error, wrong peripheral ID). On failure in operation: LEDs off, acquisition stopped, output flagged FAULT. | H-04 |
| SWR-06 | Subtract the dark sample from each LED sample. | H-06 |
| SWR-07 | Band-pass each channel 0.3 Hz to 6 Hz (2nd-order Butterworth HP and LP) designed for the actual per-channel rate, with separate filter state per channel. Coefficients generated, not hand-typed. | H-01 |
| SWR-08 | Heart rate within 2 bpm on clean synthetic signals from 40 to 180 bpm. | H-01 |
| SWR-09 | Compute R from per-beat AC/DC of both channels; map R to SpO2 with the prototype R-curve (uncalibrated, see H-07). | H-07 |
| SWR-10 | No valid reading during warm-up or before five consecutive clean beats. Invalid readings are never displayed as values. | H-01, H-09 |
| SWR-11 | Flag ADC saturation; a saturated sample invalidates the reading and clears the beat history. | H-02 |
| SWR-12 | Flag probe-off (ambient-corrected level outside 200 to 3900 codes) on the first affected sample; invalidate the reading. | H-02 |
| SWR-13 | Flag low perfusion (perfusion index below 0.2 %); invalidate the reading. | H-01 |
| SWR-14 | Flag an unstable signal (beat interval variation, amplitude ratio or R spread above limits); invalidate the reading. | H-01 |
| SWR-15 | Flag loss of pulse (no beat for 3 s); invalidate the reading. | H-03 |
| SWR-16 | Telemetry frames carry a sequence number and CRC-16; the host drops corrupted frames and counts lost ones. | H-04 |
| SWR-17 | The interrupt-to-main-loop queue never blocks the interrupt; overflow is counted. | H-04 |
| SWR-18 | Shutdown: LEDs off, DAC outputs three-state, ADC in shutdown mode. | H-05 |

Parameter values (thresholds, timings) are design choices tuned on synthetic
data. They are not clinically justified and would have to be re-derived from
hardware and clinical data.
