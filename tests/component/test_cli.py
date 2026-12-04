"""Component tests: run the built diagnostic_analyzer binary and check its observable behaviour.

The binary path is taken from the DIAGNOSTIC_ANALYZER_BIN environment variable (set by CTest),
falling back to build/diagnostic_analyzer for running the tests by hand.
"""

import os
import subprocess
import tempfile
import time
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
FIXTURES = REPO_ROOT / "tests" / "fixtures"
BINARY = Path(os.environ.get("DIAGNOSTIC_ANALYZER_BIN", REPO_ROOT / "build" / "diagnostic_analyzer"))

EXIT_SUCCESS = 0
EXIT_FILE_ERROR = 1
EXIT_USAGE_ERROR = 2


def run(*args):
    """Runs the analyzer and returns the completed process (stdout and stderr as text)."""
    return subprocess.run(
        [str(BINARY), *map(str, args)], capture_output=True, text=True, timeout=30
    )


class TestCase(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not BINARY.is_file():
            raise unittest.SkipTest(f"binary not found at {BINARY}; build the project first")

    def write_log(self, content, newline="\n"):
        """Writes content to a temporary log file that is deleted after the test."""
        handle = tempfile.NamedTemporaryFile(
            "w", suffix=".log", delete=False, newline=newline, encoding="utf-8"
        )
        with handle:
            handle.write(content)
        self.addCleanup(os.remove, handle.name)
        return handle.name


class HelpAndVersionTests(TestCase):
    """FR-09: help and usage instructions."""

    def test_help_prints_usage_and_exits_successfully(self):
        result = run("--help")
        self.assertEqual(result.returncode, EXIT_SUCCESS)
        self.assertIn("Usage: diagnostic_analyzer", result.stdout)
        self.assertEqual(result.stderr, "")

    def test_version_prints_version(self):
        result = run("--version")
        self.assertEqual(result.returncode, EXIT_SUCCESS)
        self.assertRegex(result.stdout.strip(), r"^diagnostic_analyzer \d+\.\d+\.\d+$")


class UsageErrorTests(TestCase):
    """FR-08: invalid arguments give a clear message on stderr and exit code 2."""

    def assert_usage_error(self, result, expected_message):
        self.assertEqual(result.returncode, EXIT_USAGE_ERROR)
        self.assertIn(expected_message, result.stderr)
        self.assertIn("Usage:", result.stderr)
        self.assertEqual(result.stdout, "")

    def test_no_arguments(self):
        self.assert_usage_error(run(), "missing log file")

    def test_unknown_option(self):
        self.assert_usage_error(run("--verbose", FIXTURES / "valid.log"), "unknown option")

    def test_invalid_severity(self):
        self.assert_usage_error(
            run("--severity", "FATAL", FIXTURES / "valid.log"), "invalid severity"
        )

    def test_invalid_min_occurrences(self):
        self.assert_usage_error(
            run("--min-occurrences", "1", FIXTURES / "valid.log"), "--min-occurrences"
        )


class FileErrorTests(TestCase):
    """FR-08: file problems give a clear message on stderr and exit code 1."""

    def test_missing_file(self):
        result = run(FIXTURES / "does_not_exist.log")
        self.assertEqual(result.returncode, EXIT_FILE_ERROR)
        self.assertIn("log file not found", result.stderr)
        self.assertEqual(result.stdout, "")

    def test_directory_instead_of_file(self):
        result = run(FIXTURES)
        self.assertEqual(result.returncode, EXIT_FILE_ERROR)
        self.assertIn("is a directory", result.stderr)


class AnalysisTests(TestCase):
    """FR-01 to FR-07: analysing real files end to end."""

    def test_valid_log_counts_and_recurring_errors(self):
        result = run(FIXTURES / "valid.log")
        self.assertEqual(result.returncode, EXIT_SUCCESS)
        self.assertEqual(result.stderr, "")
        out = result.stdout
        self.assertIn("Valid     : 10", out)
        self.assertIn("Malformed : 0", out)
        self.assertIn("INFO  : 3", out)
        self.assertIn("WARN  : 2", out)
        self.assertIn("ERROR : 5", out)
        # Most frequent recurring error is listed first.
        self.assertLess(out.index("Sensor failure"), out.index("Wheel speed sensor timeout"))
        self.assertNotIn("Malformed lines", out)

    def test_malformed_lines_are_reported_with_line_numbers(self):
        result = run(FIXTURES / "malformed.log")
        self.assertEqual(result.returncode, EXIT_SUCCESS)
        out = result.stdout
        self.assertIn("Valid     : 2", out)
        self.assertIn("Malformed : 4", out)
        self.assertIn("Line 2: invalid timestamp 'this'", out)
        self.assertIn("Line 3: unknown severity 'FATAL'", out)
        self.assertIn("Line 4: invalid timestamp", out)
        self.assertIn("Line 5: missing field", out)
        self.assertNotIn("Line 6", out)  # blank lines are skipped, not malformed

    def test_empty_file(self):
        result = run(FIXTURES / "empty.log")
        self.assertEqual(result.returncode, EXIT_SUCCESS)
        self.assertIn("Valid     : 0", result.stdout)
        self.assertIn("none", result.stdout)

    def test_severity_filter(self):
        result = run("--severity", "WARN", FIXTURES / "valid.log")
        self.assertEqual(result.returncode, EXIT_SUCCESS)
        self.assertIn("Severity  : WARN", result.stdout)
        self.assertIn("Matching  : 2", result.stdout)
        self.assertIn("ERROR : 0", result.stdout)

    def test_component_filter(self):
        result = run("--component", "ABS", FIXTURES / "valid.log")
        self.assertIn("Component : ABS", result.stdout)
        self.assertIn("Matching  : 3", result.stdout)
        self.assertIn("Wheel speed sensor timeout", result.stdout)
        self.assertNotIn("Sensor failure\n", result.stdout)

    def test_min_occurrences(self):
        result = run("--min-occurrences", "3", FIXTURES / "valid.log")
        self.assertIn("Recurring errors (3 or more occurrences)", result.stdout)
        self.assertIn("Sensor failure", result.stdout)
        self.assertNotIn("Wheel speed sensor timeout", result.stdout)

    def test_windows_line_endings_are_accepted(self):
        path = self.write_log(
            "2026-12-04T10:00:01 ERROR ECU Sensor failure\n"
            "2026-12-04T10:00:02 ERROR ECU Sensor failure\n",
            newline="\r\n",
        )
        result = run(path)
        self.assertIn("Valid     : 2", result.stdout)
        self.assertIn("Malformed : 0", result.stdout)
        self.assertIn("Sensor failure", result.stdout)

    def test_output_is_deterministic(self):
        first = run(FIXTURES / "valid.log").stdout
        second = run(FIXTURES / "valid.log").stdout
        self.assertEqual(first, second)


class RobustnessTests(TestCase):
    """NFR-04 (reliability) and NFR-05 (resource efficiency)."""

    def test_binary_garbage_does_not_crash(self):
        handle = tempfile.NamedTemporaryFile(suffix=".log", delete=False)
        with handle:
            handle.write(bytes(range(256)) * 20)
        self.addCleanup(os.remove, handle.name)

        result = run(handle.name)
        self.assertEqual(result.returncode, EXIT_SUCCESS)
        self.assertIn("Valid     : 0", result.stdout)

    def test_large_file_is_processed_quickly(self):
        line = "2026-12-04T10:00:03 ERROR ECU Sensor failure\n"
        path = self.write_log(line * 200_000)

        start = time.monotonic()
        result = run(path)
        elapsed = time.monotonic() - start

        self.assertEqual(result.returncode, EXIT_SUCCESS)
        self.assertIn("Valid     : 200000", result.stdout)
        # Generous limit so the test is stable on slow CI machines and sanitizer builds.
        self.assertLess(elapsed, 10.0)


if __name__ == "__main__":
    unittest.main()