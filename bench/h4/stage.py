"""Generate an isolated, visibly labelled Bench sketch. Never edit either input."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
NIMBLE = "544bb668add673bc8ab66877773cfa86067df1ea"
SM = "6f00074f6b4225cc21833f3340e82582629aed185647f49400947bdf76bf5eef"
SC = "e22428314f2fe5614ebc0b6c97f34bec93f8b041b4f55815c5328496820b0dad"
INO = "6587a8c36ab737a3f037b25139479a15deb0977ab73c76ca51032e0db3019797"


def pinned(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected source {path}. Review before updating pins.")
    return data.decode()


def replace(text, old, new, count=1):
    if text.count(old) != count:
        raise ValueError(f"Unexpected occurrence count for {old!r}")
    return text.replace(old, new)


def transform(source):
    signature = "ble_sm_pair_cfg(struct ble_sm_proc *proc)"
    checked = "ble_sm_pair_cfg(struct ble_sm_proc *proc, struct ble_sm_result *res)"
    source = replace(source, "static void " + signature + ";", "static bool " + checked + ";")
    source = replace(source, "static void\n" + signature,
                     '#include "companion_h4.h"\n\nstatic bool\n' + checked)
    source = replace(source, """    rc = ble_sm_io_action(proc, &ioact);
    BLE_HS_DBG_ASSERT_EVAL(rc == 0);
}

static void
ble_sm_pair_base_fill""", """    ioact = BLE_SM_IOACT_NONE;
    rc = ble_sm_io_action(proc, &ioact);
    return companion_h4_accept(proc, rc, ioact, res);
}

static void
ble_sm_pair_base_fill""")
    # Both handlers hold the host lock here. On rejection skip repeat-pairing
    # callbacks, response generation and the transition to the next state.
    return replace(source, "            ble_sm_pair_cfg(proc);", """            if (!ble_sm_pair_cfg(proc, res)) {
                ble_hs_unlock();
                return;
            }""", 2)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("nimble", type=Path)
    parser.add_argument("sketch", type=Path)
    parser.add_argument("output", type=Path, help="new directory")
    args = parser.parse_args()
    git = ["git", "-C", str(args.nimble)]
    if (subprocess.check_output(git + ["rev-parse", "HEAD"], text=True).strip() != NIMBLE
            or subprocess.check_output(git + ["status", "--porcelain", "--untracked-files=all"])):
        raise ValueError(f"Use a clean esp-nimble checkout at {NIMBLE}")
    src = args.nimble / "nimble/host/src"
    pinned(src / "ble_sm_sc.c", SC)
    patched = transform(pinned(src / "ble_sm.c", SM))
    ino = replace(pinned(args.sketch, INO), '"bench 3.6"', '"bench 3.6 + H4-dev1"')
    args.output.mkdir(parents=True, exist_ok=False)
    dest = args.output / "ble_bench"
    dest.mkdir()
    (dest / "ble_sm.c").write_text(patched)
    (dest / "ble_bench.ino").write_text(ino)
    shutil.copyfile(HERE / "companion_h4.h", dest / "companion_h4.h")


if __name__ == "__main__":
    main()
