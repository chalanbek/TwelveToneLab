#include "ProjectFile.h"
#include "PcCalculator/PCProject.h"

#include <QCoreApplication>
#include <QFile>
#include <QSaveFile>

namespace {
constexpr qint64 kMaxProjectSize = 1024LL * 1024 * 1024;

QString text(const char *source){
    return QCoreApplication::translate("ProjectFile", source);
}

void setError(QString *error, const QString &message){
    if(error) *error = message;
}

QString errorText(PCProject::Error error){
    switch(error){
    case PCProject::Error::NotProject:
        return text("Файл не является проектом Twelve Tone Lab.");
    case PCProject::Error::UnsupportedVersion:
        return text("Файл создан в более новой версии программы.");
    case PCProject::Error::Corrupted:
        return text("Файл повреждён.");
    case PCProject::Error::None:
        break;
    }
    return QString();
}
}

namespace ProjectFile {

bool save(const QString &path, const PCSnapshot &snapshot, QString *error){
    const PCBytes bytes = PCProject::serialize(snapshot);
    const qint64 size = static_cast<qint64>(bytes.size());

    QSaveFile file(path);
    file.setDirectWriteFallback(true);
    if(!file.open(QIODevice::WriteOnly)){
        setError(error, file.errorString());
        return false;
    }
    if(file.write(reinterpret_cast<const char *>(bytes.data()), size) != size){
        const QString message = file.errorString();
        file.cancelWriting();
        setError(error, message);
        return false;
    }
    if(!file.commit()){
        setError(error, file.errorString());
        return false;
    }
    return true;
}

std::optional<PCSnapshot> load(const QString &path, QString *error){
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)){
        setError(error, file.errorString());
        return std::nullopt;
    }
    const qint64 size = file.size();
    if(size > kMaxProjectSize){
        setError(error, text("Файл слишком большой."));
        return std::nullopt;
    }

    PCBytes bytes(static_cast<size_t>(size));
    if(size > 0 && file.read(reinterpret_cast<char *>(bytes.data()), size) != size){
        setError(error, file.errorString());
        return std::nullopt;
    }

    PCProject::Error parseError = PCProject::Error::None;
    std::optional<PCSnapshot> snapshot = PCProject::parse(bytes, &parseError);
    if(!snapshot) setError(error, errorText(parseError));
    return snapshot;
}

}
