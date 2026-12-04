#pragma once

#include "diagnostics/core/analysis_summary.hpp"
#include "diagnostics/core/log_analyzer.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace diagnostics::cli {

/// Settings for one analysis run.
struct Options {
    std::string logFilePath;
    core::AnalysisFilter filter;
    std::size_t recurrenceThreshold = core::LogAnalyzer::kDefaultRecurrenceThreshold;
};

enum class Command { Analyze, ShowHelp, ShowVersion };

/// Result of parsing the command line. `error` is non-empty when the arguments are invalid.
struct ParsedArguments {
    Command command = Command::Analyze;
    Options options;
    std::string error;

    bool isValid() const {
        return error.empty();
    }
};

/// Parses the arguments that follow the program name.
ParsedArguments parseArguments(const std::vector<std::string>& arguments);

/// Returns the help text shown by --help and after usage errors.
std::string usageText(std::string_view programName);

} // namespace diagnostics::cli