#include "RecentFiles.h"

#include <QDir>
#include <QSettings>

namespace {
constexpr const char *kKey = "recentFiles/paths";
constexpr int kMaxCount = 12;

QStringList load(){
    return QSettings().value(QLatin1String(kKey)).toStringList();
}

void store(const QStringList &list){
    QSettings().setValue(QLatin1String(kKey), list);
}
}

namespace RecentFiles {

QStringList paths(){
    return load();
}

void add(const QString &path){
    const QString clean = QDir::cleanPath(path);
    QStringList list = load();
    list.removeAll(clean);
    list.prepend(clean);
    while(list.size() > kMaxCount) list.removeLast();
    store(list);
}

void remove(const QString &path){
    QStringList list = load();
    list.removeAll(QDir::cleanPath(path));
    store(list);
}

void clear(){
    store(QStringList());
}

}
