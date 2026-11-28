"""Host monitor: display rule and the serial path through a pseudo-terminal.

The pty test feeds a telemetry byte stream into one end of a Linux pseudo-
terminal and reads it with pyserial from the other end, i.e. the same code
path the monitor uses with a USB-UART adapter. Here the frames come from the
firmware's telemetry encoder; the core repository runs the same path with
the stream of the complete firmware in the loop. A real device is only used
with `pytest --hw-port /dev/ttyUSB0` (marker 'hw'). 
"""

import io
import os
import sys
import threading
import time

import pytest

from poxi.api import F_NO_PULSE, F_PROBE_OFF, F_VALID, F_WARMUP
from poxi.host import format_result, monitor
from poxi.proto import ResultFrame


def device_stream(enc, seconds: int, valid_from_s: int, corrupt_frame: int | None = None) -> bytes:
    """Frame sequence as the firmware sends it (firmware/port/zynq/main_zynq.c):
    one RAW frame per 125 Hz sample, a RESULT frame after every 125th sample,
    one sequence counter for both. Optionally one frame with a flipped bit."""
    frames, seq = [], 0
    for k in range(seconds * 125):
        frames.append(enc.frame_raw(seq, (k, 2000 + k % 50, 2100, 300, 310, 0)))
        seq += 1
        if k % 125 == 124:
            sec = (k + 1) // 125
            flags = F_VALID if sec >= valid_from_s else F_WARMUP
            frames.append(enc.frame_result(seq, 72.0, 97.0, 2.0, 0.52, flags, sec))
            seq += 1
    if corrupt_frame is not None:
        f = bytearray(frames[corrupt_frame])
        f[6] ^= 0x10
        frames[corrupt_frame] = bytes(f)
    return b"".join(frames)


def through_pty(stream: bytes, seconds: float, csv_path: str):
    master, slave = os.openpty()

    def writer():
        time.sleep(0.2)
        for i in range(0, len(stream), 256):
            os.write(master, stream[i:i + 256])
            time.sleep(0.002)

    th = threading.Thread(target=writer)
    th.start()
    out = io.StringIO()
    dec = monitor(os.ttyname(slave), seconds=seconds, csv_path=csv_path, out=out)
    th.join()
    os.close(master)
    os.close(slave)
    return dec, out.getvalue().splitlines()


@pytest.mark.req("SWR-10", "SWR-12")
def test_display_shows_no_value_unless_valid():
    blocked = ResultFrame(1, 72.0, 97.0, 2.0, 0.52, F_PROBE_OFF | F_NO_PULSE, 10)
    shown = ResultFrame(2, 72.0, 97.0, 2.0, 0.52, F_VALID, 11)
    assert "---" in format_result(blocked) and "97" not in format_result(blocked)
    assert "PROBE_OFF" in format_result(blocked)
    assert "SpO2  97.0 %" in format_result(shown)


@pytest.mark.req("SWR-10", "SWR-16")
@pytest.mark.skipif(not sys.platform.startswith("linux"), reason="needs a Linux pty")
def test_serial_path_over_pty(enc, tmp_path):
    dec, lines = through_pty(device_stream(enc, 10, valid_from_s=6), 2.5, str(tmp_path / "raw.csv"))
    hr = [line for line in lines if line.startswith("HR")]
    assert dec.rejected == 0 and dec.seq_gaps == 0 and dec.skipped == 0
    assert len(hr) == 10
    assert all("---" in line and "WARMUP" in line for line in hr[:5])
    assert all("SpO2  97.0 %" in line for line in hr[5:])
    rows = (tmp_path / "raw.csv").read_text().splitlines()
    assert len(rows) == 1 + 1250


@pytest.mark.req("SWR-16")
@pytest.mark.skipif(not sys.platform.startswith("linux"), reason="needs a Linux pty")
def test_serial_path_drops_corrupted_frame(enc, tmp_path):
    dec, lines = through_pty(device_stream(enc, 4, valid_from_s=0, corrupt_frame=200),
                             1.5, str(tmp_path / "raw.csv"))
    assert dec.rejected >= 1 and dec.seq_gaps == 1
    assert lines[-1].startswith(f"frames {dec.frames}, rejected {dec.rejected}")
    assert lines[-1].endswith("lost (seq gaps) 1")
    assert len((tmp_path / "raw.csv").read_text().splitlines()) == 1 + 500 - 1


@pytest.mark.hw
def test_real_device(request):
    port = request.config.getoption("--hw-port", default=None)
    if not port:
        pytest.skip("no --hw-port given")
    dec = monitor(port, seconds=30)
    assert dec.frames > 0 and dec.rejected == 0
