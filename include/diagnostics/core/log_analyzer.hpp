#pragma once

#include "diagnostics/core/analysis_summary.hpp"
#include "diagnostics/core/log_entry.hpp"

#include <cstddef>
#include <map>
#include <string>
#include <utility>

namespace diagnostics::core {

/// Aggregates log entries one at a time, so a file never has to be loaded into memory.
class LogAnalyzer {
  public:
    static constexpr std::size_t kDefaultRecurrenceThreshold = 2;
    static constexpr std::size_t kMaxMalformedSamples = 10;

    /// @throws std::invalid_argument if recurrenceThreshold is less than 2.
    explicit LogAnalyzer(AnalysisFilter filter = {},
                         std::size_t recurrenceThreshold = kDefaultRecurrenceThreshold);

    void addEntry(const LogEntry& entry);
    void addMalformedLine(std::size_t lineNumber, std::string reason);

    /// Builds the summary of everything added so far. Can be called at any time.
    AnalysisSummary summary() const;

  private:
    struct FaultStatistics {
        std::size_t occurrences = 0;
        std::string firstSeen;
        std::string lastSeen;
    };
    /// (component, message) identifies a fault.
    using FaultKey = std::pair<std::string, std::string>;

    bool matchesFilter(const LogEntry& entry) const;
    void recordError(const LogEntry& entry);

    AnalysisSummary counters_;
    std::map<FaultKey, FaultStatistics> errorFaults_;
};

} // namespace diagnostics::core