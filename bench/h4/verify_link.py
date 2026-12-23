"""Check the ESP32-S3 build artifacts, without opening a serial port."""
from pathlib import Path
import hashlib
import re
import subprocess
import sys

build = Path(sys.argv[1])
nm = sys.argv[2]
link = (build / "ble_bench.ino.map").read_text()
if "libbt.a(ble_sm.c.obj)" in link or "libbt.a(ble_sm_sc.c.obj)" not in link:
    sys.exit("Unexpected NimBLE archive members")
if not re.search(r"\.text\.companion_h4_accept\s+0x[0-9a-f]+\s+0x[0-9a-f]+\s+[^\n]*/sketch/ble_sm\.c\.o\b", link):
    sys.exit("No H4 guard in the sketch's pairing object")
elf = build / "ble_bench.ino.elf"
symbols = subprocess.check_output([nm, str(elf)], text=True)
for name in ("companion_h4_accept", "ble_sm_pair_cfg", "ble_sm_pair_req_rx", "ble_sm_pair_rsp_rx"):
    if len(re.findall(rf"^[0-9a-f]+ [tT] {name}$", symbols, re.M)) != 1:
        sys.exit(f"Expected one linked definition of {name}")
print("H4 link verified. Application SHA-256", hashlib.sha256(elf.with_suffix(".bin").read_bytes()).hexdigest())
