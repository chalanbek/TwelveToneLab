#pragma once
#include <QSettings>
#include <QString>
#include <algorithm>

namespace AppSettings {

inline int zoomLevel(){
    return std::max(0, QSettings().value(QStringLiteral("ui/zoomLevel"), 2).toInt());
}
inline void setZoomLevel(int level){
    QSettings().setValue(QStringLiteral("ui/zoomLevel"), level);
}

inline int recentFilesLimit(){
    return std::clamp(QSettings().value(QStringLiteral("files/recentLimit"), 12).toInt(), 0, 30);
}
inline void setRecentFilesLimit(int value){
    QSettings().setValue(QStringLiteral("files/recentLimit"), value);
}

inline bool autosaveEnabled(){
    return QSettings().value(QStringLiteral("files/autosaveEnabled"), false).toBool();
}
inline void setAutosaveEnabled(bool value){
    QSettings().setValue(QStringLiteral("files/autosaveEnabled"), value);
}

inline int autosaveMinutes(){
    return std::clamp(QSettings().value(QStringLiteral("files/autosaveMinutes"), 5).toInt(), 1, 60);
}
inline void setAutosaveMinutes(int value){
    QSettings().setValue(QStringLiteral("files/autosaveMinutes"), value);
}

inline int historyLimit(){
    return std::clamp(QSettings().value(QStringLiteral("edit/historyLimit"), 100).toInt(), 10, 1000);
}
inline void setHistoryLimit(int value){
    QSettings().setValue(QStringLiteral("edit/historyLimit"), value);
}

inline int defaultMatrixType(){
    return std::clamp(QSettings().value(QStringLiteral("edit/defaultMatrixType"), -1).toInt(), -1, 3);
}
inline void setDefaultMatrixType(int value){
    QSettings().setValue(QStringLiteral("edit/defaultMatrixType"), value);
}

inline bool expandMatrices(){
    return QSettings().value(QStringLiteral("analysis/expandMatrices"), false).toBool();
}
inline void setExpandMatrices(bool value){
    QSettings().setValue(QStringLiteral("analysis/expandMatrices"), value);
}

inline QString exportPageSize(){
    return QSettings().value(QStringLiteral("export/pageSize"), QStringLiteral("A4")).toString();
}
inline void setExportPageSize(const QString &value){
    QSettings().setValue(QStringLiteral("export/pageSize"), value);
}

inline bool exportFooter(){
    return QSettings().value(QStringLiteral("export/footer"), true).toBool();
}
inline void setExportFooter(bool value){
    QSettings().setValue(QStringLiteral("export/footer"), value);
}

inline void resetAll(){
    QSettings settings;
    for(const char *key : {"ui/zoomLevel", "files/recentLimit", "files/autosaveEnabled", "files/autosaveMinutes",
                           "edit/historyLimit", "edit/defaultMatrixType", "analysis/expandMatrices",
                           "export/pageSize", "export/footer"})
        settings.remove(QLatin1String(key));
}

}
