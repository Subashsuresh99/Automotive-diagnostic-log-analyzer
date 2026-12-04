#include "diagnostics/core/log_entry.hpp"

#include <gtest/gtest.h>

using diagnostics::core::Severity;
using diagnostics::core::severityFromString;
using diagnostics::core::toString;

TEST(SeverityTest, ConvertsSupportedLevels) {
    EXPECT_EQ(severityFromString("INFO"), Severity::Info);
    EXPECT_EQ(severityFromString("WARN"), Severity::Warn);
    EXPECT_EQ(severityFromString("ERROR"), Severity::Error);
}

TEST(SeverityTest, RejectsUnknownAndLowerCaseLevels) {
    EXPECT_FALSE(severityFromString("FATAL").has_value());
    EXPECT_FALSE(severityFromString("error").has_value());
    EXPECT_FALSE(severityFromString("").has_value());
}

TEST(SeverityTest, RoundTripsThroughText) {
    for (const auto severity : {Severity::Info, Severity::Warn, Severity::Error}) {
        EXPECT_EQ(severityFromString(toString(severity)), severity);
    }
}