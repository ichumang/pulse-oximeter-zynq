"""ctypes binding of the firmware's telemetry encoder (poxi_proto.c via
firmware/host/proto_shim.c), so the host decoder is tested against the
firmware's own code. Build: `make proto-lib`.""" 

from __future__ import annotations

import ctypes as C
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_LIB = ROOT / "build" / "libpoxi_proto.so"

_U32x6 = C.c_uint32 * 6
_U32x2 = C.c_uint32 * 2
_Dx4 = C.c_double * 4


class Encoder:
    def __init__(self, lib: str | os.PathLike | None = None):
        path = Path(lib or os.environ.get("POXI_PROTO_LIB", DEFAULT_LIB))
        if not path.exists():
            raise FileNotFoundError(f"{path} not found - run `make proto-lib`")
        L = self.lib = C.CDLL(str(path))
        p_u8, sz, u32 = C.POINTER(C.c_uint8), C.c_size_t, C.c_uint32
        L.ps_frame_raw.argtypes = [p_u8, sz, u32, C.POINTER(u32)]
        L.ps_frame_raw.restype = sz
        L.ps_frame_result.argtypes = [p_u8, sz, u32, C.POINTER(C.c_double), C.POINTER(u32)]
        L.ps_frame_result.restype = sz
        L.ps_crc16.argtypes = [p_u8, sz]
        L.ps_crc16.restype = u32

    def frame_raw(self, seq: int, sample: tuple[int, ...], cap: int = 32) -> bytes:
        """sample: seq, red, ir, dark_red, dark_ir, flags (acq_sample_t)."""
        buf = (C.c_uint8 * max(cap, 1))()
        n = self.lib.ps_frame_raw(buf, cap, seq, _U32x6(*sample))
        return bytes(buf[:n])

    def frame_result(self, seq: int, hr_bpm: float, spo2_pct: float, pi_pct: float,
                     ratio: float, flags: int, beats: int, cap: int = 32) -> bytes:
        buf = (C.c_uint8 * max(cap, 1))()
        n = self.lib.ps_frame_result(buf, cap, seq, _Dx4(hr_bpm, spo2_pct, pi_pct, ratio),
                                     _U32x2(flags, beats))
        return bytes(buf[:n])

    def crc16(self, data: bytes) -> int:
        arr = (C.c_uint8 * max(1, len(data))).from_buffer_copy(data or b"\0")
        return self.lib.ps_crc16(arr, len(data))
