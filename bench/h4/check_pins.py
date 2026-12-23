"""Fail unless the installed ESP32 core is exactly the one the H4 patch was made and tested for.

The patch replaces one object of the core's prebuilt Bluetooth library with a copy built from source. That is
only sound while the library, its headers and the source all come from the same revision. This script is the
gate: any difference stops the build, and a person reviews before any pin here is changed (see README.md).

    python3 check_pins.py <arduino15 directory> <clean esp-nimble checkout> [--report]

With --report it prints what it finds and never fails (used once at the top of the build, for the record).
"""
import hashlib
import subprocess
import sys
from pathlib import Path

CORE = "4.0.0"                                        # arduino-esp32
LIBS = "idf-release_v6.1-051e4c4e-v2"                 # its prebuilt libraries (ESP-IDF v6.1.1, commit 051e4c4)
NIMBLE = "544bb668add673bc8ab66877773cfa86067df1ea"   # the esp-nimble revision that ESP-IDF commit pins
LIBBT_SHA256 = ""                                     # the prebuilt Bluetooth library for the ESP32-S3


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    report = "--report" in sys.argv
    home, nimble = Path(sys.argv[1]), Path(sys.argv[2])
    bad = []

    def need(ok, text):
        print(("ok    " if ok else "WRONG ") + text)
        if not ok:
            bad.append(text)

    cores = sorted(p.name for p in (home / "packages/esp32/hardware/esp32").iterdir() if p.is_dir())
    need(cores == [CORE], f"ESP32 core installed: {cores} (expected only {CORE})")

    libs_root = home / "packages/esp32/tools/esp32-arduino-libs"
    libs = sorted(p.name for p in libs_root.iterdir() if p.is_dir()) if libs_root.is_dir() else []
    need(libs == [LIBS], f"prebuilt libraries installed: {libs} (expected only {LIBS})")

    head = subprocess.check_output(["git", "-C", str(nimble), "rev-parse", "HEAD"], text=True).strip()
    dirty = subprocess.check_output(["git", "-C", str(nimble), "status", "--porcelain", "--untracked-files=all"], text=True).strip()
    need(head == NIMBLE and not dirty, f"esp-nimble checkout: {head[:12]}{' with local changes' if dirty else ''} (expected clean {NIMBLE[:12]})")

    found = sorted(libs_root.glob("*/esp32s3/lib/libbt.a")) if libs_root.is_dir() else []
    if len(found) == 1:
        got = sha(found[0])
        need(got == LIBBT_SHA256, f"prebuilt Bluetooth library for the ESP32-S3: SHA-256 {got}" + ("" if got == LIBBT_SHA256 else f" (expected {LIBBT_SHA256 or 'a value: none is pinned yet'})"))
    else:
        need(False, f"prebuilt Bluetooth library for the ESP32-S3: found {len(found)} files named libbt.a, expected one")

    # The headers the core ships for the stack must be the ones in the source revision, byte for byte: that is
    # the evidence that the prebuilt library was built from that revision, and that the copy of ble_sm.c built
    # here sees the same public structures as the rest of the library.
    shipped = sorted(p for p in libs_root.glob("*/esp32s3/include/**/nimble/host/include/host") if p.is_dir()) if libs_root.is_dir() else []
    if len(shipped) != 1:
        need(False, f"the core's copy of the stack's public headers: found {len(shipped)} directories, expected one")
    else:
        src = nimble / "nimble/host/include/host"
        names = sorted(p.name for p in shipped[0].glob("*.h"))
        differ = [n for n in names if not (src / n).is_file() or sha(src / n) != sha(shipped[0] / n)]
        need(bool(names) and not differ, f"the core's {len(names)} public stack headers match the source revision" + (f"; these do not: {differ}" if differ else ""))

    if report:
        print("(report only)")
        return
    if bad:
        sys.exit("\nThe core is not the one this patch was made for. Do not change a pin to make this pass: read bench/h4/README.md, 'When the core changes'.")
    print("\nAll pins hold.")


if __name__ == "__main__":
    main()
