# Automotive Diagnostic Log Analyzer — Requirements

## 1. Project Overview

The Automotive Diagnostic Log Analyzer is a lightweight command-line tool for analyzing automotive diagnostic log files on Linux.

The application helps developers identify warnings, errors and recurring faults without manually inspecting individual log entries.

## 2. Project Objectives

- Simplify diagnostic log analysis.
- Identify recurring errors across vehicle components.
- Provide clear and reproducible analysis results.
- Maintain a modular, readable and testable codebase.

## 3. Project Scope

### In Scope

- Reading structured text-based diagnostic logs in the documented format (section 4).
- Parsing and validating log entries.
- Counting entries by severity.
- Filtering entries by severity and component.
- Identifying recurring errors.
- Generating a terminal-based summary.
- Handling malformed input and file errors.
- A helper script that converts a public real-world OBD-II dataset into the documented format, so the tool can be validated on real vehicle data (see `data/README.md`).

### Out of Scope

- Live vehicle communication (CAN bus, OBD-II adapters). Real OBD-II data is used only as converted input files.
- Real-time log monitoring.
- Graphical user interfaces.
- Database integration.
- Proprietary or binary automotive log formats (for example AUTOSAR DLT, raw CAN traces).
- Translating trouble codes into descriptions.
- Machine learning and predictive maintenance.

Items left out are recorded in `ROADMAP.md`.

## 4. Input Format

Each log entry is one line with four whitespace-separated parts:

`TIMESTAMP SEVERITY COMPONENT MESSAGE`

Example:

`2026-12-04T10:00:01 ERROR ECU Sensor failure`

| Part | Rule |
|---|---|
| TIMESTAMP | `YYYY-MM-DDTHH:MM:SS`, a real calendar date and time (leap years included, hours 00–23, minutes and seconds 00–59). No time zone suffix. |
| SEVERITY | Exactly `INFO`, `WARN` or `ERROR` (upper case). |
| COMPONENT | Letters, digits, `_` and `-` only (for example `ECU`, `ABS`, `car6`). |
| MESSAGE | Everything after the component; may contain spaces; must not be empty. |

Further rules:

- Leading and trailing whitespace is ignored, so files with Windows line endings (`\r\n`) are accepted.
- Blank lines are skipped and are not counted as malformed.
- Any other line that breaks a rule is malformed (see FR-07).

The initial release supports only this documented format.

## 5. Functional Requirements

| ID | Requirement |
|---|---|
| FR-01 | Accept exactly one diagnostic log file path through the command-line interface. |
| FR-02 | Parse and validate the timestamp, severity, component and message of each entry according to section 4. |
| FR-03 | Count valid log entries by severity (INFO, WARN, ERROR). |
| FR-04 | Support optional filtering by severity (`--severity`) and component (`--component`). Both filters may be combined; all counts and recurring errors then refer to matching entries only. |
| FR-05 | Identify recurring errors: ERROR entries with the same component and the same message that occur at least N times (`--min-occurrences N`, default 2, minimum 2). For each, report the count and the first and last timestamp. List them by count, highest first; equal counts in alphabetical order. |
| FR-06 | Generate a human-readable analysis summary on standard output: filters, entry counts, severity counts, recurring errors and malformed lines. |
| FR-07 | Count malformed log entries without terminating processing, and report the line number and reason for the first 10. |
| FR-08 | Report missing files, directories given as files, file-reading failures and invalid arguments with a clear message on standard error and a documented exit code (section 7). |
| FR-09 | Provide command-line help (`-h`, `--help`) and the version (`--version`). |

## 6. Non-Functional Requirements

| ID | Requirement | How it is met / measured |
|---|---|---|
| NFR-01 | Maintainability: Separate parsing, analysis, CLI handling and reporting responsibilities. | Separate modules and CMake libraries (`core`, `cli`, `reporting`); `core` depends on nothing above it. |
| NFR-02 | Readability: Use descriptive names, consistent formatting and straightforward control flow. | Shared `.clang-format`; all C++ sources pass `clang-format --dry-run --Werror`. |
| NFR-03 | Portability: Target Linux using standard C++17 and CMake. | `-std=c++17` without compiler extensions; CI builds with GCC and Clang on Ubuntu 24.04. |
| NFR-04 | Reliability: Handle malformed input and expected operational errors gracefully. | Never crashes on malformed or binary input (component test); all tests pass under AddressSanitizer and UndefinedBehaviorSanitizer. |
| NFR-05 | Resource efficiency: Process log files line by line without retaining every log entry in memory. | Measured (Release build, GCC 15, Ubuntu on WSL, laptop): 1,005,438 lines (about 70 MB) in 0.17 s with about 4 MB peak memory. |
| NFR-06 | Testability: Keep core logic independent of command-line and console operations. | Only `main.cpp` performs file and console I/O; all modules are unit-tested without files. |
| NFR-07 | Reproducibility: Provide documented build and test commands. | CMake build; GoogleTest pinned to v1.15.2; CI runs the documented commands on every push. |
| NFR-08 | Dependencies: Minimize external runtime dependencies. | No runtime dependencies beyond the C++ standard library. Tests use GoogleTest (downloaded at configure time) and the Python standard library only. |
| NFR-09 | Consistency: Produce deterministic output for identical input and options. | Ordered containers and stable sorting; tested in C++ and Python. |

## 7. Exit Codes

| Code | Meaning |
|---|---|
| 0 | Analysis completed (also for `--help` and `--version`). |
| 1 | The log file could not be read (not found, a directory, or a read error). |
| 2 | Invalid command-line arguments. |

Errors are written to standard error; the report is written to standard output.

## 8. Requirement Traceability

Each requirement is implemented in a specific module and verified by named tests.
Unit tests are in `tests/unit/` (GoogleTest); component tests are in `tests/component/` (Python).

| ID | Implementation | Verified by |
|---|---|---|
| FR-01 | `src/cli/arguments.cpp`, `src/main.cpp` | Unit: `ArgumentsTest.AcceptsLogFileOnly`, `RejectsMissingLogFile`, `RejectsMoreThanOneLogFile` · Component: `UsageErrorTests.test_no_arguments` |
| FR-02 | `src/core/log_parser.cpp`, `src/core/log_entry.cpp` | Unit: `LogParserTest.*`, `TimestampTest.*`, `SeverityTest.*`, `BlankLineTest.*` · Component: `test_windows_line_endings_are_accepted` |
| FR-03 | `src/core/log_analyzer.cpp` | Unit: `LogAnalyzerTest.CountsEntriesBySeverity`, `EmptyInputGivesZeroCounts` · Component: `test_valid_log_counts_and_recurring_errors` |
| FR-04 | `src/core/log_analyzer.cpp`, `src/cli/arguments.cpp` | Unit: `SeverityFilterExcludesOtherLevels`, `ComponentFilterIsCaseSensitive`, `CombinedFiltersMustBothMatch`, `ArgumentsTest.AcceptsAllOptionsInAnyOrder` · Component: `test_severity_filter`, `test_component_filter` |
| FR-05 | `src/core/log_analyzer.cpp` | Unit: `SingleErrorIsNotRecurring`, `ErrorAtThresholdIsRecurring`, `CustomThresholdIsRespected`, `SameMessageOnDifferentComponentsIsCountedSeparately`, `RepeatedWarningsAreNotRecurringErrors`, `TracksFirstAndLastSeenEvenForUnorderedInput`, `SortsRecurringErrorsByCountThenName` · Component: `test_min_occurrences`, `test_real_sample_has_no_malformed_lines_and_finds_known_faults` |
| FR-06 | `src/reporting/report_formatter.cpp` | Unit: `ReportFormatterTest.*` · Component: `AnalysisTests.*` |
| FR-07 | `src/core/log_parser.cpp`, `src/core/log_analyzer.cpp`, `src/main.cpp` | Unit: `CountsMalformedLinesButKeepsOnlyLimitedSamples`, `ListsMalformedLinesAndSaysWhenTruncated` · Component: `test_malformed_lines_are_reported_with_line_numbers` |
| FR-08 | `src/main.cpp`, `src/cli/arguments.cpp` | Unit: `RejectsUnknownOption`, `RejectsOptionWithoutValue`, `RejectsInvalidSeverity`, `RejectsInvalidThresholds` · Component: `FileErrorTests.*`, `UsageErrorTests.*` |
| FR-09 | `src/cli/arguments.cpp`, `src/main.cpp` | Unit: `HelpWinsOverOtherArguments`, `RecognizesVersion`, `UsageTextMentionsProgramAndOptions` · Component: `HelpAndVersionTests.*` |
| NFR-04 | Whole application | Component: `test_binary_garbage_does_not_crash`; all tests in the sanitizer build (CI) |
| NFR-05 | `src/main.cpp` (streaming), `src/core/log_analyzer.cpp` (counters only) | Component: `test_large_file_is_processed_quickly` (200,000 lines); measurement in section 6 |
| NFR-09 | `src/core/log_analyzer.cpp`, `src/reporting/report_formatter.cpp` | Unit: `ReportFormatterTest.IsDeterministic`, `SortsRecurringErrorsByCountThenName` · Component: `test_output_is_deterministic` |

| Data helper | `tools/convert_obd_dataset.py` | Component: `ConverterTests.*`, `RealDataAnalysisTests.*` (`test_real_obd_data.py`) |

## 9. Acceptance Criteria

The initial release is considered complete when:

| Criterion | Status |
|---|---|
| The application builds successfully on Linux. | Met: GCC and Clang in CI, zero warnings. |
| Valid diagnostic logs are processed correctly. | Met: unit and component tests; real OBD-II data from 14 cars with 0 malformed lines. |
| Severity counts match the input data. | Met: tests with known fixtures. |
| Filtering returns the expected analysis. | Met: unit and component tests. |
| Recurring errors are identified correctly. | Met: boundary, threshold, key and ordering tests. |
| Malformed entries are handled without crashing. | Met: malformed fixture, binary garbage, sanitizer build. |
| Missing files and invalid arguments produce meaningful errors. | Met: exit codes 1 and 2 tested. |
| C++ unit tests and Python component tests pass. | Met: 49 unit tests and 27 component tests, locally and in CI. |
| User and contributor documentation is complete. | In progress: README.md, CONTRIBUTING.md and ROADMAP.md (Steps 17–19). |
| Build and usage instructions are independently reproducible. | CI builds from a clean checkout on every push. |

## 10. Scope Management

Additional features will be documented in the project roadmap rather than introduced into the initial release without a justified requirement.

Maintainability, correctness and reliability take priority over feature quantity.
