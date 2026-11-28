"""Host monitor: read device telemetry from a serial port.

    python -m poxi.host --port /dev/ttyUSB0 [--baud 115200] [--seconds 60] [--csv raw.csv]

Display rule (risk control): HR and SpO2 are printed only for frames with
the VALID flag. Every other frame prints '---' and the reason flags, so a 
blocked reading can never be mistaken for a measurement.
"""

from __future__ import annotations

import argparse
import csv
import sys
import time
from typing import TextIO

from .api import F_VALID, flag_names
from .proto import Decoder, RawFrame, ResultFrame


def format_result(f: ResultFrame) -> str:
    if f.flags & F_VALID:
        return f"HR {f.hr_bpm:5.1f} bpm  SpO2 {f.spo2_pct:5.1f} %  PI {f.pi_pct:4.2f} %"
    reasons = ",".join(flag_names(f.flags)) or "NO_DATA"
    return f"HR   --- bpm  SpO2   --- %  ({reasons})"


def monitor(port: str, baud: int = 115200, seconds: float | None = None,
            csv_path: str | None = None, out: TextIO = sys.stdout) -> Decoder:
    import serial  # pyserial, imported here so the decoder works without it

    dec = Decoder()
    writer = None
    fh = open(csv_path, "w", newline="") if csv_path else None
    if fh:
        writer = csv.writer(fh)
        writer.writerow(["seq", "red", "ir", "dark_red", "dark_ir", "flags"])
    t_end = None if seconds is None else time.monotonic() + seconds
    try:
        with serial.serial_for_url(port, baudrate=baud, timeout=0.05) as ser:
            while t_end is None or time.monotonic() < t_end:
                for f in dec.feed(ser.read(512)):
                    if isinstance(f, ResultFrame):
                        print(format_result(f), file=out, flush=True)
                    elif writer and isinstance(f, RawFrame):
                        writer.writerow([f.seq, f.red, f.ir, f.dark_red, f.dark_ir, f.flags])
    finally:
        if fh:
            fh.close()
    print(f"frames {dec.frames}, rejected {dec.rejected}, skipped bytes {dec.skipped}, "
          f"lost (seq gaps) {dec.seq_gaps}", file=out)
    return dec


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", required=True, help="serial port, e.g. /dev/ttyUSB0 or COM4")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--seconds", type=float, default=None, help="stop after this time")
    ap.add_argument("--csv", default=None, help="write RAW frames to this CSV file")
    args = ap.parse_args(argv)
    monitor(args.port, args.baud, args.seconds, args.csv)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
