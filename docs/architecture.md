# Software Architecture

## 1. Architecture Overview

The Automotive Diagnostic Log Analyzer follows a lightweight modular architecture based on separation of concerns and single responsibility.

The application is divided into command-line handling, core diagnostic processing and report formatting.

The architecture aims to keep the codebase understandable, maintainable and independently testable without introducing unnecessary abstraction.

## 2. Design Objectives

- Clear separation of responsibilities.
- Minimal coupling between modules.
- Independent testing of core functionality.
- Predictable application behavior.
- Straightforward extension of existing functionality.
- Minimal external runtime dependencies.

## 3. Application Components

### Application Entry Point

Location: `src/main.cpp`

Responsibilities:

- Coordinate application execution.
- Initialize the required components.
- Open and read the input file.
- Pass individual log lines to the parser.
- Forward valid entries to the analyzer.
- Handle operational errors and application exit codes.
- Display the formatted analysis report.

The entry point does not implement parsing or statistical analysis logic.

### Command-Line Interface

Location: `src/cli/`

Responsibilities:

- Parse command-line arguments.
- Validate supported options.
- Provide help and usage information.
- Return validated application settings.

### Core Processing

Location: `src/core/`

The core processing module contains the diagnostic logic.

**Log Parser**

- Parse individual log lines.
- Validate the documented input format.
- Convert valid input into structured log entries.
- Identify malformed input.

**Log Analyzer**

- Apply optional severity and component filters.
- Maintain diagnostic severity counts.
- Identify recurring errors.
- Aggregate analysis results without storing every log entry.

The core modules do not depend on command-line arguments, file paths or terminal output.

### Reporting

Location: `src/reporting/`

Responsibilities:

- Convert structured analysis results into human-readable reports.
- Maintain consistent output formatting.
- Produce deterministic results.

The reporting module does not perform diagnostic analysis.

## 4. Domain Models

### LogEntry

Represents a valid diagnostic log entry containing:

- Timestamp.
- Severity.
- Component.
- Message.

### Severity

Represents supported diagnostic levels:

- INFO
- WARN
- ERROR

An enumerated type prevents unsupported severity values from entering the core analysis logic.

### AnalysisSummary

Represents aggregated analysis results, including:

- The filters and the recurrence threshold that were used.
- Valid and malformed entry counts.
- Number of entries matching the selected filters.
- Severity counts for matching entries.
- Recurring errors, each with its count and first and last timestamp.
- Line number and reason for up to 10 malformed lines.

## 5. Data Flow

1. The user provides an input file and optional filters.
2. The CLI module validates the arguments.
3. The application opens the input file.
4. Blank lines are skipped; every other line is passed to the log parser.
5. Valid entries are passed to the analyzer.
6. Malformed lines are counted and processing continues.
7. The completed analysis summary is passed to the report formatter.
8. The formatted report is displayed in the terminal.

## 6. Repository Organization

| Directory | Responsibility |
|---|---|
| `src/cli/` | Command-line argument handling |
| `src/core/` | Parsing and diagnostic analysis |
| `src/reporting/` | Report formatting |
| `include/diagnostics/` | Module interfaces and domain models |
| `tests/unit/` | C++ unit tests |
| `tests/component/` | Python component tests |
| `tests/fixtures/` | Controlled test input files |
| `data/` | Sample log for users and a sample converted from real OBD-II data |
| `tools/` | Converter for the real OBD-II dataset (data preparation, not part of the application) |
| `docs/` | Requirements and design documentation |
| `.github/workflows/` | Continuous integration configuration |

## 7. Dependency Rules

- Core processing must not depend on CLI or reporting modules.
- Reporting depends on analysis result models, not analyzer implementation details.
- CLI argument handling must not perform diagnostic processing.
- Application orchestration is handled by the entry point.
- Header files expose only the interfaces required by other components.

Circular dependencies should be avoided.

## 8. Error Handling

Expected input and operational errors must be handled explicitly.

Malformed log entries are recoverable errors and do not terminate processing.

Missing input files, file-reading failures and invalid command-line arguments are application-level errors.

The application provides meaningful error messages and appropriate exit codes.

## 9. Testing Strategy

### Unit Testing

C++ unit tests verify individual modules independently, including:

- Valid and malformed log parsing.
- Severity conversion.
- Filtering behavior.
- Diagnostic aggregation.
- Recurring error detection.
- Argument validation.
- Report formatting.

### Component Testing

Python component tests execute the compiled application and verify:

- Command-line behavior.
- Output correctness.
- File-processing behavior.
- Error messages.
- Exit codes.
- Conversion of the real OBD-II dataset and analysis of the converted sample.

Tests should cover normal, boundary and failure scenarios.

In CI, all tests run with GCC and Clang, with warnings treated as errors and with
AddressSanitizer and UndefinedBehaviorSanitizer enabled.

## 10. Maintainability Guidelines

- Use descriptive names.
- Keep functions focused on a single responsibility.
- Prefer composition over unnecessary inheritance.
- Use standard C++ facilities where appropriate.
- Apply RAII and const correctness.
- Avoid duplicated logic and unnecessary global state.
- Maintain consistent formatting.
- Document design decisions and non-obvious behavior.
- Update relevant tests and documentation when behavior changes.

## 11. Architectural Trade-offs

A modular command-line application was selected instead of a larger framework-based architecture.

This reduces implementation complexity and external dependencies while keeping the main processing components independently testable.

The initial release deliberately avoids plugin systems, databases, graphical interfaces and complex design patterns. These would increase maintenance effort without addressing the current project requirements.