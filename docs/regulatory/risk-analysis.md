# Risk analysis excerpt: signal chain (ISO 14971 structure)
 
Scope: hazards that the FPGA, firmware and host software can cause or
control. Probability is not estimated: there is no field or hardware data.
Status is *controlled* when a risk control exists and its verification
passes, *open* when a residual risk is known and not yet reduced.

| ID | Hazardous situation | Possible harm | Cause | Risk control | Verification | Status |
|---|---|---|---|---|---|---|
| H-01 | Wrong SpO2 or pulse rate shown as valid | Missed or delayed treatment of hypoxaemia | Motion, low perfusion, noise | SWR-07, SWR-10, SWR-13, SWR-14 | SIL tests; [characterisation](../results/characterisation.md) | Open: at 4 codes rms noise the gate passed readings up to 2.2 points off; on the random harsh set the gate accepted 25 % of unreliable readings ([SQI experiment](../results/sqi_experiment.md)) |
| H-02 | Value still shown after the probe is removed or flooded with light | False reassurance | Probe off, detector saturation | SWR-11, SWR-12 | SIL tests; first version of SWR-12 failed its test (filtered level reacted too late) and was changed to the raw level | Controlled (simulation) |
| H-03 | Last value shown although the pulse is lost | False reassurance | Cardiac arrest, occlusion, probe shift | SWR-15 | SIL test | Controlled (simulation) |
| H-04 | Frozen or corrupted values | Wrong clinical decision | SPI failure, lost or corrupted UART data, queue overflow | SWR-03, SWR-04, SWR-05, SWR-16, SWR-17 | C, VHDL and protocol fuzz tests | Controlled (simulation); dropped-sample counter is not yet sent to the host |
| H-05 | Both LED bridge legs driven | Overheating of drive stage or probe, burn | Software error | SWR-02 (FPGA interlock + API), SWR-18 | VHDL HW-06, C tests | Controlled in logic; board-level behaviour not verified |
| H-06 | Ambient light biases the reading | Wrong SpO2 | Room light, 100 Hz flicker | SWR-01, SWR-06 | SIL tests | Open: constant ambient is removed; 100 Hz flicker of 50 codes biased SpO2 by up to 1.9 points without being flagged. Candidates: faster LED multiplexing (needs TIA settling data), flicker-synchronous dark sampling, optical shielding |
| H-07 | Systematic SpO2 error | Wrong clinical decision | Uncalibrated R-curve | Not for clinical use; calibration study required | - | Open by design |
| H-08 | High SpO2 shown with carboxy- or methaemoglobin | False reassurance | Physics of two-wavelength oximetry | Cannot be detected by this design; labelling only | - | Open (labelling) |
| H-09 | User reads a delayed value as current | Late reaction | Five-beat history, warm-up | SWR-10; response times documented | SIL: 5 to 10 s to first valid reading after an event | Open (usability) |
| H-10 | No reading for patients with irregular rhythm | Loss of monitoring | Interval-based instability check | - | SIL: at 20 % beat interval variation 40 % of readings blocked | Open: needs a motion detector that does not rely on rhythm |

Hardware hazards of the probe (pressure, temperature, electrical isolation)
are outside this excerpt.
