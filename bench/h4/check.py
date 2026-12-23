"""Native tests of the actual vendor selector and staged pairing configuration."""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from stage import HERE, SC, SM, pinned, transform


def function(text, signature):
    start = text.index("\n" + signature) + 1
    return text[start:text.index("\n}", start) + 2]


def harness(root):
    host = root / "nimble/host"
    src = host / "src"
    sm = transform(pinned(src / "ble_sm.c", SM))
    sc = pinned(src / "ble_sm_sc.c", SC)
    private = pinned(src / "ble_sm_priv.h", "fcbfab984cc88301ac47a41ca82e93006b6ef00bc8266e2e3f16d95df52df1ff")
    public = pinned(host / "include/host/ble_sm.h", "74dc37da284abe97570ab6e8dc43f8ee50c4e803d03ef23684e126839149cfda")
    defines = re.findall(
        r"^#define BLE_SM_(?:PROC_F_|KE_F_|PAIR_|IO_CAP_|IOACT_|ERR_)\w+[ \t]+(?:0x[\da-fA-F]+|\d+)\b",
        private + "\n" + public, re.M,
    )
    return "\n".join([
        "#include <stdint.h>\n#include <stdbool.h>\n#include <assert.h>\n#include <stdio.h>",
        *defines,
        function(private, "struct ble_sm_pair_cmd {") + ";",
        (HERE / "model.h").read_text(),
        sc[sc.index("#define IOACT_NONE"):sc.index("#if MYNEWT_VAL(BLE_STATIC_TO_DYNAMIC)", sc.index("#define IOACT_NONE"))],
        function(sc, "int\nble_sm_sc_io_action("),
        function(sm, "static void\nble_sm_key_dist("),
        function(sm, "static bool\nble_sm_verify_auth_requirements("),
        function(sm, "static int\nble_sm_io_action("),
        '#include "companion_h4.h"',
        function(sm, "static bool\nble_sm_pair_cfg("),
        function(sm, "void\nble_sm_process_result("),
        (HERE / "cases.c").read_text(),
    ])


if __name__ == "__main__":
    code = harness(Path(sys.argv[1]))
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "check"
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
                        "-I", str(HERE), "-x", "c", "-", "-o", str(exe)],
                       input=code, text=True, check=True)
        subprocess.run([str(exe)], check=True)
