#pragma once
#include <QString>
#include <optional>
#include "PcCalculator/PCSnapshot.h"

namespace ProjectFile {
bool save(const QString &path, const PCSnapshot &snapshot, QString *error = nullptr);
std::optional<PCSnapshot> load(const QString &path, QString *error = nullptr);
}
