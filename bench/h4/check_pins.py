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
LIBS_TOOL, LIBS = "esp32s3-libs", "4.0.0"             # its prebuilt libraries for the ESP32-S3
IDF = "esp-idf: v6.1.1 051e4c4eb20"                   # the line in that package's versions.txt: what it was built from
NIMBLE = "544bb668add673bc8ab66877773cfa86067df1ea"   # the esp-nimble revision that ESP-IDF commit pins
LIBBT_SHA256 = "0a48a90f6cc69baa72f623ba77031a13a0df79c50e1268e7dedeb061179744ab"   # the prebuilt Bluetooth library
HEADERS = 27                                          # public stack headers the package ships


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

    libs_root = home / "packages/esp32/tools" / LIBS_TOOL
    libs = sorted(p.name for p in libs_root.iterdir() if p.is_dir()) if libs_root.is_dir() else []
    need(libs == [LIBS], f"prebuilt libraries installed ({LIBS_TOOL}): {libs} (expected only {LIBS})")
    here = libs_root / LIBS

    versions = (here / "versions.txt").read_text().splitlines() if (here / "versions.txt").is_file() else []
    built = [line for line in versions if line.startswith(("esp-idf:", "lib-builder:", "arduino:"))]
    need(IDF in versions, f"what the libraries were built from: {built} (expected the line '{IDF}')")

    head = subprocess.check_output(["git", "-C", str(nimble), "rev-parse", "HEAD"], text=True).strip()
    dirty = subprocess.check_output(["git", "-C", str(nimble), "status", "--porcelain", "--untracked-files=all"], text=True).strip()
    need(head == NIMBLE and not dirty, f"esp-nimble checkout: {head[:12]}{' with local changes' if dirty else ''} (expected clean {NIMBLE[:12]})")

    bt = here / "lib/libbt.a"
    got = sha(bt) if bt.is_file() else "no such file"
    need(got == LIBBT_SHA256, f"prebuilt Bluetooth library: SHA-256 {got}" + ("" if got == LIBBT_SHA256 else f" (expected {LIBBT_SHA256})"))

    # The headers the core ships for the stack must be the ones in the source revision, byte for byte: that is
    # the evidence that the prebuilt library was built from that revision, and that the copy of ble_sm.c built
    # here sees the same public structures as the rest of the library.
    shipped = here / "include/bt/host/nimble/nimble/nimble/host/include/host"
    src = nimble / "nimble/host/include/host"
    names = sorted(p.name for p in shipped.glob("*.h")) if shipped.is_dir() else []
    differ = [n for n in names if not (src / n).is_file() or sha(src / n) != sha(shipped / n)]
    need(len(names) == HEADERS and not differ, f"the core's public stack headers: {len(names)} found (expected {HEADERS}), {len(differ)} differ from the source revision" + (f": {differ}" if differ else ""))

    if report:
        print("(report only)")
        return
    if bad:
        sys.exit("\nThe core is not the one this patch was made for. Do not change a pin to make this pass: read bench/h4/README.md, 'When the core changes'.")
    print("\nAll pins hold.")


if __name__ == "__main__":
    main()
