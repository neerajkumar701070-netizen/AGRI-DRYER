"""Shared, dependency-free native build helpers."""

import os
from pathlib import Path
import shlex
import subprocess

ROOT = Path(__file__).resolve().parents[1]
CORE = [ROOT / "src/agridry/controller.cpp", ROOT / "src/agridry/telemetry.cpp"]
FULL_CORE = [ROOT / "src/agridry/full" / name for name in
             ("session.cpp", "scale.cpp", "journal.cpp", "commands.cpp", "status.cpp")]
FULL_CORE.append(ROOT / "src/agridry/controller.cpp")


def compile_cpp(output, sources, extra_flags=()):
    compiler = shlex.split(os.environ.get("CXX", "g++"))
    command = compiler + [
        "-std=c++11", "-Wall", "-Wextra", "-Werror", "-pedantic",
        "-I", str(ROOT / "src/agridry"),
        *extra_flags, *map(str, sources), "-o", str(output),
    ]
    subprocess.run(command, cwd=ROOT, check=True)
