#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace diagnostics::core {

/// Severity levels supported by the documented log format.
enum class Severity { Info, Warn, Error };

/// Converts the text used in log files ("INFO", "WARN", "ERROR") to a Severity.
/// Matching is case-sensitive because the documented format uses upper case only.
std::optional<Severity> severityFromString(std::string_view text);

/// Returns the text used for a severity in log files and reports.
std::string_view toString(Severity severity);

/// One successfully parsed and validated log line.
struct LogEntry {
    /// ISO 8601 timestamp, e.g. "2026-12-04T10:00:01". Kept as text because the fixed-width
    /// format sorts chronologically, so no date library is needed.
    std::string timestamp;
    Severity severity = Severity::Info;
    /// Vehicle component or ECU name, e.g. "ECU", "ABS", "BCM".
    std::string component;
    /// Free-text description; may contain spaces.
    std::string message;
};

} // namespace diagnostics::core