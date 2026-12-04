// Covers FR-06 (readable summary report) and NFR-09 (deterministic output).

#include "diagnostics/reporting/report_formatter.hpp"

#include <gtest/gtest.h>

#include <string>

using diagnostics::core::AnalysisSummary;
using diagnostics::core::Severity;
using diagnostics::reporting::formatReport;

namespace {

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

AnalysisSummary makeSummary() {
    AnalysisSummary summary;
    summary.recurrenceThreshold = 2;
    summary.validEntries = 5;
    summary.matchingEntries = 5;
    summary.infoCount = 2;
    summary.warnCount = 1;
    summary.errorCount = 2;
    return summary;
}

} // namespace

TEST(ReportFormatterTest, ShowsCountsAndDefaultFilters) {
    const auto report = formatReport(makeSummary());

    EXPECT_TRUE(contains(report, "Diagnostic Analysis Report"));
    EXPECT_TRUE(contains(report, "Severity  : all"));
    EXPECT_TRUE(contains(report, "Component : all"));
    EXPECT_TRUE(contains(report, "Valid     : 5"));
    EXPECT_TRUE(contains(report, "INFO  : 2"));
    EXPECT_TRUE(contains(report, "WARN  : 1"));
    EXPECT_TRUE(contains(report, "ERROR : 2"));
}

TEST(ReportFormatterTest, ShowsActiveFilters) {
    auto summary = makeSummary();
    summary.filter.severity = Severity::Error;
    summary.filter.component = "ECU";

    const auto report = formatReport(summary);
    EXPECT_TRUE(contains(report, "Severity  : ERROR"));
    EXPECT_TRUE(contains(report, "Component : ECU"));
}

TEST(ReportFormatterTest, SaysNoneWhenThereAreNoRecurringErrors) {
    const auto report = formatReport(makeSummary());

    EXPECT_TRUE(contains(report, "Recurring errors (2 or more occurrences)\n  none"));
}

TEST(ReportFormatterTest, ListsRecurringErrors) {
    auto summary = makeSummary();
    summary.recurringErrors.push_back(
        {"ECU", "Sensor failure", 3, "2026-12-04T10:00:03", "2026-12-04T10:00:08"});

    const auto report = formatReport(summary);
    EXPECT_TRUE(contains(report, "Count  Component"));
    EXPECT_TRUE(contains(report, "ECU"));
    EXPECT_TRUE(contains(report, "Sensor failure"));
    EXPECT_TRUE(contains(report, "2026-12-04T10:00:03"));
    EXPECT_TRUE(contains(report, "2026-12-04T10:00:08"));
}

TEST(ReportFormatterTest, OmitsMalformedSectionWhenEverythingParsed) {
    EXPECT_FALSE(contains(formatReport(makeSummary()), "Malformed lines"));
}

TEST(ReportFormatterTest, ListsMalformedLinesAndSaysWhenTruncated) {
    auto summary = makeSummary();
    summary.malformedEntries = 12;
    summary.malformedLineSamples.push_back({4, "unknown severity 'FATAL'"});

    const auto report = formatReport(summary);
    EXPECT_TRUE(contains(report, "Malformed lines (showing first 1 of 12)"));
    EXPECT_TRUE(contains(report, "Line 4: unknown severity 'FATAL'"));
}

TEST(ReportFormatterTest, IsDeterministic) {
    const auto summary = makeSummary();
    EXPECT_EQ(formatReport(summary), formatReport(summary));
}