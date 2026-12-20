#pragma once
#include <QStringList>

namespace RecentFiles {
QStringList paths();
void add(const QString &path);
void remove(const QString &path);
void clear();
void trim();
}
