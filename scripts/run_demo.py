#!/usr/bin/env python3
"""Compile and run the portable controller demonstration; writes JSONL to stdout."""

from pathlib import Path
import subprocess
import tempfile

from common import CORE, ROOT, compile_cpp


def main():
    with tempfile.TemporaryDirectory(prefix="agridry-demo-") as directory:
        executable = Path(directory) / "demo"
        compile_cpp(executable, [ROOT / "demo/simulate.cpp", *CORE])
        subprocess.run([str(executable)], cwd=ROOT, check=True)


if __name__ == "__main__":
    main()
