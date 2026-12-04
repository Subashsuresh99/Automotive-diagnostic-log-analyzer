#pragma once

#include "diagnostics/core/log_entry.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace diagnostics::core {

/// Optional criteria an entry must meet to be included in the analysis.
/// An unset field means "no filter".
struct AnalysisFilter {
    std::optional<Severity> severity;
    std::optional<std::string> component;
};

/// An ERROR with the same component and message that occurred repeatedly.
struct RecurringError {
    std::string component;
    std::string message;
    std::size_t occurrences = 0;
    std::string firstSeen;
    std::string lastSeen;
};

/// A line that could not be parsed, with its 1-based line number.
struct MalformedLine {
    std::size_t lineNumber = 0;
    std::string reason;
};

/// Aggregated result of analysing one log file. Contains no raw log entries.
struct AnalysisSummary {
    AnalysisFilter filter;
    std::size_t recurrenceThreshold = 0;

    std::size_t validEntries = 0;
    std::size_t malformedEntries = 0;
    /// Valid entries that pass the filter; all counts below refer to these.
    std::size_t matchingEntries = 0;

    std::size_t infoCount = 0;
    std::size_t warnCount = 0;
    std::size_t errorCount = 0;

    /// Sorted by occurrences (highest first), then component, then message.
    std::vector<RecurringError> recurringErrors;
    /// Only the first few malformed lines are kept so memory stays bounded.
    std::vector<MalformedLine> malformedLineSamples;
};

} // namespace diagnostics::core