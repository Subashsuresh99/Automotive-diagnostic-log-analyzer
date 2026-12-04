#include "diagnostics/core/log_parser.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <utility>

namespace diagnostics::core {
namespace {

constexpr std::string_view kWhitespace = " \t\r\n";
constexpr std::size_t kTimestampLength = 19; // YYYY-MM-DDTHH:MM:SS
constexpr std::size_t kMaxQuotedLength = 32; // keeps error messages short for garbage input

std::string_view trim(std::string_view text) {
    const auto first = text.find_first_not_of(kWhitespace);
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(kWhitespace);
    return text.substr(first, last - first + 1);
}

/// Removes and returns the next whitespace-separated token from `rest`.
std::string_view takeToken(std::string_view& rest) {
    const auto start = rest.find_first_not_of(kWhitespace);
    if (start == std::string_view::npos) {
        rest = {};
        return {};
    }
    rest.remove_prefix(start);
    const auto token = rest.substr(0, rest.find_first_of(kWhitespace));
    rest.remove_prefix(token.size());
    return token;
}

bool isDigits(std::string_view text) {
    return !text.empty() && std::all_of(text.begin(), text.end(), [](char character) {
        return std::isdigit(static_cast<unsigned char>(character)) != 0;
    });
}

int toNumber(std::string_view digits) {
    int value = 0;
    for (const char digit : digits) {
        value = value * 10 + (digit - '0');
    }
    return value;
}

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month) {
    constexpr int kDaysPerMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return kDaysPerMonth[month - 1];
}

bool isValidComponent(std::string_view text) {
    return std::all_of(text.begin(), text.end(), [](char character) {
        return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_' ||
               character == '-';
    });
}

/// Quotes a token for an error message, shortening very long input.
std::string quoted(std::string_view token) {
    if (token.size() > kMaxQuotedLength) {
        return "'" + std::string(token.substr(0, kMaxQuotedLength)) + "...'";
    }
    return "'" + std::string(token) + "'";
}

ParseResult failure(std::string reason) {
    ParseResult result;
    result.error = std::move(reason);
    return result;
}

} // namespace

bool isBlankLine(std::string_view line) {
    return trim(line).empty();
}

bool isValidTimestamp(std::string_view text) {
    if (text.size() != kTimestampLength || text[4] != '-' || text[7] != '-' || text[10] != 'T' ||
        text[13] != ':' || text[16] != ':') {
        return false;
    }

    const auto year = text.substr(0, 4);
    const auto month = text.substr(5, 2);
    const auto day = text.substr(8, 2);
    const auto hour = text.substr(11, 2);
    const auto minute = text.substr(14, 2);
    const auto second = text.substr(17, 2);
    for (const auto part : {year, month, day, hour, minute, second}) {
        if (!isDigits(part)) {
            return false;
        }
    }

    const int monthValue = toNumber(month);
    if (monthValue < 1 || monthValue > 12) {
        return false;
    }
    const int dayValue = toNumber(day);
    if (dayValue < 1 || dayValue > daysInMonth(toNumber(year), monthValue)) {
        return false;
    }
    return toNumber(hour) <= 23 && toNumber(minute) <= 59 && toNumber(second) <= 59;
}

ParseResult parseLogLine(std::string_view line) {
    std::string_view rest = line;
    const auto timestamp = takeToken(rest);
    const auto severityText = takeToken(rest);
    const auto component = takeToken(rest);
    const auto message = trim(rest);

    if (timestamp.empty() || severityText.empty() || component.empty() || message.empty()) {
        return failure("missing field; expected TIMESTAMP SEVERITY COMPONENT MESSAGE");
    }
    if (!isValidTimestamp(timestamp)) {
        return failure("invalid timestamp " + quoted(timestamp));
    }
    const auto severity = severityFromString(severityText);
    if (!severity) {
        return failure("unknown severity " + quoted(severityText));
    }
    if (!isValidComponent(component)) {
        return failure("invalid component name " + quoted(component));
    }

    ParseResult result;
    result.entry =
        LogEntry{std::string(timestamp), *severity, std::string(component), std::string(message)};
    return result;
}

} // namespace diagnostics::core