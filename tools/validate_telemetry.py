#!/usr/bin/env python3
"""Validate AgriDry JSONL telemetry, optionally ignoring other JSON event types."""

import argparse
from contextlib import nullcontext
import sys

try:
    from .telemetry import iter_records
except ImportError:  # Direct script invocation.
    from telemetry import iter_records


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", help="JSONL log path, or - for standard input")
    parser.add_argument("--mixed", action="store_true", help="skip non-telemetry JSON objects")
    args = parser.parse_args(argv)
    try:
        context = nullcontext(sys.stdin) if args.input == "-" else open(args.input, encoding="utf-8")
        with context as stream:
            count = sum(1 for _ in iter_records(stream, args.mixed))
        if count == 0:
            raise ValueError("no telemetry records found")
    except (OSError, ValueError) as error:
        parser.exit(1, f"Validation failed: {error}\n")
    print(f"Validated {count} telemetry records.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
