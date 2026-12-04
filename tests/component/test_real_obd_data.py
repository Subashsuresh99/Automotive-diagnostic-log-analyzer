"""Component tests for the real OBD-II data path.

1. The converter (tools/convert_obd_dataset.py) turns a small extract of the Kaggle CSV
   (tests/fixtures/obd_mini.csv, six real rows) into the analyzer's log format.
2. The analyzer reads the committed real-data sample (data/real/obd_14cars_sample.log).
"""

import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
CONVERTER = REPO_ROOT / "tools" / "convert_obd_dataset.py"
MINI_CSV = REPO_ROOT / "tests" / "fixtures" / "obd_mini.csv"
REAL_SAMPLE = REPO_ROOT / "data" / "real" / "obd_14cars_sample.log"
BINARY = Path(os.environ.get("DIAGNOSTIC_ANALYZER_BIN", REPO_ROOT / "build" / "diagnostic_analyzer"))


def run_converter(*args):
    return subprocess.run(
        [sys.executable, str(CONVERTER), *map(str, args)],
        capture_output=True, text=True, timeout=60,
    )


def run_analyzer(*args):
    return subprocess.run(
        [str(BINARY), *map(str, args)], capture_output=True, text=True, timeout=60
    )


class ConverterTests(unittest.TestCase):
    def setUp(self):
        handle = tempfile.NamedTemporaryFile(suffix=".log", delete=False)
        handle.close()
        self.output = Path(handle.name)
        self.addCleanup(os.remove, self.output)

    def convert_mini(self, *extra):
        result = run_converter(MINI_CSV, self.output, *extra)
        self.assertEqual(result.returncode, 0, result.stderr)
        return self.output.read_text(encoding="utf-8").splitlines(), result.stderr

    def test_maps_rows_to_log_lines_in_time_order(self):
        lines, _ = self.convert_mini()
        self.assertEqual(lines, [
            "2017-07-08T17:54:47 ERROR car6 DTC P0133",
            "2017-07-08T17:54:59 ERROR car6 DTC P0133",
            "2017-08-16T16:55:04 INFO car1 OBD snapshot speed=0 km/h rpm=1009 coolant=80 C",
            "2017-08-26T15:25:26 WARN car7 Malfunction indicator lamp (MIL) is on",
            "2017-08-30T10:47:10 ERROR car13 DTC P0079",
            "2017-08-30T10:47:10 ERROR car13 DTC P2004",
            "2017-08-30T10:47:10 ERROR car13 DTC P3000",
        ])

    def test_reports_skipped_empty_rows(self):
        _, stderr = self.convert_mini()
        self.assertIn("rows read: 6", stderr)
        self.assertIn("rows skipped: no timestamp: 1", stderr)

    def test_every_keeps_a_subset(self):
        lines, _ = self.convert_mini("--every", "2")
        self.assertLess(len(lines), 7)

    def test_rejects_invalid_every(self):
        result = run_converter(MINI_CSV, self.output, "--every", "0")
        self.assertNotEqual(result.returncode, 0)

    def test_missing_input_file(self):
        result = run_converter(REPO_ROOT / "does_not_exist.csv", self.output)
        self.assertEqual(result.returncode, 1)
        self.assertIn("error:", result.stderr)


@unittest.skipUnless(BINARY.is_file(), f"binary not found at {BINARY}")
class RealDataAnalysisTests(unittest.TestCase):
    def test_converted_output_is_fully_valid_for_the_analyzer(self):
        with tempfile.TemporaryDirectory() as folder:
            output = Path(folder) / "mini.log"
            self.assertEqual(run_converter(MINI_CSV, output).returncode, 0)
            result = run_analyzer(output)
        self.assertEqual(result.returncode, 0)
        self.assertIn("Valid     : 7", result.stdout)
        self.assertIn("Malformed : 0", result.stdout)
        self.assertIn("DTC P0133", result.stdout)

    def test_real_sample_has_no_malformed_lines_and_finds_known_faults(self):
        result = run_analyzer(REAL_SAMPLE)
        self.assertEqual(result.returncode, 0)
        self.assertIn("Malformed : 0", result.stdout)
        # car6 (VW Polo) reports P0133 most often, then car9 (Peugeot 208) reports C0300.
        self.assertLess(result.stdout.index("DTC P0133"), result.stdout.index("DTC C0300"))
        self.assertIn("car6", result.stdout)
        self.assertIn("car9", result.stdout)


if __name__ == "__main__":
    unittest.main()
