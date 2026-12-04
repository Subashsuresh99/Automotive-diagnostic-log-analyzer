// Covers FR-03 (severity counts), FR-04 (filters), FR-05 (recurring errors), FR-07 (malformed).

#include "diagnostics/core/log_analyzer.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

using diagnostics::core::AnalysisFilter;
using diagnostics::core::LogAnalyzer;
using diagnostics::core::LogEntry;
using diagnostics::core::Severity;

namespace {

LogEntry makeEntry(Severity severity, const std::string& component, const std::string& message,
                   const std::string& timestamp = "2026-12-04T10:00:00") {
    return LogEntry{timestamp, severity, component, message};
}

} // namespace

TEST(LogAnalyzerTest, EmptyInputGivesZeroCounts) {
    const auto summary = LogAnalyzer().summary();

    EXPECT_EQ(summary.validEntries, 0U);
    EXPECT_EQ(summary.malformedEntries, 0U);
    EXPECT_EQ(summary.matchingEntries, 0U);
    EXPECT_TRUE(summary.recurringErrors.empty());
}

TEST(LogAnalyzerTest, CountsEntriesBySeverity) {
    LogAnalyzer analyzer;
    analyzer.addEntry(makeEntry(Severity::Info, "ECU", "Engine started"));
    analyzer.addEntry(makeEntry(Severity::Warn, "ABS", "Low voltage"));
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));
    analyzer.addEntry(makeEntry(Severity::Error, "BCM", "Door lock fault"));

    const auto summary = analyzer.summary();
    EXPECT_EQ(summary.validEntries, 4U);
    EXPECT_EQ(summary.matchingEntries, 4U);
    EXPECT_EQ(summary.infoCount, 1U);
    EXPECT_EQ(summary.warnCount, 1U);
    EXPECT_EQ(summary.errorCount, 2U);
}

TEST(LogAnalyzerTest, SeverityFilterExcludesOtherLevels) {
    AnalysisFilter filter;
    filter.severity = Severity::Warn;
    LogAnalyzer analyzer(filter);
    analyzer.addEntry(makeEntry(Severity::Info, "ECU", "Engine started"));
    analyzer.addEntry(makeEntry(Severity::Warn, "ABS", "Low voltage"));

    const auto summary = analyzer.summary();
    EXPECT_EQ(summary.validEntries, 2U);
    EXPECT_EQ(summary.matchingEntries, 1U);
    EXPECT_EQ(summary.infoCount, 0U);
    EXPECT_EQ(summary.warnCount, 1U);
}

TEST(LogAnalyzerTest, ComponentFilterIsCaseSensitive) {
    AnalysisFilter filter;
    filter.component = "ECU";
    LogAnalyzer analyzer(filter);
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));
    analyzer.addEntry(makeEntry(Severity::Error, "ecu", "Sensor failure"));
    analyzer.addEntry(makeEntry(Severity::Error, "ABS", "Sensor failure"));

    EXPECT_EQ(analyzer.summary().matchingEntries, 1U);
}

TEST(LogAnalyzerTest, CombinedFiltersMustBothMatch) {
    AnalysisFilter filter;
    filter.severity = Severity::Error;
    filter.component = "ECU";
    LogAnalyzer analyzer(filter);
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));
    analyzer.addEntry(makeEntry(Severity::Warn, "ECU", "Coolant high"));
    analyzer.addEntry(makeEntry(Severity::Error, "ABS", "Timeout"));

    EXPECT_EQ(analyzer.summary().matchingEntries, 1U);
}

TEST(LogAnalyzerTest, SingleErrorIsNotRecurring) {
    LogAnalyzer analyzer;
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));

    EXPECT_TRUE(analyzer.summary().recurringErrors.empty());
}

TEST(LogAnalyzerTest, ErrorAtThresholdIsRecurring) {
    LogAnalyzer analyzer;
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));

    const auto summary = analyzer.summary();
    ASSERT_EQ(summary.recurringErrors.size(), 1U);
    EXPECT_EQ(summary.recurringErrors[0].component, "ECU");
    EXPECT_EQ(summary.recurringErrors[0].message, "Sensor failure");
    EXPECT_EQ(summary.recurringErrors[0].occurrences, 2U);
}

TEST(LogAnalyzerTest, CustomThresholdIsRespected) {
    LogAnalyzer analyzer({}, 3);
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));
    EXPECT_TRUE(analyzer.summary().recurringErrors.empty());

    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));
    EXPECT_EQ(analyzer.summary().recurringErrors.size(), 1U);
}

TEST(LogAnalyzerTest, SameMessageOnDifferentComponentsIsCountedSeparately) {
    LogAnalyzer analyzer;
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));
    analyzer.addEntry(makeEntry(Severity::Error, "ABS", "Sensor failure"));

    EXPECT_TRUE(analyzer.summary().recurringErrors.empty());
}

TEST(LogAnalyzerTest, RepeatedWarningsAreNotRecurringErrors) {
    LogAnalyzer analyzer;
    analyzer.addEntry(makeEntry(Severity::Warn, "ABS", "Low voltage"));
    analyzer.addEntry(makeEntry(Severity::Warn, "ABS", "Low voltage"));

    EXPECT_TRUE(analyzer.summary().recurringErrors.empty());
}

TEST(LogAnalyzerTest, TracksFirstAndLastSeenEvenForUnorderedInput) {
    LogAnalyzer analyzer;
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure", "2026-12-04T10:00:05"));
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure", "2026-12-04T10:00:01"));
    analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure", "2026-12-04T10:00:09"));

    const auto summary = analyzer.summary();
    ASSERT_EQ(summary.recurringErrors.size(), 1U);
    const auto& error = summary.recurringErrors[0];
    EXPECT_EQ(error.firstSeen, "2026-12-04T10:00:01");
    EXPECT_EQ(error.lastSeen, "2026-12-04T10:00:09");
}

TEST(LogAnalyzerTest, SortsRecurringErrorsByCountThenName) {
    LogAnalyzer analyzer;
    for (int i = 0; i < 2; ++i) {
        analyzer.addEntry(makeEntry(Severity::Error, "BCM", "Lock fault"));
        analyzer.addEntry(makeEntry(Severity::Error, "ABS", "Timeout"));
    }
    for (int i = 0; i < 3; ++i) {
        analyzer.addEntry(makeEntry(Severity::Error, "ECU", "Sensor failure"));
    }

    const auto errors = analyzer.summary().recurringErrors;
    ASSERT_EQ(errors.size(), 3U);
    EXPECT_EQ(errors[0].component, "ECU"); // highest count first
    EXPECT_EQ(errors[1].component, "ABS"); // equal counts: alphabetical
    EXPECT_EQ(errors[2].component, "BCM");
}

TEST(LogAnalyzerTest, CountsMalformedLinesButKeepsOnlyLimitedSamples) {
    LogAnalyzer analyzer;
    const std::size_t total = LogAnalyzer::kMaxMalformedSamples + 5;
    for (std::size_t line = 1; line <= total; ++line) {
        analyzer.addMalformedLine(line, "bad line");
    }

    const auto summary = analyzer.summary();
    EXPECT_EQ(summary.malformedEntries, total);
    EXPECT_EQ(summary.malformedLineSamples.size(), LogAnalyzer::kMaxMalformedSamples);
    EXPECT_EQ(summary.malformedLineSamples.front().lineNumber, 1U);
}

TEST(LogAnalyzerTest, RejectsThresholdBelowTwo) {
    EXPECT_THROW(LogAnalyzer({}, 1), std::invalid_argument);
    EXPECT_THROW(LogAnalyzer({}, 0), std::invalid_argument);
}