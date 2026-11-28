"""Mutation check for the SPI testbench. 

Applies small faults to spi_master.vhd and verifies that tb_spi_master
fails for each of them. A testbench that passes a broken design is useless.
"""

from __future__ import annotations

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
RTL = ROOT / "hw" / "rtl" / "spi_master.vhd"
SIM = [ROOT / "hw" / "sim" / "spi_slave_model.vhd", ROOT / "hw" / "sim" / "tb_spi_master.vhd"]

MUTANTS = {
    "CPHA=0 samples on the trailing edge":
        ("              if cpha_l = '0' then\n                if v_leading then",
         "              if cpha_l = '0' then\n                if not v_leading then"),
    "one SCLK edge missing":
        ("              if edges = 1 then", "              if edges = 2 then"),
    "no hold time before CS rises":
        ("            if v_tick then\n              cs_r  <= '1';",
         "            if true then\n              cs_r  <= '1';"),
    "CPHA=1 drives the wrong bit":
        ("                  mosi_r <= tx_l(bit_idx);", "                  mosi_r <= tx_l(0);"),
    "first bit not presented for CPHA=0":
        ("                mosi_r <= tx_data(v_len - 1);   -- first bit valid before edge 1",
         "                mosi_r <= '0';"),
}


def run_tb(rtl_text: str) -> bool:
    ghdl = shutil.which("ghdl")
    if ghdl is None:
        raise SystemExit("ghdl not found")
    with tempfile.TemporaryDirectory() as d:
        src = Path(d) / "spi_master.vhd"
        src.write_text(rtl_text)
        cmd = [ghdl, "-a", "--std=08", f"--workdir={d}", str(src), *map(str, SIM)]
        subprocess.run(cmd, check=True, capture_output=True)
        run = subprocess.run([ghdl, "-r", "--std=08", f"--workdir={d}", "tb_spi_master"],
                             capture_output=True, cwd=d)
        return run.returncode == 0


def main() -> int:
    original = RTL.read_text()
    if not run_tb(original):
        print("FAIL MUT-00 [SWR-04]: unmodified design does not pass")
        return 1
    killed = 0
    for name, (old, new) in MUTANTS.items():
        if old not in original:
            print(f"FAIL MUT [SWR-04]: mutation anchor not found: {name}")
            return 1
        passed = run_tb(original.replace(old, new, 1))
        killed += not passed
        print(f"{'PASS' if not passed else 'FAIL'} MUT [SWR-04]: mutant '{name}' "
              f"{'detected' if not passed else 'NOT detected'}")
    print(f"mutation check: {killed}/{len(MUTANTS)} mutants detected")
    return 0 if killed == len(MUTANTS) else 1


if __name__ == "__main__":
    sys.exit(main())
