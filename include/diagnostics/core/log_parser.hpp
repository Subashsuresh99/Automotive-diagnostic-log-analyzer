#pragma once

#include "diagnostics/core/log_entry.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace diagnostics::core {

/// Result of parsing one line: either a valid entry or a reason why the line is malformed.
struct ParseResult {
    std::optional<LogEntry> entry;
    /// Human-readable reason; empty when parsing succeeded.
    std::string error;

    bool isValid() const {
        return entry.has_value();
    }
};

/// Returns true if the line contains only whitespace. Blank lines are skipped, not malformed.
bool isBlankLine(std::string_view line);

/// Returns true for a timestamp of the form YYYY-MM-DDTHH:MM:SS that is a real calendar date.
bool isValidTimestamp(std::string_view text);

/// Parses one line of the form: TIMESTAMP SEVERITY COMPONENT MESSAGE
/// Fields are separated by whitespace; the message is everything after the component.
ParseResult parseLogLine(std::string_view line);

} // namespace diagnostics::core