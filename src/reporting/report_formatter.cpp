#include "diagnostics/reporting/report_formatter.hpp"

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <string>

namespace diagnostics::reporting {
namespace {

void writeFilters(std::ostream& out, const core::AnalysisFilter& filter) {
    out << "Filters\n";
    out << "  Severity  : " << (filter.severity ? core::toString(*filter.severity) : "all") << '\n';
    out << "  Component : " << filter.component.value_or("all") << "\n\n";
}

void writeEntryCounts(std::ostream& out, const core::AnalysisSummary& summary) {
    out << "Entries\n";
    out << "  Valid     : " << summary.validEntries << '\n';
    out << "  Malformed : " << summary.malformedEntries << '\n';
    out << "  Matching  : " << summary.matchingEntries << "\n\n";

    out << "Severity counts (matching entries)\n";
    out << "  INFO  : " << summary.infoCount << '\n';
    out << "  WARN  : " << summary.warnCount << '\n';
    out << "  ERROR : " << summary.errorCount << "\n\n";
}

void writeRecurringErrors(std::ostream& out, const core::AnalysisSummary& summary) {
    out << "Recurring errors (" << summary.recurrenceThreshold << " or more occurrences)\n";
    if (summary.recurringErrors.empty()) {
        out << "  none\n\n";
        return;
    }

    std::size_t componentWidth = std::string("Component").size();
    for (const auto& error : summary.recurringErrors) {
        componentWidth = std::max(componentWidth, error.component.size());
    }

    out << "  " << std::left << std::setw(7) << "Count" << std::setw(componentWidth + 2)
        << "Component" << std::setw(21) << "First seen" << std::setw(21) << "Last seen"
        << "Message\n";
    for (const auto& error : summary.recurringErrors) {
        out << "  " << std::left << std::setw(7) << error.occurrences
            << std::setw(componentWidth + 2) << error.component << std::setw(21) << error.firstSeen
            << std::setw(21) << error.lastSeen << error.message << '\n';
    }
    out << '\n';
}

void writeMalformedLines(std::ostream& out, const core::AnalysisSummary& summary) {
    if (summary.malformedEntries == 0) {
        return;
    }
    out << "Malformed lines";
    if (summary.malformedLineSamples.size() < summary.malformedEntries) {
        out << " (showing first " << summary.malformedLineSamples.size() << " of "
            << summary.malformedEntries << ")";
    }
    out << '\n';
    for (const auto& line : summary.malformedLineSamples) {
        out << "  Line " << line.lineNumber << ": " << line.reason << '\n';
    }
    out << '\n';
}

} // namespace

std::string formatReport(const core::AnalysisSummary& summary) {
    std::ostringstream out;
    out << "Diagnostic Analysis Report\n";
    out << "==========================\n\n";
    writeFilters(out, summary.filter);
    writeEntryCounts(out, summary);
    writeRecurringErrors(out, summary);
    writeMalformedLines(out, summary);
    return out.str();
}

} // namespace diagnostics::reporting