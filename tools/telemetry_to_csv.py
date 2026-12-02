#!/usr/bin/env python3
"""Convert validated AgriDry JSONL to CSV; never overwrite an existing file."""

import argparse
import csv
from pathlib import Path

try:
    from .telemetry import FIELDS, iter_records
except ImportError:  # Direct script invocation.
    from telemetry import FIELDS, iter_records


def convert(source, destination, mixed=False):
    source = Path(source)
    destination = Path(destination)
    if source.resolve() == destination.resolve():
        raise ValueError("input and output must be different files")
    created = False
    try:
        with source.open(encoding="utf-8") as incoming:
            with destination.open("x", encoding="utf-8", newline="") as outgoing:
                created = True
                writer = csv.DictWriter(outgoing, fieldnames=FIELDS)
                writer.writeheader()
                count = 0
                for record in iter_records(incoming, mixed):
                    writer.writerow(record)
                    count += 1
                if count == 0:
                    raise ValueError("no telemetry records found")
    except Exception:
        if created:
            destination.unlink(missing_ok=True)  # Do not leave a misleading partial export.
        raise
    return count


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", help="JSONL log path")
    parser.add_argument("output", help="new CSV file path (parent directory must exist)")
    parser.add_argument("--mixed", action="store_true", help="skip non-telemetry JSON objects")
    args = parser.parse_args(argv)
    try:
        count = convert(args.input, args.output, args.mixed)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Conversion failed: {error}\n")
    print(f"Exported {count} records to {args.output}.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
