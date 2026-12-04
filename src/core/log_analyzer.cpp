#include "diagnostics/core/log_analyzer.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace diagnostics::core {

LogAnalyzer::LogAnalyzer(AnalysisFilter filter, std::size_t recurrenceThreshold) {
    if (recurrenceThreshold < 2) {
        throw std::invalid_argument("recurrence threshold must be at least 2");
    }
    counters_.filter = std::move(filter);
    counters_.recurrenceThreshold = recurrenceThreshold;
}

void LogAnalyzer::addEntry(const LogEntry& entry) {
    ++counters_.validEntries;
    if (!matchesFilter(entry)) {
        return;
    }

    ++counters_.matchingEntries;
    switch (entry.severity) {
    case Severity::Info:
        ++counters_.infoCount;
        break;
    case Severity::Warn:
        ++counters_.warnCount;
        break;
    case Severity::Error:
        ++counters_.errorCount;
        recordError(entry);
        break;
    }
}

void LogAnalyzer::addMalformedLine(std::size_t lineNumber, std::string reason) {
    ++counters_.malformedEntries;
    if (counters_.malformedLineSamples.size() < kMaxMalformedSamples) {
        counters_.malformedLineSamples.push_back({lineNumber, std::move(reason)});
    }
}

AnalysisSummary LogAnalyzer::summary() const {
    AnalysisSummary result = counters_;

    for (const auto& [key, statistics] : errorFaults_) {
        if (statistics.occurrences >= counters_.recurrenceThreshold) {
            result.recurringErrors.push_back({key.first, key.second, statistics.occurrences,
                                              statistics.firstSeen, statistics.lastSeen});
        }
    }

    // The map is already ordered by component and message, so a stable sort by count keeps
    // the output deterministic for equal counts.
    std::stable_sort(result.recurringErrors.begin(), result.recurringErrors.end(),
                     [](const RecurringError& left, const RecurringError& right) {
                         return left.occurrences > right.occurrences;
                     });
    return result;
}

bool LogAnalyzer::matchesFilter(const LogEntry& entry) const {
    const auto& filter = counters_.filter;
    if (filter.severity && entry.severity != *filter.severity) {
        return false;
    }
    if (filter.component && entry.component != *filter.component) {
        return false;
    }
    return true;
}

void LogAnalyzer::recordError(const LogEntry& entry) {
    auto& statistics = errorFaults_[{entry.component, entry.message}];
    ++statistics.occurrences;

    // ISO 8601 timestamps compare correctly as text, even if the log is not in time order.
    if (statistics.firstSeen.empty() || entry.timestamp < statistics.firstSeen) {
        statistics.firstSeen = entry.timestamp;
    }
    if (entry.timestamp > statistics.lastSeen) {
        statistics.lastSeen = entry.timestamp;
    }
}

} // namespace diagnostics::core