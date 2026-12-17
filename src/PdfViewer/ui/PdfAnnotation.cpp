#include "PdfAnnotation.h"

#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <algorithm>

namespace {
constexpr qreal kCornerRadius = 8.0;

QFont textFont(int size){
    QFont font;
    font.setPixelSize(size);
    font.setHintingPreference(QFont::PreferNoHinting);
    return font;
}
}

QRectF PdfAnnotation::textRect(const QPointF &topLeft, const QString &text, int size){
    const QFontMetricsF metrics(textFont(size));
    return QRectF(topLeft, QSizeF(metrics.horizontalAdvance(text), metrics.height()));
}

void PdfAnnotation::paint(QPainter &painter) const{
    painter.save();
    if(type == Type::Rectangle){
        const qreal radius = std::min({kCornerRadius, rect.width() / 2, rect.height() / 2});
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(color, size, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawRoundedRect(rect, radius, radius);
    }
    else{
        const QFont font = textFont(size);
        painter.setFont(font);
        painter.setPen(color);
        painter.drawText(QPointF(rect.left(), rect.top() + QFontMetricsF(font).ascent()), text);
    }
    painter.restore();
}

PdfAnnotation PdfAnnotation::fromMark(const PdfMark &mark){
    return {mark.type == PdfMark::Type::Text ? Type::Text : Type::Rectangle,
            mark.page,
            QRectF(mark.x, mark.y, mark.width, mark.height),
            QString::fromStdString(mark.text),
            QColor::fromRgb(mark.color),
            mark.size};
}

PdfMark PdfAnnotation::toMark() const{
    return {type == Type::Text ? PdfMark::Type::Text : PdfMark::Type::Rectangle,
            page, rect.x(), rect.y(), rect.width(), rect.height(),
            text.toStdString(), color.rgb(), size};
}
