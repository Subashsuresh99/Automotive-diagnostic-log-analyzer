# Contributing

This guide explains how the project is organized, how to set up a development environment, how to
build and test, and which conventions to follow when you change the code. For what the tool does
and how to use it, see [README.md](README.md).

## 1. Development setup

You need Linux, a C++17 compiler (GCC or Clang), CMake 3.20 or newer, Python 3.8 or newer and
clang-format. On Ubuntu or Debian:

```bash
sudo apt update
sudo apt install -y build-essential cmake git python3 clang-format
```

Clone, build and run all tests:

```bash
git clone https://github.com/Subashsuresh99/Automotive-diagnostic-log-analyzer.git
cd Automotive-diagnostic-log-analyzer
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The first configure downloads GoogleTest 1.15.2, so it needs internet access.

Before opening a pull request, also run the strict build that CI uses. It treats warnings as
errors and enables AddressSanitizer and UndefinedBehaviorSanitizer:

```bash
cmake -S . -B build-asan -DDIAGNOSTICS_ENABLE_SANITIZERS=ON -DDIAGNOSTICS_WARNINGS_AS_ERRORS=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

Build folders (`build/`, `build-*/`) are ignored by Git.

## 2. How the code is organized

The code is split into three modules plus a thin entry point. Each module has its headers in
`include/diagnostics/<module>/`, its sources in `src/<module>/` and its own CMake library.

| Module | Folder | Responsibility | CMake target |
| --- | --- | --- | --- |
| core | `src/core/` | Log entry model, parsing one line, aggregating entries into a summary | `diagnostics_core` |
| cli | `src/cli/` | Turning command-line arguments into validated options, help text | `diagnostics_cli` |
| reporting | `src/reporting/` | Turning a summary into the text report | `diagnostics_reporting` |
| entry point | `src/main.cpp` | Reading the file line by line, calling the modules, printing, exit codes | `diagnostic_analyzer` |

Dependencies point in one direction only:

```
            main.cpp
           /        \
         cli      reporting
           \        /
             core
```

- `core` must not include anything from `cli` or `reporting`.
- Only `main.cpp` reads files and writes to the console. Modules return values; they never print
  or exit. This keeps every module testable without files or a terminal.

How one line travels through the program:

1. `main.cpp` reads the next line and skips it if it is blank.
2. `parseLogLine()` (`core/log_parser`) returns a `ParseResult`: either a `LogEntry` or a reason.
3. Valid entries go to `LogAnalyzer::addEntry()`; malformed lines go to `addMalformedLine()` with
   their line number.
4. After the last line, `LogAnalyzer::summary()` returns an `AnalysisSummary`.
5. `formatReport()` (`reporting/report_formatter`) turns it into text, and `main.cpp` prints it.

More background is in [docs/architecture.md](docs/architecture.md).

Other folders:

| Folder | Content |
| --- | --- |
| `tests/unit/` | C++ unit tests (GoogleTest), one test file per source file |
| `tests/component/` | Python tests that run the built program |
| `tests/fixtures/` | Small input files with known expected results, used by the tests |
| `data/` | Sample log for users and a sample converted from real OBD-II data |
| `tools/` | `convert_obd_dataset.py`, the converter for the real dataset (see [data/README.md](data/README.md)) |
| `docs/` | Requirements (with traceability to tests) and architecture |
| `.github/workflows/` | CI: GCC and Clang, warnings as errors, sanitizers, all tests |

## 3. Coding conventions

### Language and style

- C++17, standard library only. Do not add runtime dependencies without a strong reason.
- Formatting is defined by `.clang-format` and is not discussed in reviews. Format before you
  commit:

  ```bash
  clang-format -i $(git ls-files '*.cpp' '*.hpp')
  clang-format --dry-run --Werror $(git ls-files '*.cpp' '*.hpp')
  ```

- Code must compile without warnings (`-Wall -Wextra -Wpedantic -Wshadow`).

### Naming

| Kind | Style | Example |
| --- | --- | --- |
| Types (classes, structs, enums) | PascalCase | `LogAnalyzer`, `ParseResult` |
| Functions and variables | camelCase | `parseLogLine`, `lineNumber` |
| Constants | `k` + PascalCase | `kMaxMalformedSamples` |
| Private member variables | camelCase + trailing `_` | `counters_` |
| Files | snake_case | `log_analyzer.cpp` |
| Namespaces | follow the folder | `diagnostics::core` |

### Design rules

- **Expected problems are return values, not exceptions.** Bad log lines and bad user input are
  normal; they are reported through `ParseResult` and `ParsedArguments` with a clear message.
  Exceptions are only for programming errors (for example a recurrence threshold below 2 passed
  to `LogAnalyzer`).
- **Error messages name the bad value**, for example `unknown severity 'FATAL'`, so users can fix
  their input.
- **Keep memory independent of file size.** The analyzer keeps counters, not log lines. Do not
  store all entries.
- **Keep output deterministic.** Use ordered containers or stable sorting so that the same input
  always gives the same report.
- Take read-only text as `std::string_view`, mark functions `const` where they do not change
  state, and name constants instead of using bare numbers.
- Every public function in a header has a short `///` comment saying what it does.
- Each header starts with `#pragma once`. In a `.cpp` file, include its own header first, then
  other project or library headers, then standard library headers.

### Exit codes

Exit codes are part of the command-line interface and are relied on by scripts. They are defined
in `src/main.cpp`, listed in the help text and documented in `docs/requirements.md`:
`0` analysis completed, `1` file could not be read, `2` invalid arguments. Do not change them
without updating all three places and the tests.

## 4. Testing

Every change in behavior needs a test. There are two kinds:

| | Unit tests | Component tests |
| --- | --- | --- |
| Language | C++ (GoogleTest) | Python (`unittest`, standard library only) |
| Location | `tests/unit/test_<source file>.cpp` | `tests/component/test_*.py` |
| Tests | One module, called directly, no files | The built program: output, error messages, exit codes |

Guidelines:

- Name tests after what they check: `TEST(LogParserTest, RejectsUnknownSeverityAndNamesIt)`.
- Cover the normal case, the boundaries (for example exactly 1 and exactly 2 occurrences) and bad
  input.
- Put new input files in `tests/fixtures/`. Keep them small and make every line serve a purpose.
- New unit test files must be added to the `unit_tests` target in `CMakeLists.txt`. New Python test
  files are found automatically if their name starts with `test_`.
- Component tests find the program through the `DIAGNOSTIC_ANALYZER_BIN` environment variable,
  which CTest sets. Run by hand, they use `build/diagnostic_analyzer`.

Running a subset:

```bash
ctest --test-dir build -R LogParserTest --output-on-failure           # tests matching a name
./build/unit_tests --gtest_filter='LogAnalyzerTest.*'                 # GoogleTest directly
python3 -m unittest discover -s tests/component -v                    # all Python tests
python3 -m unittest discover -s tests/component -k test_missing_file  # one Python test
```

When a requirement changes, update the traceability table in `docs/requirements.md` as well.

## 5. Common changes

**Add a command-line option**

1. Add the field to `Options` and parse it in `parseArguments()` (`src/cli/arguments.cpp`).
2. Add it to `usageText()`.
3. Use it in `src/main.cpp` or pass it to the module that needs it.
4. Add unit tests in `tests/unit/test_arguments.cpp` and a component test in
   `tests/component/test_cli.py`.
5. Document it in `README.md` and `docs/requirements.md`.

**Change what counts as a valid log line**

1. Change `parseLogLine()` or its helpers in `src/core/log_parser.cpp`.
2. Add tests for the new valid and invalid cases in `tests/unit/test_log_parser.cpp`.
3. Update the input format sections in `docs/requirements.md` and `README.md`.

**Add another output format (for example JSON)**

1. Add a new formatter next to `report_formatter` in `src/reporting/` that takes an
   `AnalysisSummary`.
2. Choose the format with a new option (see above). The parser and analyzer do not change.

## 6. Commits and pull requests

Commit messages use the form `type: what changed`, in lower case, without a full stop:

| Type | Use for |
| --- | --- |
| `feat` | New behavior |
| `fix` | Bug fix |
| `test` | Tests only |
| `docs` | Documentation only |
| `build` | CMake or build settings |
| `ci` | GitHub Actions |
| `refactor` | Code change without behavior change |
| `style` | Formatting only |
| `chore` | Repository housekeeping |

Keep each commit to one logical change that builds and passes the tests.

Before opening a pull request, check:

- [ ] `cmake --build build` shows no warnings.
- [ ] `ctest --test-dir build --output-on-failure` passes.
- [ ] The sanitizer build (section 1) passes.
- [ ] `clang-format --dry-run --Werror $(git ls-files '*.cpp' '*.hpp')` passes.
- [ ] New behavior has tests; changed behavior has updated tests.
- [ ] `README.md` and `docs/requirements.md` are updated if users or requirements are affected.

CI runs the build and all tests with GCC and Clang for every pull request.
