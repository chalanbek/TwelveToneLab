#pragma once
#include <QColor>
#include <QRectF>
#include <QString>
#include "PcCalculator/PdfState.h"

class QPainter;

enum class PdfTool { Pan, Rectangle, NormalForm, PrimeForm, ForteNumber, IcVector };

struct PdfAnnotation {
    enum class Type { Rectangle, Text };

    Type type = Type::Rectangle;
    int page = 0;
    QRectF rect;
    QString text;
    QColor color;
    int size = 1;

    static QRectF textRect(const QPointF &topLeft, const QString &text, int size);
    void paint(QPainter &painter) const;
    static PdfAnnotation fromMark(const PdfMark &mark);
    PdfMark toMark() const;
};
