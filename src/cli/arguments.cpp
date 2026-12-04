#include "diagnostics/cli/arguments.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <string>
#include <system_error>
#include <utility>

namespace diagnostics::cli {
namespace {

bool contains(const std::vector<std::string>& arguments, std::string_view wanted) {
    return std::find(arguments.begin(), arguments.end(), wanted) != arguments.end();
}

ParsedArguments failure(std::string message) {
    ParsedArguments result;
    result.error = std::move(message);
    return result;
}

bool parseThreshold(const std::string& text, std::size_t& value) {
    const char* begin = text.data();
    const char* end = text.data() + text.size();
    const auto [position, errorCode] = std::from_chars(begin, end, value);
    return errorCode == std::errc() && position == end;
}

} // namespace

ParsedArguments parseArguments(const std::vector<std::string>& arguments) {
    // Help and version win over everything else, like in most command-line tools.
    if (contains(arguments, "-h") || contains(arguments, "--help")) {
        ParsedArguments result;
        result.command = Command::ShowHelp;
        return result;
    }
    if (contains(arguments, "--version")) {
        ParsedArguments result;
        result.command = Command::ShowVersion;
        return result;
    }

    ParsedArguments result;
    Options& options = result.options;

    for (std::size_t index = 0; index < arguments.size(); ++index) {
        const std::string& argument = arguments[index];
        const bool takesValue = argument == "--severity" || argument == "--component" ||
                                argument == "--min-occurrences";

        if (takesValue && index + 1 >= arguments.size()) {
            return failure("option " + argument + " requires a value");
        }

        if (argument == "--severity") {
            const std::string& value = arguments[++index];
            const auto severity = core::severityFromString(value);
            if (!severity) {
                return failure("invalid severity '" + value + "' (expected INFO, WARN or ERROR)");
            }
            options.filter.severity = severity;
        } else if (argument == "--component") {
            const std::string& value = arguments[++index];
            if (value.empty()) {
                return failure("component name must not be empty");
            }
            options.filter.component = value;
        } else if (argument == "--min-occurrences") {
            const std::string& value = arguments[++index];
            std::size_t threshold = 0;
            if (!parseThreshold(value, threshold) || threshold < 2) {
                return failure("invalid value '" + value +
                               "' for --min-occurrences (expected a whole number of 2 or more)");
            }
            options.recurrenceThreshold = threshold;
        } else if (argument.size() > 1 && argument.front() == '-') {
            return failure("unknown option '" + argument + "'");
        } else if (!options.logFilePath.empty()) {
            return failure("only one log file can be analyzed at a time");
        } else {
            options.logFilePath = argument;
        }
    }

    if (options.logFilePath.empty()) {
        return failure("missing log file");
    }
    return result;
}

std::string usageText(std::string_view programName) {
    const std::string name(programName);
    return "Usage: " + name +
           " [options] <log-file>\n"
           "\n"
           "Analyzes an automotive diagnostic log and prints a summary report.\n"
           "Each log line has the format: TIMESTAMP SEVERITY COMPONENT MESSAGE\n"
           "  e.g. 2026-12-04T10:00:03 ERROR ECU Sensor failure\n"
           "\n"
           "Options:\n"
           "  --severity <LEVEL>       Only include entries with this severity (INFO/WARN/ERROR)\n"
           "  --component <NAME>       Only include entries from this component (e.g. ECU)\n"
           "  --min-occurrences <N>    Occurrences needed to report a recurring error (default 2)\n"
           "  -h, --help               Show this help and exit\n"
           "  --version                Show the version and exit\n"
           "\n"
           "Exit codes:\n"
           "  0  analysis completed\n"
           "  1  the log file could not be read\n"
           "  2  invalid command-line arguments\n";
}

} // namespace diagnostics::cli