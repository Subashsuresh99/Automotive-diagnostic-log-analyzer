# Automotive Diagnostic Log Analyzer

[![CI](https://github.com/Subashsuresh99/Automotive-diagnostic-log-analyzer/actions/workflows/ci.yml/badge.svg)](https://github.com/Subashsuresh99/Automotive-diagnostic-log-analyzer/actions/workflows/ci.yml)

A small C++17 command-line tool for Linux that reads an automotive diagnostic log and prints a
short summary: how many entries of each severity there are, which errors keep coming back, and
which lines could not be read.

```
$ ./build/diagnostic_analyzer data/sample_vehicle.log
...
Recurring errors (2 or more occurrences)
  Count  Component  First seen           Last seen            Message
  3      ECU        2026-12-04T08:01:10  2026-12-04T08:10:30  P0133 O2 Sensor Circuit Slow Response (Bank 1 Sensor 1)
  2      ABS        2026-12-04T08:04:12  2026-12-04T08:07:15  C0035 Left Front Wheel Speed Sensor Circuit
```

## Features

- Counts log entries by severity (INFO, WARN, ERROR).
- Finds **recurring errors**: the same error from the same component, at least N times, with
  first and last occurrence.
- Filters by severity and by component.
- Never stops on bad input: malformed lines are counted and reported with line number and reason.
- Streams the file line by line, so memory stays small for very large logs.
- Clear exit codes for use in scripts and CI pipelines.
- No runtime dependencies beyond the C++ standard library.

## Requirements

| To | You need |
| --- | --- |
| Build and run | Linux, a C++17 compiler (GCC or Clang), CMake 3.20 or newer |
| Run the tests | Python 3.8 or newer, and internet access the first time CMake configures (it downloads GoogleTest 1.15.2) |

Tested with GCC 15.2 and CMake 4.2 on Ubuntu (WSL), and with GCC and Clang on Ubuntu 24.04 in CI.

On Ubuntu or Debian:

```bash
sudo apt update
sudo apt install -y build-essential cmake git python3
```

## Build

```bash
git clone https://github.com/Subashsuresh99/Automotive-diagnostic-log-analyzer.git
cd Automotive-diagnostic-log-analyzer
cmake -S . -B build
cmake --build build
```

The program is created at `build/diagnostic_analyzer`.

For an optimized build without tests:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DDIAGNOSTICS_BUILD_TESTS=OFF
cmake --build build-release
```

## Run the tests

```bash
ctest --test-dir build --output-on-failure
```

This runs the C++ unit tests (GoogleTest) and the Python component tests, which start the built
program and check its output and exit codes.

To check for memory errors and undefined behaviour as well:

```bash
cmake -S . -B build-asan -DDIAGNOSTICS_ENABLE_SANITIZERS=ON -DDIAGNOSTICS_WARNINGS_AS_ERRORS=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

| CMake option | Default | Meaning |
| --- | --- | --- |
| `DIAGNOSTICS_BUILD_TESTS` | `ON` | Build the unit tests and register all tests with CTest |
| `DIAGNOSTICS_WARNINGS_AS_ERRORS` | `OFF` | Treat compiler warnings as errors |
| `DIAGNOSTICS_ENABLE_SANITIZERS` | `OFF` | Build with AddressSanitizer and UndefinedBehaviorSanitizer |

## Usage

```
diagnostic_analyzer [options] <log-file>
```

| Option | Meaning |
| --- | --- |
| `--severity <LEVEL>` | Only include entries with this severity: `INFO`, `WARN` or `ERROR` |
| `--component <NAME>` | Only include entries from this component, for example `ECU` |
| `--min-occurrences <N>` | How often an error must occur to be reported as recurring (default 2, minimum 2) |
| `-h`, `--help` | Show help and exit |
| `--version` | Show the version and exit |

When filters are used, all counts and recurring errors refer to the matching entries only.

### Exit codes

| Code | Meaning |
| --- | --- |
| `0` | Analysis completed (also for `--help` and `--version`) |
| `1` | The log file could not be read (not found, a directory, or a read error) |
| `2` | Invalid command-line arguments |

The report is written to standard output and error messages to standard error, so
`diagnostic_analyzer vehicle.log > report.txt` saves only the report.

### Examples

Analyze the included sample log:

```bash
./build/diagnostic_analyzer data/sample_vehicle.log
```

```
Diagnostic Analysis Report
==========================

Filters
  Severity  : all
  Component : all

Entries
  Valid     : 16
  Malformed : 1
  Matching  : 16

Severity counts (matching entries)
  INFO  : 7
  WARN  : 3
  ERROR : 6

Recurring errors (2 or more occurrences)
  Count  Component  First seen           Last seen            Message
  3      ECU        2026-12-04T08:01:10  2026-12-04T08:10:30  P0133 O2 Sensor Circuit Slow Response (Bank 1 Sensor 1)
  2      ABS        2026-12-04T08:04:12  2026-12-04T08:07:15  C0035 Left Front Wheel Speed Sensor Circuit

Malformed lines
  Line 15: unknown severity 'CRITICAL'
```

Line 15 of the sample uses an unsupported severity on purpose, to show how bad lines are reported.

Only errors from the engine control unit:

```bash
./build/diagnostic_analyzer --severity ERROR --component ECU data/sample_vehicle.log
```

Only errors that occurred at least 3 times:

```bash
./build/diagnostic_analyzer --min-occurrences 3 data/sample_vehicle.log
```

A missing file:

```
$ ./build/diagnostic_analyzer missing.log
error: log file not found: missing.log
$ echo $?
1
```

## Log format

Each line is one entry with four parts separated by whitespace:

```
TIMESTAMP           SEVERITY COMPONENT MESSAGE
2026-12-04T10:00:03 ERROR    ECU       Sensor failure
```

| Part | Rule |
| --- | --- |
| Timestamp | `YYYY-MM-DDTHH:MM:SS`, a real calendar date and time |
| Severity | `INFO`, `WARN` or `ERROR` (upper case) |
| Component | Letters, digits, `_` and `-`, for example `ECU`, `ABS`, `car6` |
| Message | The rest of the line; may contain spaces; must not be empty |

Blank lines are skipped. Windows line endings are accepted. Any other line that breaks a rule is
reported as malformed. The full rules are in [docs/requirements.md](docs/requirements.md).

## Real vehicle data

The tool was also checked on a public dataset of real OBD-II recordings from 14 cars
([Kaggle: OBD-II datasets](https://www.kaggle.com/datasets/cephasax/obdii-ds3), CC0 Public Domain).
The script `tools/convert_obd_dataset.py` converts the dataset's CSV into the log format above.
A converted sample of 2,390 lines is included:

```bash
./build/diagnostic_analyzer data/real/obd_14cars_sample.log
```

```
Entries
  Valid     : 2390
  Malformed : 0
...
Recurring errors (2 or more occurrences)
  Count  Component  First seen           Last seen            Message
  304    car6       2017-07-08T17:56:11  2017-09-11T11:33:58  DTC P0133
  282    car9       2017-08-22T20:23:25  2017-09-08T01:29:40  DTC C0300
...
```

The raw CSV is not part of the repository. [data/README.md](data/README.md) explains the source,
the conversion rules and how to regenerate the sample.

## Performance

Measured with a Release build (GCC 15, Ubuntu on WSL, laptop):

| Input | Lines | Time | Peak memory |
| --- | --- | --- | --- |
| Full real dataset, converted | 47,878 | 0.011 s | not measured |
| Real data repeated 21 times (about 70 MB) | 1,005,438 | 0.17 s | about 4 MB |

Memory stays small because the file is read line by line and only counters are kept.

## Project structure

```
include/diagnostics/   Public headers, one folder per module
  core/                Log entry, parser, analyzer, analysis summary
  cli/                 Command-line options
  reporting/           Text report
src/                   Implementation of the modules, and main.cpp (file and console I/O only)
tests/unit/            C++ unit tests (GoogleTest)
tests/component/       Python tests that run the built program
tests/fixtures/        Small input files with known expected results
data/                  Sample log and real-data sample
tools/                 Converter for the real OBD-II dataset
docs/                  Requirements and architecture
.github/workflows/     Continuous integration (GCC and Clang, sanitizers)
```

## Documentation

| Document | Content |
| --- | --- |
| [docs/requirements.md](docs/requirements.md) | Scope, functional and non-functional requirements, exit codes, traceability to tests |
| [docs/architecture.md](docs/architecture.md) | Modules and their responsibilities |
| [data/README.md](data/README.md) | Data sources, license and conversion of the real dataset |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Development setup, code structure, conventions, testing and pull requests |
| [ROADMAP.md](ROADMAP.md) | Planned features, known limitations and engineering improvements |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Development setup, code structure, conventions, testing and pull requests |
| [ROADMAP.md](ROADMAP.md) | Planned features, known limitations and engineering improvements |
