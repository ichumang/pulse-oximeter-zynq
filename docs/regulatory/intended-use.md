# Intended use and regulatory position
  
## This repository

Engineering reference for the signal chain of a two-wavelength transmission
pulse oximeter. It is **not a medical device**, not intended for diagnosis or
monitoring of any person, and not validated. The SpO2 curve is uncalibrated.

## If it became a product

The points below are the starting assumptions a product team would have to
confirm with a regulatory specialist and a notified body. They are not a
classification decision.

| Topic | Assumption | Consequence |
|---|---|---|
| Intended purpose | Spot-check and continuous monitoring of SpO2 and pulse rate, adults, finger probe | Defines the clinical evaluation and the accuracy claims |
| EU classification | MDR Annex VIII, Rule 10: active device for monitoring vital physiological parameters. Class IIa; Class IIb where variations could result in immediate danger (e.g. intensive care monitoring) | Notified body involvement, QMS to ISO 13485 |
| Software safety class | IEC 62304 Class C as a starting point: a wrong reading can contribute to serious injury (missed hypoxaemia). Lower only with risk controls outside the software | Full lifecycle rigour: unit verification, integration, traceability, SOUP list |
| Essential performance | SpO2 accuracy, pulse rate accuracy, signal-inadequacy indication | ISO 80601-2-61 (SpO2 Arms of 4 % or better over 70 % to 100 % SaO2, from a controlled desaturation study); the 2026 edition adds requirements on performance across skin pigmentation |
| Basic safety | Electrical, thermal (probe temperature), mechanical | IEC 60601-1, IEC 60601-1-2 (EMC), ISO 80601-2-61 particular clauses |
| Risk management | ISO 14971 process | [risk-analysis.md](risk-analysis.md) is an excerpt for the signal chain only |
| Usability | Display of invalid states, alarm behaviour | IEC 62366-1, IEC 60601-1-8 if alarms are provided |
| ML components | The SQI experiment is host-side only | A learned safety component would likely be high-risk under the EU AI Act, Article 6(1), on top of the MDR |

## What the repository already does in that direction

- Requirements with IDs, linked to hazards and to tests; the build fails if a
  requirement has no passing test ([traceability](../results/traceability.md)).
- Unit, integration (software-in-the-loop, in the core repository) and FPGA
  simulation tests in CI, including sanitizers, static analysis, coverage and
  a mutation check.
- Known limits recorded as open items instead of being tuned away
  ([characterisation](../results/characterisation.md)).
- Third-party software in the target build (SOUP, software of unknown
  provenance, in IEC 62304 terms): the Xilinx standalone BSP (timer,
  interrupt controller, UART output) and the C standard library (`exp`,
  `sqrt`, `isnan`). Host tools use numpy, scipy, scikit-learn, matplotlib,
  pyserial and hypothesis ([requirements.txt](../../requirements.txt)).
