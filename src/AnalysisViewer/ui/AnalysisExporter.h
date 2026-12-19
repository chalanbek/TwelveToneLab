#pragma once
#include <QString>
#include <vector>
#include "PcCalculator/AnalysisState.h"
#include "PcCalculator/PCResult.h"

namespace AnalysisExporter {

enum class Status { Ok, Empty, WriteFailed };

bool hasContent(const AnalysisState &state, const std::vector<PCResult> &results);

Status exportPdf(const AnalysisState &state, const std::vector<PCResult> &results,
                 const QString &title, const QString &path, QString *error = nullptr);

}
