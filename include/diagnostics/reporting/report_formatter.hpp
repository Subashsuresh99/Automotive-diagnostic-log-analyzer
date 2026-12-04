#pragma once

#include "diagnostics/core/analysis_summary.hpp"

#include <string>

namespace diagnostics::reporting {

/// Formats an analysis summary as a human-readable text report.
/// The output depends only on the summary, so identical input gives identical output.
std::string formatReport(const core::AnalysisSummary& summary);

} // namespace diagnostics::reporting