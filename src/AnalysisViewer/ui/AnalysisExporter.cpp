#include "AnalysisExporter.h"
#include "PcCalculator/PCMatrix.h"
#include "core/AppSettings.h"

#include <QAbstractTextDocumentLayout>
#include <QColor>
#include <QCoreApplication>
#include <QDate>
#include <QFont>
#include <QGuiApplication>
#include <QList>
#include <QLocale>
#include <QMarginsF>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QSaveFile>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextFrame>
#include <QTextTable>
#include <QTextTableCell>
#include <QTextTableFormat>
#include <algorithm>

namespace {
constexpr int    kResolution   = 300;
constexpr qreal  kBodyPt       = 10.5;
constexpr qreal  kLayoutDpi    = 96.0;
constexpr qreal  kMmPerInch    = 25.4;
constexpr qreal  kMarginSide   = 20.0;
constexpr qreal  kMarginTop    = 18.0;
constexpr qreal  kMarginBottom = 20.0;
constexpr qreal  kFooterOffset = 6.0;
constexpr qreal  kFooterHeight = 6.0;
constexpr qreal  kFooterPt     = 8.0;
constexpr qreal  kGapMargin    = 22.0;
constexpr qreal  kGapFontPt    = 1.0;
constexpr qreal  kMatrixCellMm = 9.0;
constexpr qreal  kMatrixGridMm = 0.4;
constexpr qreal  kMatrixPadMm  = 1.3;

const QColor kAccent(0x3b, 0x5b, 0xdb);
const QColor kMuted(0x6b, 0x72, 0x80);
const QColor kCardFill(0xf3, 0xf5, 0xfb);
const QColor kCardText(0x37, 0x41, 0x51);
const QColor kGridLine(0xd5, 0xdb, 0xef);

qreal dots(qreal mm){
    return mm * kResolution / kMmPerInch;
}

qreal layoutPx(qreal mm){
    return mm * kLayoutDpi / kMmPerInch;
}

QString text(const char *source){
    return QCoreApplication::translate("AnalysisExporter", source);
}

void setError(QString *error, const QString &message){
    if(error) *error = message;
}

const PCResult *findResult(const std::vector<PCResult> &results, int id){
    for(const PCResult &result : results)
        if(result.getId() == id) return &result;
    return nullptr;
}

const AnalysisTextBlock *findText(const AnalysisState &state, int id){
    for(const AnalysisTextBlock &block : state.texts)
        if(block.id == id) return &block;
    return nullptr;
}

QPageSize::PageSizeId pageSizeFromSetting(){
    const QString name = AppSettings::exportPageSize();
    if(name == QLatin1String("A3")) return QPageSize::A3;
    if(name == QLatin1String("A5")) return QPageSize::A5;
    if(name == QLatin1String("Letter")) return QPageSize::Letter;
    if(name == QLatin1String("Legal")) return QPageSize::Legal;
    return QPageSize::A4;
}

QString matrixTypeName(int type){
    if(type < 0 || type > 3) return QString();
    return QString::fromUtf8(PCCalc::mTypesNames[type + 1]);
}

QTextCharFormat charFormat(qreal pointSize = 0.0, bool bold = false, const QColor &color = QColor()){
    QTextCharFormat format;
    if(pointSize > 0.0) format.setFontPointSize(pointSize);
    if(bold) format.setFontWeight(QFont::Bold);
    if(color.isValid()) format.setForeground(color);
    return format;
}

QTextBlockFormat blockFormat(qreal top = 0.0, qreal bottom = 0.0){
    QTextBlockFormat format;
    format.setTopMargin(top);
    format.setBottomMargin(bottom);
    return format;
}

void insertGap(QTextCursor &cursor){
    cursor.movePosition(QTextCursor::End);
    const QTextCharFormat small = charFormat(kGapFontPt);
    cursor.insertBlock(blockFormat(0.0, kGapMargin), small);
    cursor.insertBlock(blockFormat(), small);
}

QTextTable *insertCardTable(QTextCursor &cursor){
    insertGap(cursor);

    QTextTableFormat tableFormat;
    tableFormat.setBorder(0);
    tableFormat.setBorderStyle(QTextFrameFormat::BorderStyle_None);
    tableFormat.setCellPadding(0);
    tableFormat.setCellSpacing(0);
    tableFormat.setMargin(0);
    tableFormat.setWidth(QTextLength(QTextLength::PercentageLength, 100));
    QTextTable *table = cursor.insertTable(1, 1, tableFormat);

    QTextTableCell cell = table->cellAt(0, 0);
    QTextTableCellFormat cellFormat = cell.format().toTableCellFormat();
    cellFormat.setBackground(kCardFill);
    cellFormat.setPadding(layoutPx(3.5));
    cellFormat.setLeftBorder(layoutPx(1.1));
    cellFormat.setLeftBorderStyle(QTextFrameFormat::BorderStyle_Solid);
    cellFormat.setLeftBorderBrush(QBrush(kAccent));
    cell.setFormat(cellFormat);
    return table;
}

QTextTable *insertCard(QTextCursor &cursor, const PCResult &result){
    QTextTable *table = insertCardTable(cursor);
    QTextTableCell cell = table->cellAt(0, 0);

    QTextCursor c = cell.firstCursorPosition();
    c.setBlockFormat(blockFormat());
    c.insertText(text("Нормальная форма"), charFormat(8.0, false, kMuted));

    c.insertBlock(blockFormat(0.0, 6.0), QTextCharFormat());
    c.insertText(QString::fromStdString(result.getNormalForm()), charFormat(17.0, true));

    c.insertBlock(blockFormat(0.0, 2.0), QTextCharFormat());
    c.insertText(text("Номер Форта") + QStringLiteral("  "), charFormat(9.0, false, kMuted));
    c.insertText(QString::fromStdString(result.getForteNumber()), charFormat(11.0, true, kAccent));
    c.insertText(QStringLiteral("        ") + text("Простая форма") + QStringLiteral("  "),
                 charFormat(9.0, false, kMuted));
    c.insertText(QString::fromStdString(result.getPrimeForm()), charFormat(11.0));

    c.insertBlock(blockFormat(), QTextCharFormat());
    c.insertText(text("Вектор интервалов") + QStringLiteral("  "), charFormat(9.0, false, kMuted));
    c.insertText(QString::fromStdString(result.getVector()), charFormat(11.0));

    if(!result.getDesription().empty()){
        c.insertBlock(blockFormat(8.0, 0.0), QTextCharFormat());
        c.insertText(QString::fromStdString(result.getDesription()), charFormat(kBodyPt, false, kCardText));
    }
    return table;
}

QTextTable *insertMatrixCard(QTextCursor &cursor, const AnalysisItem &item){
    QTextTable *table = insertCardTable(cursor);
    QTextTableCell cell = table->cellAt(0, 0);

    PCPitches pitches(item.pcs);
    const PCPitches normalForm = pitches.normalize();

    QTextCursor c = cell.firstCursorPosition();
    c.setBlockFormat(blockFormat());
    c.insertText(text("Тип матрицы"), charFormat(8.0, false, kMuted));

    c.insertBlock(blockFormat(0.0, 6.0), QTextCharFormat());
    c.insertText(matrixTypeName(item.matrixType), charFormat(12.0, true));

    c.insertBlock(blockFormat(0.0, 6.0), QTextCharFormat());
    c.insertText(text("Нормальная форма") + QStringLiteral("  "), charFormat(9.0, false, kMuted));
    c.insertText(QString::fromStdString(normalForm.toString()), charFormat(11.0, true));

    PCMatrix matrix;
    matrix.setType(static_cast<PCCalc::MatrixType>(item.matrixType));
    matrix.calculate(pitches);
    const int n = static_cast<int>(matrix.size());
    if(n == 0) return table;

    c.insertBlock(blockFormat(), QTextCharFormat());

    QTextTableFormat gridFormat;
    gridFormat.setBorder(0);
    gridFormat.setBorderStyle(QTextFrameFormat::BorderStyle_None);
    gridFormat.setCellPadding(layoutPx(kMatrixPadMm));
    gridFormat.setCellSpacing(layoutPx(kMatrixGridMm));
    gridFormat.setMargin(0);
    gridFormat.setBackground(QBrush(kGridLine));
    QList<QTextLength> columns;
    for(int i = 0; i <= n; ++i)
        columns.append(QTextLength(QTextLength::FixedLength, layoutPx(kMatrixCellMm)));
    gridFormat.setColumnWidthConstraints(columns);
    QTextTable *grid = c.insertTable(n + 1, n + 1, gridFormat);

    const PCPitches &x = matrix.getX();
    const PCPitches &y = matrix.getY();
    const PCMatrixData &data = matrix.getMatrixData();
    for(int row = 0; row <= n; ++row){
        for(int column = 0; column <= n; ++column){
            QTextTableCell gridCell = grid->cellAt(row, column);
            const bool caption = row == 0 || column == 0;
            QTextTableCellFormat gridCellFormat = gridCell.format().toTableCellFormat();
            gridCellFormat.setBackground(caption ? kCardFill : QColor(Qt::white));
            gridCell.setFormat(gridCellFormat);

            QTextCursor cellCursor = gridCell.firstCursorPosition();
            QTextBlockFormat centered = blockFormat();
            centered.setAlignment(Qt::AlignCenter);
            cellCursor.setBlockFormat(centered);
            if(row == 0 && column == 0) continue;
            if(row == 0)
                cellCursor.insertText(QString::number(x[column - 1]), charFormat(10.0, true, kAccent));
            else if(column == 0)
                cellCursor.insertText(QString::number(y[row - 1]), charFormat(10.0, true, kAccent));
            else
                cellCursor.insertText(
                    QString::number(data[static_cast<size_t>(row - 1)][static_cast<size_t>(column - 1)]),
                    charFormat(10.0));
        }
    }
    return table;
}

void insertMarkdown(QTextCursor &cursor, const QString &markdown, const QFont &font){
    insertGap(cursor);
    QTextDocument source;
    source.setDefaultFont(font);
    source.setMarkdown(markdown);
    cursor.insertFragment(QTextDocumentFragment(&source));
}
}

namespace AnalysisExporter {

bool hasContent(const AnalysisState &state, const std::vector<PCResult> &results){
    for(const AnalysisItem &item : state.canvas){
        if(item.type == AnalysisItem::Type::Matrix) return true;
        if(item.type == AnalysisItem::Type::Result ? findResult(results, item.refId) != nullptr
                                                   : findText(state, item.refId) != nullptr)
            return true;
    }
    return false;
}

Status exportPdf(const AnalysisState &state, const std::vector<PCResult> &results,
                 const QString &title, const QString &path, QString *error){
    if(!hasContent(state, results)){
        setError(error, text("На полотне анализа нет блоков."));
        return Status::Empty;
    }

    QSaveFile file(path);
    file.setDirectWriteFallback(true);
    if(!file.open(QIODevice::WriteOnly)){
        setError(error, file.errorString());
        return Status::WriteFailed;
    }

    QPdfWriter writer(&file);
    writer.setResolution(kResolution);
    writer.setPageSize(QPageSize(pageSizeFromSetting()));
    writer.setPageMargins(QMarginsF(0, 0, 0, 0));
    writer.setCreator(QCoreApplication::applicationName());
    writer.setTitle(title.isEmpty() ? text("Анализ") : title);

    const qreal pageWidth = writer.width();
    const qreal pageHeight = writer.height();
    const qreal marginSide = dots(kMarginSide);
    const qreal marginTop = dots(kMarginTop);
    const qreal marginBottom = dots(kMarginBottom);
    const qreal contentWidth = pageWidth - 2 * marginSide;
    const qreal contentHeight = pageHeight - marginTop - marginBottom;

    QFont bodyFont = QGuiApplication::font();
    bodyFont.setPointSizeF(kBodyPt);

    QTextDocument document;
    document.documentLayout()->setPaintDevice(&writer);
    document.setDefaultFont(bodyFont);
    document.setDocumentMargin(0);
    document.setPageSize(QSizeF(contentWidth, contentHeight));

    QTextCursor cursor(&document);
    cursor.setBlockFormat(blockFormat(0.0, 2.0));
    cursor.insertText(title.isEmpty() ? text("Анализ") : text("Анализ: %1").arg(title),
                      charFormat(22.0, true));
    cursor.insertBlock(blockFormat(), QTextCharFormat());
    cursor.insertText(QStringLiteral("%1 · %2").arg(QCoreApplication::applicationName(),
                                                    QLocale().toString(QDate::currentDate(), QLocale::ShortFormat)),
                      charFormat(9.5, false, kMuted));

    std::vector<QTextTable *> cards;
    for(const AnalysisItem &item : state.canvas){
        if(item.type == AnalysisItem::Type::Result){
            if(const PCResult *result = findResult(results, item.refId))
                cards.push_back(insertCard(cursor, *result));
        }
        else if(item.type == AnalysisItem::Type::Matrix)
            cards.push_back(insertMatrixCard(cursor, item));
        else if(const AnalysisTextBlock *block = findText(state, item.refId)){
            if(!block->text.empty())
                insertMarkdown(cursor, QString::fromStdString(block->text), bodyFont);
        }
    }

    QAbstractTextDocumentLayout *layout = document.documentLayout();
    for(QTextTable *card : cards){
        const QRectF rect = layout->frameBoundingRect(card);
        const bool split = static_cast<int>(rect.top() / contentHeight)
                        != static_cast<int>((rect.bottom() - 1.0) / contentHeight);
        if(!split || rect.height() >= contentHeight) continue;
        QTextTableFormat format = card->format();
        format.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
        card->setFormat(format);
    }

    QPainter painter;
    if(!painter.begin(&writer)){
        file.cancelWriting();
        setError(error, text("Не удалось начать запись PDF."));
        return Status::WriteFailed;
    }

    const int pages = std::max(1, document.pageCount());
    QFont footerFont = bodyFont;
    footerFont.setPointSizeF(kFooterPt);
    const bool showFooter = AppSettings::exportFooter();
    bool failed = false;
    for(int page = 0; page < pages; ++page){
        if(page > 0 && !writer.newPage()){
            failed = true;
            break;
        }

        painter.save();
        painter.translate(marginSide, marginTop - page * contentHeight);
        document.drawContents(&painter, QRectF(0, page * contentHeight, contentWidth, contentHeight));
        painter.restore();

        if(showFooter){
            painter.save();
            painter.setFont(footerFont);
            painter.setPen(kMuted);
            const QRectF footer(marginSide, pageHeight - marginBottom + dots(kFooterOffset),
                                contentWidth, dots(kFooterHeight));
            painter.drawText(footer, Qt::AlignLeft | Qt::AlignVCenter, title);
            painter.drawText(footer, Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("%1 / %2").arg(page + 1).arg(pages));
            painter.restore();
        }
    }
    painter.end();

    if(failed){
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
