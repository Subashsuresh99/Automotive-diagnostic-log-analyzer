// Covers FR-01 (log file), FR-04 (filter options), FR-08 (invalid arguments), FR-09 (help).

#include "diagnostics/cli/arguments.hpp"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using diagnostics::cli::Command;
using diagnostics::cli::parseArguments;
using diagnostics::cli::usageText;
using diagnostics::core::Severity;

TEST(ArgumentsTest, AcceptsLogFileOnly) {
    const auto parsed = parseArguments({"vehicle.log"});

    ASSERT_TRUE(parsed.isValid());
    EXPECT_EQ(parsed.command, Command::Analyze);
    EXPECT_EQ(parsed.options.logFilePath, "vehicle.log");
    EXPECT_FALSE(parsed.options.filter.severity.has_value());
    EXPECT_FALSE(parsed.options.filter.component.has_value());
    EXPECT_EQ(parsed.options.recurrenceThreshold, 2U);
}

TEST(ArgumentsTest, AcceptsAllOptionsInAnyOrder) {
    const auto parsed = parseArguments(
        {"--component", "ECU", "vehicle.log", "--severity", "ERROR", "--min-occurrences", "5"});

    ASSERT_TRUE(parsed.isValid());
    EXPECT_EQ(parsed.options.logFilePath, "vehicle.log");
    EXPECT_EQ(parsed.options.filter.severity, Severity::Error);
    EXPECT_EQ(parsed.options.filter.component, "ECU");
    EXPECT_EQ(parsed.options.recurrenceThreshold, 5U);
}

TEST(ArgumentsTest, HelpWinsOverOtherArguments) {
    EXPECT_EQ(parseArguments({"--bogus", "--help"}).command, Command::ShowHelp);
    EXPECT_EQ(parseArguments({"-h"}).command, Command::ShowHelp);
}

TEST(ArgumentsTest, RecognizesVersion) {
    EXPECT_EQ(parseArguments({"--version"}).command, Command::ShowVersion);
}

TEST(ArgumentsTest, RejectsMissingLogFile) {
    const auto parsed = parseArguments({});

    EXPECT_FALSE(parsed.isValid());
    EXPECT_EQ(parsed.error, "missing log file");
}

TEST(ArgumentsTest, RejectsMoreThanOneLogFile) {
    EXPECT_FALSE(parseArguments({"a.log", "b.log"}).isValid());
}

TEST(ArgumentsTest, RejectsUnknownOption) {
    const auto parsed = parseArguments({"--verbose", "vehicle.log"});

    EXPECT_FALSE(parsed.isValid());
    EXPECT_EQ(parsed.error, "unknown option '--verbose'");
}

TEST(ArgumentsTest, RejectsOptionWithoutValue) {
    EXPECT_FALSE(parseArguments({"vehicle.log", "--severity"}).isValid());
    EXPECT_FALSE(parseArguments({"vehicle.log", "--component"}).isValid());
}

TEST(ArgumentsTest, RejectsInvalidSeverity) {
    EXPECT_FALSE(parseArguments({"--severity", "CRITICAL", "vehicle.log"}).isValid());
    EXPECT_FALSE(parseArguments({"--severity", "error", "vehicle.log"}).isValid());
}

TEST(ArgumentsTest, RejectsInvalidThresholds) {
    for (const char* value : {"1", "0", "-3", "abc", "2x", ""}) {
        EXPECT_FALSE(parseArguments({"--min-occurrences", value, "vehicle.log"}).isValid())
            << "value: '" << value << "'";
    }
}

TEST(ArgumentsTest, UsageTextMentionsProgramAndOptions) {
    const auto text = usageText("diagnostic_analyzer");

    EXPECT_NE(text.find("Usage: diagnostic_analyzer"), std::string::npos);
    EXPECT_NE(text.find("--severity"), std::string::npos);
    EXPECT_NE(text.find("--min-occurrences"), std::string::npos);
}