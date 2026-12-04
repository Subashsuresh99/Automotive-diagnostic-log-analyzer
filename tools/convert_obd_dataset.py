#!/usr/bin/env python3
"""Convert the Kaggle "OBD-II datasets" CSV into the analyzer's log format.

Dataset: https://www.kaggle.com/datasets/cephasax/obdii-ds3 (CC0: Public Domain), real OBD-II
recordings from 14 cars, read with an ELM327 adapter.

Each CSV row becomes log lines of the form TIMESTAMP SEVERITY COMPONENT MESSAGE:

    ERROR  one line per trouble code in TROUBLE_CODES   e.g. "DTC P0133"
    WARN   the malfunction indicator lamp is on          ("MIL is ON..." in DTC_NUMBER)
    INFO   otherwise, a short snapshot of the readings

The component is the vehicle id (car1 ... car14). Timestamps are epoch milliseconds in the CSV
and are written as UTC. Rows without a timestamp or vehicle id are skipped and counted.

Usage:
    python3 tools/convert_obd_dataset.py <input.csv> <output.log> [--every N]

--every N keeps every N-th usable row (default 1 = all rows), to make a small sample.
"""

import argparse
import csv
import re
import sys
from collections import Counter
from datetime import datetime, timezone

# OBD-II trouble codes are one letter (P, C, B, U) and four hex digits. The dataset sometimes
# stores several codes in one cell without a separator, e.g. "P0079P2004P3000".
DTC_PATTERN = re.compile(r"[PCBU][0-9A-F]{4}")


def to_iso_utc(epoch_ms):
    moment = datetime.fromtimestamp(int(epoch_ms) / 1000, tz=timezone.utc)
    return moment.strftime("%Y-%m-%dT%H:%M:%S")


def value_or_na(text):
    text = (text or "").strip()
    return text if text else "n/a"


def convert_row(row):
    """Returns a list of (timestamp, severity, component, message) tuples for one CSV row."""
    timestamp = to_iso_utc(row["TIMESTAMP"])
    vehicle = row["VEHICLE_ID"].strip()

    codes = DTC_PATTERN.findall(row.get("TROUBLE_CODES", "") or "")
    if codes:
        return [(timestamp, "ERROR", vehicle, f"DTC {code}") for code in codes]

    if (row.get("DTC_NUMBER") or "").startswith("MIL is ON"):
        return [(timestamp, "WARN", vehicle, "Malfunction indicator lamp (MIL) is on")]

    message = (
        f"OBD snapshot speed={value_or_na(row.get('SPEED'))} km/h "
        f"rpm={value_or_na(row.get('ENGINE_RPM'))} "
        f"coolant={value_or_na(row.get('ENGINE_COOLANT_TEMP'))} C"
    )
    return [(timestamp, "INFO", vehicle, message)]


def convert(input_path, output_path, every):
    stats = Counter()
    entries = []
    usable_rows = 0

    with open(input_path, newline="", encoding="utf-8") as source:
        for row in csv.DictReader(source):
            stats["rows read"] += 1
            if not (row.get("TIMESTAMP") or "").strip().isdigit():
                stats["rows skipped: no timestamp"] += 1
                continue
            if not (row.get("VEHICLE_ID") or "").strip():
                stats["rows skipped: no vehicle id"] += 1
                continue

            usable_rows += 1
            if (usable_rows - 1) % every != 0:
                continue
            entries.extend(convert_row(row))

    # The CSV is grouped by vehicle, not by time; a log file reads naturally in time order.
    entries.sort(key=lambda entry: entry[0])

    with open(output_path, "w", encoding="utf-8", newline="\n") as target:
        for timestamp, severity, vehicle, message in entries:
            target.write(f"{timestamp} {severity} {vehicle} {message}\n")
            stats[f"lines written: {severity}"] += 1

    return stats


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("input", help="path to exp1_14drivers_14cars_dailyRoutes.csv")
    parser.add_argument("output", help="log file to write")
    parser.add_argument("--every", type=int, default=1, help="keep every N-th usable row")
    args = parser.parse_args()

    if args.every < 1:
        parser.error("--every must be 1 or more")

    try:
        stats = convert(args.input, args.output, args.every)
    except (OSError, KeyError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1

    for name, count in sorted(stats.items()):
        print(f"{name}: {count}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
