// Entry point: connects the CLI, core and reporting modules and owns all file and console I/O.
// It contains no parsing or analysis logic, so that logic stays testable on its own.

#include "diagnostics/cli/arguments.hpp"
#include "diagnostics/core/log_analyzer.hpp"
#include "diagnostics/core/log_parser.hpp"
#include "diagnostics/reporting/report_formatter.hpp"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#ifndef DIAGNOSTICS_VERSION
#define DIAGNOSTICS_VERSION "unknown"
#endif

namespace {

// Exit codes are part of the command-line contract and are documented in README.md.
constexpr int kExitSuccess = 0;
constexpr int kExitFileError = 1;
constexpr int kExitUsageError = 2;

constexpr const char* kProgramName = "diagnostic_analyzer";

int analyzeFile(const diagnostics::cli::Options& options) {
    namespace fs = std::filesystem;

    std::error_code errorCode;
    if (!fs::exists(options.logFilePath, errorCode)) {
        std::cerr << "error: log file not found: " << options.logFilePath << '\n';
        return kExitFileError;
    }
    if (fs::is_directory(options.logFilePath, errorCode)) {
        std::cerr << "error: path is a directory, not a log file: " << options.logFilePath << '\n';
        return kExitFileError;
    }

    std::ifstream input(options.logFilePath);
    if (!input) {
        std::cerr << "error: cannot open log file: " << options.logFilePath << '\n';
        return kExitFileError;
    }

    diagnostics::core::LogAnalyzer analyzer(options.filter, options.recurrenceThreshold);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (diagnostics::core::isBlankLine(line)) {
            continue;
        }
        auto result = diagnostics::core::parseLogLine(line);
        if (result.isValid()) {
            analyzer.addEntry(*result.entry);
        } else {
            analyzer.addMalformedLine(lineNumber, std::move(result.error));
        }
    }

    if (input.bad()) {
        std::cerr << "error: failed while reading log file: " << options.logFilePath << '\n';
        return kExitFileError;
    }

    std::cout << diagnostics::reporting::formatReport(analyzer.summary());
    return kExitSuccess;
}

} // namespace

int main(int argc, char* argv[]) {
    const std::vector<std::string> arguments(argv + 1, argv + argc);
    const auto parsed = diagnostics::cli::parseArguments(arguments);

    if (!parsed.isValid()) {
        std::cerr << "error: " << parsed.error << "\n\n"
                  << diagnostics::cli::usageText(kProgramName);
        return kExitUsageError;
    }

    switch (parsed.command) {
    case diagnostics::cli::Command::ShowHelp:
        std::cout << diagnostics::cli::usageText(kProgramName);
        return kExitSuccess;
    case diagnostics::cli::Command::ShowVersion:
        std::cout << kProgramName << ' ' << DIAGNOSTICS_VERSION << '\n';
        return kExitSuccess;
    case diagnostics::cli::Command::Analyze:
        return analyzeFile(parsed.options);
    }
    return kExitUsageError;
}