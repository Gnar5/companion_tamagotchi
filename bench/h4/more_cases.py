"""Further offline decisions for the H4 guard, from the firmware side. Uses check.py's harness unchanged."""
import subprocess
import sys
import tempfile
from pathlib import Path

from check import harness

HERE = Path(__file__).resolve().parent

if __name__ == "__main__":
    code = harness(Path(sys.argv[1]))
    first = "int main(void)\n{"
    if code.count(first) != 1:
        sys.exit("The app engineer's cases no longer have the shape this file expects. Review before going on.")
    code = code.replace(first, "static void first_cases(void)\n{") + "\n" + (HERE / "more_cases.c").read_text()
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "more"
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", "-I", str(HERE), "-x", "c", "-", "-o", str(exe)],
                       input=code, text=True, check=True)
        subprocess.run([str(exe)], check=True)
