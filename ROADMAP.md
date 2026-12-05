# Roadmap

Version 0.1.0 deliberately does one thing well: it analyzes one log file in a documented text
format and prints a clear, tested summary. Everything below was left out on purpose to keep the
first release small, finished and maintainable. Each item says why it matters and what it would
take.

## 1. Next features

These are the most useful additions, in order of priority.

| Feature | Why | Notes |
| --- | --- | --- |
| Machine-readable output (`--format json`, `--format csv`) | Lets CI pipelines and other tools use the results directly | A new formatter in `src/reporting/`; parser and analyzer do not change |
| Exit code for findings (for example `--fail-on-error`) | Lets a CI job fail when recurring errors are found | Today exit code `0` means "analysis completed", whatever was found |
| Read from standard input (`-` as file name) | Allows pipes such as `zcat vehicle.log.gz \| diagnostic_analyzer -` | Today `-` is treated as a file name and reported as not found |
| Recurring errors within a time window (`--window 10m`) | "3 times in 10 minutes" is often more meaningful than "3 times in total" | Needs real time arithmetic instead of text comparison of timestamps |
| Counts per component | Shows which ECU or vehicle produces the most entries | Small extension of `AnalysisSummary` and the report |
| Several input files or a directory | Analyze a whole test drive or fleet at once | Combine summaries from several files |

## 2. Support for real automotive formats

The tool currently reads its own documented text format. Real vehicle data usually comes in other
formats:

- **AUTOSAR DLT** (Diagnostic Log and Trace), the common binary log format in vehicles.
- **CAN bus traces**, for example from `candump`.
- **OBD-II recordings in CSV**, as in the public dataset used in `data/real/`. Today a separate
  Python script (`tools/convert_obd_dataset.py`) converts it.

Plan: add an input interface in `core` with one reader per format, so the analyzer stays unchanged.
This would also replace the Python converter with a built-in C++ reader.

Optionally, trouble codes could be shown with descriptions (for example `P0133` → "O2 Sensor
Circuit Slow Response") from a licensed SAE J2012 code table. Manufacturer-specific codes would
remain codes.

## 3. Known limitations

| Limitation | Effect | Possible improvement |
| --- | --- | --- |
| Memory grows with the number of *different* errors | Streaming keeps memory small for repeated errors (about 4 MB for one million lines), but a log with millions of distinct error messages would grow the error map | Cap the number of tracked errors, or count in a fixed-size structure |
| Messages are compared exactly | `Sensor failure` and `Sensor failure (id 42)` count as two different errors | Optional message normalization, for example removing numbers or IDs |
| Timestamps: second precision, no time zone | `2026-12-04T10:00:03.123` and `2026-12-04T10:00:03Z` are reported as malformed | Accept fractional seconds and a `Z` or offset suffix |
| Fixed severity set | Only `INFO`, `WARN`, `ERROR`; levels such as `DEBUG` or `FATAL` are malformed | Configurable or extended severity list |
| Component filter is exact and case-sensitive | `--component ecu` does not match `ECU`; no wildcards | Case-insensitive or pattern matching as an option |
| Only the first 10 malformed lines are listed | Totals are exact, but later bad lines are not shown | Option to list all, or write them to a file |
| One file per run, single-threaded | Very large sets of files are processed one at a time | See "Several input files" above |
| Linux only | Not built or tested on Windows or macOS | The code uses only standard C++; adding CI jobs would be the first step |

## 4. Engineering improvements

Things I would harden or add with more time:

- **Formatting check in CI** with a pinned clang-format version. It is left out today because
  different clang-format versions can format the same code differently and cause false failures.
- **Static analysis** with clang-tidy in CI.
- **Fuzz testing** of the parser (for example with libFuzzer), since it handles untrusted input.
- **Test coverage report** (gcov/lcov) to find untested branches. Coverage is a guide, not a goal.
- **Performance check in CI**, so that a change that makes the tool much slower is noticed.
- **Installation and packaging**: CMake `install()` rules and a `.deb` package via CPack, plus
  versioned releases on GitHub.
- **Command-line library**: if the number of options grows, replace the small hand-written argument
  parser with a library such as CLI11.
- **pytest** instead of `unittest` if the Python test suite grows, for clearer output and fixtures.

## 5. Not planned

These were considered and left out because they do not fit a small, focused command-line tool.
They would make sense only as separate projects or with a clear user need.

| Item | Reason |
| --- | --- |
| Live vehicle communication (CAN bus, OBD-II adapters) | Needs hardware access and drivers; the tool analyzes recorded logs |
| Real-time log monitoring | A different kind of tool (a service that watches a stream); reading from standard input in section 1 covers simple pipes |
| Graphical user interface | The command line fits scripts and CI; machine-readable output in section 1 lets other tools visualize results |
| Database integration | Not needed to analyze one file; results can be exported once JSON or CSV output exists |
| Machine learning and predictive maintenance | Needs large labelled datasets and is a research topic of its own |
