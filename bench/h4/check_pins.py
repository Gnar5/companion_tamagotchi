"""Fail unless the installed ESP32 core is exactly the one the H4 patch was made and tested for.

The patch replaces one object of the core's prebuilt Bluetooth library with a copy built from source. That is
only sound while the library, its headers and the source all come from the same revision. This script is the
gate: any difference stops the build, and a person reviews before any pin here is changed (see README.md).

    python3 check_pins.py <arduino15 directory> <clean esp-nimble checkout> [--report] [--build <build directory>]

With --report it prints what it finds and never fails. With --build it also checks, after a compile, that
every source file the compiler was given and the Bluetooth library the linker used came from that pinned
installation (or from the build itself), so that nothing in a sketchbook or a cache stood in for them.

What this does NOT establish: that every byte the compiler read was reviewed. It pins the whole core and
library trees by digest, the toolchain's version directory, and the files compiled; it does not pin the
arduino-cli program or the toolchain's own contents. Those are release requirements (README.md).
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
# Every file of the core and of its ESP32-S3 library package, as one digest each (see tree()). The values were
# computed from the two archives Espressif publishes for 4.0.0, each first checked against its published
# SHA-256 (esp32-core-4.0.0.zip 94529fbc..., esp32s3-libs-4.0.0.zip a7b8bc58...).
CORE_TREE = "5188e1bc36eaf52ba6f7dcce002a298589c3b0e079b362d9551e61201893dae8"
LIBS_TREE = "02d5c2351794e4a4cb179ef8da90cd8a81e75ffa2d89624d96fbb321c9f55588"
SDKCONFIG_H = "de757f94f748df940a3f25bcdb635114cb5216cdaeaac7a5f3741904ea9203bc"   # qio_opi/include/sdkconfig.h: the board's memory option
TOOLCHAIN = ("esp-x32", "2512")                       # the compiler package and its version directory


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def tree(root, skip=()):
    """One digest for a directory: every regular file's path and SHA-256, in path order."""
    digest, count = hashlib.sha256(), 0
    for p in sorted(q for q in root.rglob("*") if q.is_file() and not q.is_symlink()):
        rel = p.relative_to(root).as_posix()
        if rel in skip:
            continue
        digest.update(rel.encode() + b"\0" + sha(p).encode() + b"\n")
        count += 1
    return digest.hexdigest(), count


def inside(path, roots):
    path = Path(path).resolve()
    return any(path == r or r in path.parents for r in roots)


def main():
    report = "--report" in sys.argv
    build = Path(sys.argv[sys.argv.index("--build") + 1]) if "--build" in sys.argv else None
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

    core_dir = home / "packages/esp32/hardware/esp32" / CORE
    got, count = tree(core_dir, skip=("installed.json",)) if core_dir.is_dir() else ("no such directory", 0)   # (installed.json is written by arduino-cli)
    need(got == CORE_TREE, f"every file of the core ({count} files): digest {got}" + ("" if got == CORE_TREE else f" (expected {CORE_TREE})"))
    got, count = tree(here) if here.is_dir() else ("no such directory", 0)
    need(got == LIBS_TREE, f"every file of the library package ({count} files): digest {got}" + ("" if got == LIBS_TREE else f" (expected {LIBS_TREE})"))
    cfg = here / "qio_opi/include/sdkconfig.h"
    got = sha(cfg) if cfg.is_file() else "no such file"
    need(got == SDKCONFIG_H, f"the board configuration the build selects (qio_opi sdkconfig.h): SHA-256 {got[:16]}..." + ("" if got == SDKCONFIG_H else f" (expected {SDKCONFIG_H})"))
    tool_root = home / "packages/esp32/tools" / TOOLCHAIN[0]
    tools = sorted(p.name for p in tool_root.iterdir() if p.is_dir()) if tool_root.is_dir() else []
    need(tools == [TOOLCHAIN[1]], f"compiler package {TOOLCHAIN[0]}: {tools} (expected only {TOOLCHAIN[1]})")

    if build is not None:
        import json
        allowed = [core_dir.resolve(), here.resolve(), build.resolve(), nimble.resolve()]
        commands = build / "compile_commands.json"
        entries = json.loads(commands.read_text()) if commands.is_file() else []
        files = [Path(e.get("directory", ".")) / e["file"] if not Path(e["file"]).is_absolute() else Path(e["file"]) for e in entries]
        strays = sorted({str(f) for f in files if not inside(f, allowed)})
        ble = [f for f in files if "/libraries/BLE/" in f.as_posix()]
        need(bool(files) and not strays, f"the {len(files)} source files compiled all come from the pinned core, its libraries, the stack checkout or the build itself" + (f"; NOT these: {strays[:5]}" if strays else ""))
        need(bool(ble) and all(inside(f, [core_dir.resolve()]) or inside(f, [build.resolve()]) for f in ble), f"the Bluetooth library's {len(ble)} source files are the core's own")
        map_file = next(iter(sorted(build.glob("*.ino.map"))), None)
        text = map_file.read_text(errors="replace") if map_file else ""
        import re
        archives = sorted(set(re.findall(r"(/[^\s()]*/libbt\.a)\(", text)))
        need(archives == [str((here / "lib/libbt.a").resolve())] or archives == [str(here / "lib/libbt.a")], f"the Bluetooth library the linker used: {archives} (expected only the pinned package's)")

    if report:
        print("(report only)")
        return
    if bad:
        sys.exit("\nThe core is not the one this patch was made for. Do not change a pin to make this pass: read bench/h4/README.md, 'When the core changes'.")
    print("\nAll pins hold.")


if __name__ == "__main__":
    main()
