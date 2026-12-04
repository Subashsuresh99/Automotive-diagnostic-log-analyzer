#include "diagnostics/core/log_entry.hpp"

namespace diagnostics::core {

std::optional<Severity> severityFromString(std::string_view text) {
    if (text == "INFO") {
        return Severity::Info;
    }
    if (text == "WARN") {
        return Severity::Warn;
    }
    if (text == "ERROR") {
        return Severity::Error;
    }
    return std::nullopt;
}

std::string_view toString(Severity severity) {
    switch (severity) {
    case Severity::Info:
        return "INFO";
    case Severity::Warn:
        return "WARN";
    case Severity::Error:
        return "ERROR";
    }
    return "UNKNOWN";
}

} // namespace diagnostics::core