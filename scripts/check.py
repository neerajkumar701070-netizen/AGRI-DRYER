#!/usr/bin/env python3
"""Run all offline checks. Requires Python 3.9+ and a C++11 compiler (g++ by default)."""

from pathlib import Path
import subprocess
import sys
import tempfile

from common import CORE, FULL_CORE, ROOT, compile_cpp


def main():
    with tempfile.TemporaryDirectory(prefix="agridry-check-") as directory:
        directory = Path(directory)
        print("=== Portable controller tests ===", flush=True)
        binary = directory / "controller-test"
        compile_cpp(binary, [ROOT / "tests/controller_test.cpp", *CORE])
        subprocess.run([str(binary)], check=True, cwd=ROOT)

        print("\n=== Full-feature session, scale, journal and protocol tests ===", flush=True)
        full_binary = directory / "full-test"
        compile_cpp(full_binary, [ROOT / "tests/full_test.cpp", *FULL_CORE],
                    ["-I", str(ROOT / "src/agridry/full")])
        subprocess.run([str(full_binary)], check=True, cwd=ROOT)
        subprocess.run([sys.executable, "tools/embed_dashboard.py", "--check"], check=True, cwd=ROOT)

        subprocess.run([sys.executable, "tools/render_diagrams.py", "--check"], check=True, cwd=ROOT)

        print("\n=== Reproducible demonstration ===", flush=True)
        demo = directory / "demo"
        compile_cpp(demo, [ROOT / "demo/simulate.cpp", *CORE])
        generated = subprocess.check_output([str(demo)], cwd=ROOT, text=True)
        expected = (ROOT / "demo/sample-telemetry.jsonl").read_text(encoding="utf-8")
        if generated != expected:
            print("Demo fixture is stale. Regenerate with:\n"
                  "python3 scripts/run_demo.py > demo/sample-telemetry.jsonl", file=sys.stderr)
            return 1
        print("Demo output matches the checked-in 11-record fixture.", flush=True)

        print("\n=== Tools, board doubles, compile guards, and repository checks ===", flush=True)
        subprocess.run([sys.executable, "-m", "unittest", "discover", "-s", "tests", "-p", "test_*.py", "-v"],
                       check=True, cwd=ROOT)
    print("\nAll offline checks passed. Real firmware builds and hardware tests are separate.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
