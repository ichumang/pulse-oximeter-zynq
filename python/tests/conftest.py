"""Shared fixtures and the requirement markers used for traceability. 

Each test is tagged with @pytest.mark.req("SWR-xx", ...). After the run, the
mapping test -> requirements -> outcome is written to build/py_trace.json and
merged with the C and VHDL logs by tools/trace.py.
"""

from __future__ import annotations

import json
import os
import sys
from pathlib import Path

import pytest
from hypothesis import settings

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "python"))

# same examples on every run, so that results and coverage are reproducible
settings.register_profile("repro", derandomize=True, database=None)
settings.load_profile("repro")

_TRACE: list[dict] = []


def pytest_addoption(parser):
    parser.addoption("--hw-port", default=None, help="serial port of a real device")


def pytest_configure(config):
    config.addinivalue_line("markers", "req(*ids): requirement IDs verified by this test")
    config.addinivalue_line("markers", "hw: needs a real device on a serial port")


@pytest.hookimpl(hookwrapper=True)
def pytest_runtest_makereport(item, call):
    outcome = yield
    rep = outcome.get_result()
    if rep.when == "call" or (rep.when == "setup" and rep.outcome != "passed"):
        ids = [a for m in item.iter_markers("req") for a in m.args]
        _TRACE.append({"test": item.nodeid, "reqs": ids, "outcome": rep.outcome})


def pytest_sessionfinish(session, exitstatus):
    out = Path(os.environ.get("POXI_TRACE", ROOT / "build" / "py_trace.json"))
    out.parent.mkdir(exist_ok=True)
    out.write_text(json.dumps(_TRACE, indent=1))


@pytest.fixture(scope="session")
def enc():
    """The firmware's telemetry encoder (poxi_proto.c), see poxi/proto_c.py."""
    from poxi.proto_c import Encoder
    return Encoder()
