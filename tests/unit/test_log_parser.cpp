// Covers FR-02 (parse fields) and FR-07 (detect malformed entries).

#include "diagnostics/core/log_parser.hpp"

#include <gtest/gtest.h>

#include <string>

using diagnostics::core::isBlankLine;
using diagnostics::core::isValidTimestamp;
using diagnostics::core::parseLogLine;
using diagnostics::core::Severity;

TEST(LogParserTest, ParsesValidLine) {
    const auto result = parseLogLine("2026-12-04T10:00:03 ERROR ECU Sensor failure");

    ASSERT_TRUE(result.isValid());
    EXPECT_EQ(result.entry->timestamp, "2026-12-04T10:00:03");
    EXPECT_EQ(result.entry->severity, Severity::Error);
    EXPECT_EQ(result.entry->component, "ECU");
    EXPECT_EQ(result.entry->message, "Sensor failure");
    EXPECT_TRUE(result.error.empty());
}

TEST(LogParserTest, KeepsSpacesInsideMessageButTrimsTheEnds) {
    const auto result = parseLogLine("  2026-12-04T10:00:03\tWARN  ABS   Low  voltage on bus  \r");

    ASSERT_TRUE(result.isValid());
    EXPECT_EQ(result.entry->component, "ABS");
    EXPECT_EQ(result.entry->message, "Low  voltage on bus");
}

TEST(LogParserTest, AcceptsComponentNamesWithDigitsUnderscoreAndDash) {
    EXPECT_TRUE(parseLogLine("2026-12-04T10:00:03 INFO ECU_2-front Started").isValid());
}

TEST(LogParserTest, RejectsLineWithMissingMessage) {
    const auto result = parseLogLine("2026-12-04T10:00:03 ERROR ECU");

    EXPECT_FALSE(result.isValid());
    EXPECT_NE(result.error.find("missing field"), std::string::npos);
}

TEST(LogParserTest, RejectsEmptyLine) {
    EXPECT_FALSE(parseLogLine("").isValid());
}

TEST(LogParserTest, RejectsUnknownSeverityAndNamesIt) {
    const auto result = parseLogLine("2026-12-04T10:00:03 FATAL ECU Sensor failure");

    EXPECT_FALSE(result.isValid());
    EXPECT_EQ(result.error, "unknown severity 'FATAL'");
}

TEST(LogParserTest, RejectsInvalidTimestamp) {
    const auto result = parseLogLine("yesterday ERROR ECU Sensor failure");

    EXPECT_FALSE(result.isValid());
    EXPECT_EQ(result.error, "invalid timestamp 'yesterday'");
}

TEST(LogParserTest, RejectsComponentWithSpecialCharacters) {
    EXPECT_FALSE(parseLogLine("2026-12-04T10:00:03 INFO EC$U Started").isValid());
}

TEST(LogParserTest, ShortensVeryLongTokensInErrorMessages) {
    const std::string longToken(200, 'x');
    const auto result = parseLogLine(longToken + " ERROR ECU Sensor failure");

    EXPECT_FALSE(result.isValid());
    EXPECT_LT(result.error.size(), 80U);
}

TEST(TimestampTest, AcceptsValidTimestamps) {
    EXPECT_TRUE(isValidTimestamp("2026-12-04T10:00:03"));
    EXPECT_TRUE(isValidTimestamp("2026-01-31T00:00:00"));
    EXPECT_TRUE(isValidTimestamp("2026-12-31T23:59:59"));
}

TEST(TimestampTest, HandlesLeapYears) {
    EXPECT_TRUE(isValidTimestamp("2028-02-29T12:00:00"));  // divisible by 4
    EXPECT_FALSE(isValidTimestamp("2026-02-29T12:00:00")); // not a leap year
    EXPECT_FALSE(isValidTimestamp("2100-02-29T12:00:00")); // century, not leap
    EXPECT_TRUE(isValidTimestamp("2000-02-29T12:00:00"));  // divisible by 400
}

TEST(TimestampTest, RejectsOutOfRangeValues) {
    EXPECT_FALSE(isValidTimestamp("2026-13-01T10:00:00"));
    EXPECT_FALSE(isValidTimestamp("2026-00-01T10:00:00"));
    EXPECT_FALSE(isValidTimestamp("2026-04-31T10:00:00"));
    EXPECT_FALSE(isValidTimestamp("2026-12-04T24:00:00"));
    EXPECT_FALSE(isValidTimestamp("2026-12-04T10:60:00"));
    EXPECT_FALSE(isValidTimestamp("2026-12-04T10:00:60"));
}

TEST(TimestampTest, RejectsWrongLayout) {
    EXPECT_FALSE(isValidTimestamp("2026-12-04 10:00:03"));
    EXPECT_FALSE(isValidTimestamp("2026-12-4T10:00:03"));
    EXPECT_FALSE(isValidTimestamp("2026-12-04T10:00:03Z"));
    EXPECT_FALSE(isValidTimestamp("abcd-12-04T10:00:03"));
}

TEST(BlankLineTest, DetectsWhitespaceOnlyLines) {
    EXPECT_TRUE(isBlankLine(""));
    EXPECT_TRUE(isBlankLine("  \t\r"));
    EXPECT_FALSE(isBlankLine(" x "));
}