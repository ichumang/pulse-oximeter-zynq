"""Flag bits of the firmware's public interface, read from
firmware/include/poxi_types.h so the host tools cannot drift from it.""" 

from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TYPES_H = ROOT / "firmware" / "include" / "poxi_types.h"
_TEXT = TYPES_H.read_text()


def _bits(prefix: str) -> dict[str, int]:
    return {m.group(1): 1 << int(m.group(2))
            for m in re.finditer(rf"#define {prefix}(\w+)\s+\(1u << (\d+)\)", _TEXT)}


RESULT_FLAGS = _bits("PPG_F_")       # result frame: VALID, WARMUP, ...
ACQ_FLAGS = _bits("ACQ_FLAG_")       # raw frame: SAT_RED, SAT_IR, SAT_DARK

F_VALID = RESULT_FLAGS["VALID"]
F_WARMUP = RESULT_FLAGS["WARMUP"]
F_SATURATED = RESULT_FLAGS["SATURATED"]
F_PROBE_OFF = RESULT_FLAGS["PROBE_OFF"]
F_LOW_PERFUSION = RESULT_FLAGS["LOW_PERFUSION"]
F_NO_PULSE = RESULT_FLAGS["NO_PULSE"]
F_UNSTABLE = RESULT_FLAGS["UNSTABLE"]
F_FAULT = RESULT_FLAGS["FAULT"]


def flag_names(flags: int) -> list[str]:
    """Names of the result flags set in `flags`, in bit order."""
    return [name for name, bit in RESULT_FLAGS.items() if flags & bit]
