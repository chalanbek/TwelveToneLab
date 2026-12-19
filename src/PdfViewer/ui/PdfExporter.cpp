#include "PdfExporter.h"
#include "PdfAnnotation.h"

#include <QBuffer>
#include <QByteArray>
#include <QCoreApplication>
#include <QFileInfo>
#include <QImage>
#include <QMarginsF>
#include <QPageSize>
#include <QPainter>
#include <QPdfDocument>
#include <QPdfWriter>
#include <QSaveFile>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
constexpr int   kResolution = 300;
constexpr qreal kPointsPerInch = 72.0;
constexpr qreal kMaxImageSide = 6000.0;

QSizeF pagePoints(const QPdfDocument &document, int page){
#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
    return document.pagePointSize(page);
#else
    return document.pageSize(page);
#endif
}

void setError(QString *error, const QString &message){
    if(error) *error = message;
}

QString text(const char *source){
    return QCoreApplication::translate("PdfExporter", source);
}
}

namespace PdfExporter {

Status exportPdf(const PdfState &state, const QString &path, QString *error, const Progress &progress){
    if(!state.data || state.data->empty()){
        setError(error, text("В документе нет PDF."));
        return Status::BadSource;
    }

    QByteArray bytes(reinterpret_cast<const char *>(state.data->data()), static_cast<qsizetype>(state.data->size()));
    QBuffer buffer(&bytes);
    if(!buffer.open(QIODevice::ReadOnly)){
        setError(error, text("Не удалось прочитать исходный PDF."));
        return Status::BadSource;
    }
    QPdfDocument document;
    document.load(&buffer);
    const int pageCount = document.status() == QPdfDocument::Status::Ready ? document.pageCount() : 0;
    if(pageCount <= 0){
        setError(error, text("Не удалось открыть исходный PDF."));
        return Status::BadSource;
    }

    std::vector<std::vector<PdfAnnotation>> annotations(static_cast<size_t>(pageCount));
    for(const PdfMark &mark : state.marks)
        if(mark.page >= 0 && mark.page < pageCount)
            annotations[static_cast<size_t>(mark.page)].push_back(PdfAnnotation::fromMark(mark));

    QSaveFile file(path);
    file.setDirectWriteFallback(true);
    if(!file.open(QIODevice::WriteOnly)){
        setError(error, file.errorString());
        return Status::WriteFailed;
    }

    const qreal dotsPerPoint = kResolution / kPointsPerInch;
    bool cancelled = false;
    bool painted = true;
    {
        QPdfWriter writer(&file);
        writer.setResolution(kResolution);
        writer.setPageMargins(QMarginsF(0, 0, 0, 0));
        writer.setCreator(QCoreApplication::applicationName());
        const QString title = QFileInfo(QString::fromStdString(state.path)).completeBaseName();
        if(!title.isEmpty()) writer.setTitle(title);
        writer.setPageSize(QPageSize(pagePoints(document, 0), QPageSize::Point));

        QPainter painter;
        if(!painter.begin(&writer)){
            file.cancelWriting();
            setError(error, text("Не удалось начать запись PDF."));
            return Status::WriteFailed;
        }

        if(progress && !progress(0, pageCount)) cancelled = true;

        for(int page = 0; page < pageCount && !cancelled; ++page){
            const QSizeF size = pagePoints(document, page);
            if(page > 0){
                writer.setPageSize(QPageSize(size, QPageSize::Point));
                if(!writer.newPage()){
                    painted = false;
                    break;
                }
            }

            const qreal imageScale = std::min(dotsPerPoint, kMaxImageSide / std::max(size.width(), size.height()));
            const QSize imageSize(std::max(1, qRound(size.width() * imageScale)),
                                  std::max(1, qRound(size.height() * imageScale)));
            QImage flat(imageSize, QImage::Format_RGB32);
            flat.fill(Qt::white);
            {
                QPainter flatPainter(&flat);
                flatPainter.drawImage(QPoint(0, 0), document.render(page, imageSize));
            }

            painter.setRenderHint(QPainter::SmoothPixmapTransform);
            painter.drawImage(QRectF(0, 0, size.width() * dotsPerPoint, size.height() * dotsPerPoint), flat);

            painter.save();
            painter.setRenderHint(QPainter::Antialiasing);
            painter.scale(dotsPerPoint, dotsPerPoint);
            for(const PdfAnnotation &annotation : annotations[static_cast<size_t>(page)])
                annotation.paint(painter);
            painter.restore();

            if(progress && !progress(page + 1, pageCount)) cancelled = true;
        }
        painter.end();
    }

    if(cancelled){
        file.cancelWriting();
        return Status::Cancelled;
    }
    if(!painted){
        file.cancelWriting();
        setError(error, text("Не удалось добавить страницу в PDF."));
        return Status::WriteFailed;
    }
    if(!file.commit()){
        setError(error, file.errorString());
        return Status::WriteFailed;
    }
    return Status::Ok;
}

}
