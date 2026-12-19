#pragma once
#include <QString>
#include <functional>
#include "PcCalculator/PdfState.h"

namespace PdfExporter {

enum class Status { Ok, Cancelled, BadSource, WriteFailed };

using Progress = std::function<bool(int done, int total)>;

Status exportPdf(const PdfState &state, const QString &path, QString *error = nullptr,
                 const Progress &progress = Progress());

}
