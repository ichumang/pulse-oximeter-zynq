"""Host-side decoder for the UART telemetry frames (firmware/include/poxi_proto.h)."""

from __future__ import annotations

from dataclasses import dataclass 

SOF = 0xA5
TYPE_RAW = 0x01
TYPE_RESULT = 0x02
PAYLOAD_LEN = {TYPE_RAW: 9, TYPE_RESULT: 12}
OVERHEAD = 7


def crc16(data: bytes) -> int:
    """CRC-16/CCITT-FALSE."""
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def _u16(b: bytes, i: int) -> int:
    return b[i] | (b[i + 1] << 8)


@dataclass(frozen=True)
class RawFrame:
    seq: int
    red: int
    ir: int
    dark_red: int
    dark_ir: int
    flags: int


@dataclass(frozen=True)
class ResultFrame:
    seq: int
    hr_bpm: float
    spo2_pct: float
    pi_pct: float
    ratio: float
    flags: int
    beats: int


Frame = RawFrame | ResultFrame


class Decoder:
    """Byte-stream decoder with resynchronisation.

    Counters: frames (accepted), rejected (candidate frames with a bad length
    or CRC), skipped (bytes discarded while searching for SOF), seq_gaps
    (frames missing according to the sequence number).
    """

    def __init__(self) -> None:
        self.buf = bytearray()
        self.frames = 0
        self.rejected = 0
        self.skipped = 0
        self.seq_gaps = 0
        self._last_seq: int | None = None

    def feed(self, data: bytes) -> list[Frame]:
        out: list[Frame] = []
        self.buf += data
        while True:
            i = self.buf.find(SOF)
            if i < 0:
                self.skipped += len(self.buf)
                self.buf.clear()
                break
            if i > 0:
                self.skipped += i
                del self.buf[:i]
            if len(self.buf) < 5:
                break
            ftype, length = self.buf[1], self.buf[4]
            if PAYLOAD_LEN.get(ftype) != length:
                self.rejected += 1
                del self.buf[0]
                continue
            total = OVERHEAD + length
            if len(self.buf) < total:
                break
            body = bytes(self.buf[1 : 5 + length])
            rx_crc = (self.buf[5 + length] << 8) | self.buf[6 + length]
            if crc16(body) != rx_crc:
                self.rejected += 1
                del self.buf[0]
                continue
            frame = self._parse(ftype, bytes(self.buf[:total]))
            del self.buf[:total]
            self._check_seq(frame.seq)
            self.frames += 1
            out.append(frame)
        return out

    def _check_seq(self, seq: int) -> None:
        if self._last_seq is not None:
            expected = (self._last_seq + 1) & 0xFFFF
            if seq != expected:
                self.seq_gaps += (seq - expected) & 0xFFFF
        self._last_seq = seq

    @staticmethod
    def _parse(ftype: int, f: bytes) -> Frame:
        seq = _u16(f, 2)
        p = 5
        if ftype == TYPE_RAW:
            return RawFrame(seq, _u16(f, p), _u16(f, p + 2), _u16(f, p + 4), _u16(f, p + 6), f[p + 8])
        return ResultFrame(
            seq,
            _u16(f, p) / 10.0,
            _u16(f, p + 2) / 10.0,
            _u16(f, p + 4) / 100.0,
            _u16(f, p + 6) / 1000.0,
            _u16(f, p + 8),
            _u16(f, p + 10),
        )
