"""Telemetry framing: the firmware's C encoder against the host decoder,
including fuzzing. The encoder is poxi_proto.c, loaded through
firmware/host/proto_shim.c (build/libpoxi_proto.so).""" 

import pytest
from hypothesis import given, settings
from hypothesis import strategies as st

from poxi.proto import Decoder, RawFrame, ResultFrame, crc16

samples = st.tuples(st.integers(0, 2**32 - 1), *[st.integers(0, 4095)] * 4, st.integers(0, 7))


@pytest.mark.req("SWR-16")
def test_crc_c_and_python_agree(enc):
    assert crc16(b"123456789") == 0x29B1
    for data in (b"", b"\x00", b"\xa5\x01\x02", bytes(range(256))):
        assert enc.crc16(data) == crc16(data)


@pytest.mark.req("SWR-16")
@given(st.lists(samples, min_size=1, max_size=40))
@settings(max_examples=200, deadline=None)
def test_roundtrip(enc, batch):
    stream = b"".join(enc.frame_raw(i, s) for i, s in enumerate(batch))
    frames = Decoder().feed(stream)
    assert [(f.red, f.ir, f.dark_red, f.dark_ir, f.flags) for f in frames] == \
           [tuple(s[1:]) for s in batch]


@pytest.mark.req("SWR-16")
@given(st.lists(samples, min_size=5, max_size=30), st.data())
@settings(max_examples=200, deadline=None)
def test_corruption_is_never_accepted(enc, batch, data):
    """Flip one byte anywhere: the decoder must not deliver a wrong frame."""
    frames = [enc.frame_raw(i, s) for i, s in enumerate(batch)]
    stream = bytearray(b"".join(frames))
    pos = data.draw(st.integers(0, len(stream) - 1))
    stream[pos] ^= data.draw(st.integers(1, 255))
    dec = Decoder()
    got = dec.feed(bytes(stream))
    truth = {(i & 0xFFFF): tuple(s[1:]) for i, s in enumerate(batch)}
    for f in got:
        assert isinstance(f, RawFrame)
        assert truth[f.seq] == (f.red, f.ir, f.dark_red, f.dark_ir, f.flags)
    assert len(got) == len(batch) - 1          # exactly the damaged frame is dropped


@pytest.mark.req("SWR-16")
def test_lost_frames_are_counted(enc):
    s = (0, 1, 2, 3, 4, 0)
    stream = enc.frame_raw(10, s) + enc.frame_raw(11, s) + enc.frame_raw(15, s)
    dec = Decoder()
    assert len(dec.feed(stream)) == 3
    assert dec.seq_gaps == 3


@pytest.mark.req("SWR-16")
def test_split_delivery(enc):
    """Frames arriving byte by byte decode the same as in one block."""
    s = (0, 1000, 2000, 30, 40, 1)
    stream = enc.frame_raw(1, s) + enc.frame_raw(2, s)
    dec = Decoder()
    out = []
    for b in stream:
        out += dec.feed(bytes([b]))
    assert len(out) == 2 and dec.rejected == 0


@pytest.mark.req("SWR-16")
def test_result_frame_fields(enc):
    """Scaling, rounding and clamping of the RESULT payload (all u16)."""
    f = Decoder().feed(enc.frame_result(3, 72.34, 97.06, 2.346, 0.5126, 0x29, 17))[0]
    assert isinstance(f, ResultFrame) and f.seq == 3
    assert (f.hr_bpm, f.spo2_pct, f.pi_pct, f.ratio, f.flags, f.beats) == (72.3, 97.1, 2.35, 0.513, 0x29, 17)
    f = Decoder().feed(enc.frame_result(4, float("nan"), -5.0, 1e9, 70.0, 0x1_0001, 70000))[0]
    assert (f.hr_bpm, f.spo2_pct, f.pi_pct, f.ratio) == (0.0, 0.0, 655.35, 65.535)
    assert (f.flags, f.beats) == (0x0001, 0xFFFF)


@pytest.mark.req("SWR-16")
def test_encoder_refuses_small_buffer(enc):
    s = (0, 1, 2, 3, 4, 0)
    assert len(enc.frame_raw(0, s, cap=16)) == 16
    assert enc.frame_raw(0, s, cap=15) == b""
    assert len(enc.frame_result(0, 1, 1, 1, 1, 1, 1, cap=19)) == 19
    assert enc.frame_result(0, 1, 1, 1, 1, 1, 1, cap=18) == b""
