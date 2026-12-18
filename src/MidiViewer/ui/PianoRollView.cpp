#include "PianoRollView.h"
#include "MidiViewer/MidiSelection.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace {
constexpr int    kGutter       = 46;
constexpr int    kRuler        = 26;
constexpr int    kRightMargin  = 16;
constexpr int    kHandleHit    = 6;
constexpr int    kMinDrag      = 3;
constexpr int    kScrollStep   = 30;
constexpr int    kAutoScroll   = 8;
constexpr double kMaxRowHeight = 18.0;
constexpr double kMaxScale     = 4000.0;
constexpr double kZoomStep     = 1.25;
constexpr double kMinSpan      = 0.001;
constexpr double kDimOpacity   = 0.38;
constexpr double kMinTickGap   = 80.0;

const char *const kPalette[] = {
    "#6c8cff", "#ff7b7b", "#5fd38d", "#ffb454", "#c58bff", "#4dd0e1", "#f78fb3", "#d4e157"
};

constexpr double kTickSteps[] = {0.05, 0.1, 0.25, 0.5, 1, 2, 5, 10, 15, 30, 60, 120, 300, 600, 1800, 3600};

constexpr const char *kScrollBarStyle = R"QSS(
QScrollBar:horizontal { background: #14161b; height: 10px; margin: 0; }
QScrollBar::handle { background: #2a2e38; border-radius: 5px; min-width: 30px; }
QScrollBar::handle:hover { background: #353b47; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
)QSS";

bool isBlackKey(int pitch){
    const int pc = pitch % 12;
    return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

QString clock(double seconds, int decimals){
    const long long total = std::llround(std::fmax(seconds, 0.0) * 1000.0);
    const long long hours = total / 3600000;
    const long long minutes = total / 60000 % 60;
    const long long secs = total / 1000 % 60;
    QString text = hours > 0
        ? QStringLiteral("%1:%2:%3").arg(hours).arg(minutes, 2, 10, QLatin1Char('0')).arg(secs, 2, 10, QLatin1Char('0'))
        : QStringLiteral("%1:%2").arg(minutes).arg(secs, 2, 10, QLatin1Char('0'));
    if(decimals > 0){
        const int fraction = static_cast<int>(total % 1000) / (decimals == 1 ? 100 : 10);
        text += QLatin1Char('.') + QStringLiteral("%1").arg(fraction, decimals, 10, QLatin1Char('0'));
    }
    return text;
}
}

PianoRollView::PianoRollView(QWidget *parent)
    : QAbstractScrollArea(parent)
{
    setFrameShape(QFrame::NoFrame);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    horizontalScrollBar()->setStyleSheet(QString::fromLatin1(kScrollBarStyle));
    horizontalScrollBar()->setSingleStep(kScrollStep);
    viewport()->setMouseTracking(true);
    setMinimumHeight(170);
}

QColor PianoRollView::trackColor(int index){
    constexpr int count = static_cast<int>(sizeof(kPalette) / sizeof(kPalette[0]));
    return QColor(QString::fromLatin1(kPalette[((index % count) + count) % count]));
}

void PianoRollView::setSong(const MidiSong *song){
    m_song = song;
    m_tracks.clear();
    m_maxLength.clear();
    m_from = m_to = 0.0;
    m_fit = true;
    m_hasNotes = false;
    if(song){
        for(const MidiTrack &track : song->tracks){
            double longest = 0.0;
            for(const MidiNote &note : track.notes) longest = std::max(longest, note.end - note.start);
            m_maxLength.push_back(longest);
        }
    }
    updateLayout();
    horizontalScrollBar()->setValue(0);
    viewport()->update();
}

void PianoRollView::setTracks(const std::vector<int> &tracks){
    m_tracks = tracks;
    updatePitchRange();
    viewport()->update();
}

void PianoRollView::setRange(double from, double to){
    m_from = clampTime(from);
    m_to = clampTime(to);
    viewport()->update();
}

void PianoRollView::setPlayhead(double time){
    const double previous = m_playhead;
    m_playhead = time < 0.0 ? -1.0 : clampTime(time);
    if(m_playhead >= 0.0 && previous >= 0.0 && m_drag == Drag::None){
        const double edge = viewport()->width() - kRightMargin;
        const bool wasVisible = timeToX(previous) >= kGutter && timeToX(previous) <= edge;
        if(wasVisible && timeToX(m_playhead) > edge)
            horizontalScrollBar()->setValue(horizontalScrollBar()->value()
                + static_cast<int>(std::lround(timeToX(m_playhead) - kGutter - plotWidth() * 0.2)));
    }
    viewport()->update();
}

void PianoRollView::zoomIn(){
    setScale(m_scale * kZoomStep, kGutter + plotWidth() / 2);
}

void PianoRollView::zoomOut(){
    setScale(m_scale / kZoomStep, kGutter + plotWidth() / 2);
}

void PianoRollView::fitAll(){
    m_fit = true;
    updateLayout();
    horizontalScrollBar()->setValue(0);
    viewport()->update();
}

double PianoRollView::duration() const{
    return m_song && m_song->duration > 0.0 ? m_song->duration : 1.0;
}

double PianoRollView::plotWidth() const{
    return std::max(1, viewport()->width() - kGutter);
}

double PianoRollView::fitScale() const{
    return std::max(0.01, (plotWidth() - kRightMargin) / duration());
}

double PianoRollView::timeToX(double time) const{
    return kGutter + time * m_scale - horizontalScrollBar()->value();
}

double PianoRollView::xToTime(double x) const{
    return (x - kGutter + horizontalScrollBar()->value()) / m_scale;
}

double PianoRollView::clampTime(double time) const{
    return std::clamp(time, 0.0, duration());
}

QRectF PianoRollView::plotRect() const{
    return QRectF(kGutter, kRuler, plotWidth(), std::max(1, viewport()->height() - kRuler));
}

double PianoRollView::rowHeight() const{
    const int rows = m_maxPitch - m_minPitch + 3;
    return std::min(kMaxRowHeight, plotRect().height() / rows);
}

double PianoRollView::pitchY(int pitch) const{
    const int rows = m_maxPitch - m_minPitch + 3;
    const double rowH = rowHeight();
    const double top = kRuler + (plotRect().height() - rowH * rows) / 2.0;
    return top + (m_maxPitch + 1 - pitch) * rowH;
}

void PianoRollView::updateLayout(){
    if(m_fit) m_scale = fitScale();
    const double content = duration() * m_scale + kRightMargin;
    horizontalScrollBar()->setPageStep(static_cast<int>(plotWidth()));
    horizontalScrollBar()->setRange(0, std::max(0, static_cast<int>(std::ceil(content - plotWidth()))));
}

void PianoRollView::updatePitchRange(){
    m_hasNotes = false;
    int low = 127;
    int high = 0;
    if(m_song){
        for(int index : m_tracks){
            if(index < 0 || index >= static_cast<int>(m_song->tracks.size())) continue;
            const MidiTrack &track = m_song->tracks[static_cast<std::size_t>(index)];
            if(track.isDrums()) continue;
            for(const MidiNote &note : track.notes){
                low = std::min(low, note.pitch);
                high = std::max(high, note.pitch);
                m_hasNotes = true;
            }
        }
    }
    if(!m_hasNotes) return;
    m_minPitch = low;
    m_maxPitch = std::max(high, low + 11);
}

void PianoRollView::setScale(double scale, double anchorX){
    const double anchorTime = xToTime(anchorX);
    m_scale = std::clamp(scale, fitScale(), kMaxScale);
    m_fit = m_scale <= fitScale() * 1.0001;
    updateLayout();
    horizontalScrollBar()->setValue(static_cast<int>(std::lround(anchorTime * m_scale - (anchorX - kGutter))));
    viewport()->update();
}

void PianoRollView::drawNotes(QPainter &painter, double opacity){
    const double t0 = xToTime(kGutter);
    const double t1 = xToTime(viewport()->width());
    const double rowH = rowHeight();
    painter.setPen(Qt::NoPen);
    painter.setOpacity(opacity);

    for(int index : m_tracks){
        if(index < 0 || index >= static_cast<int>(m_song->tracks.size())) continue;
        const MidiTrack &track = m_song->tracks[static_cast<std::size_t>(index)];
        if(track.isDrums()) continue;

        const double earliest = t0 - m_maxLength[static_cast<std::size_t>(index)];
        auto it = std::lower_bound(track.notes.begin(), track.notes.end(), earliest,
                                   [](const MidiNote &note, double value){ return note.start < value; });
        painter.setBrush(trackColor(index));
        for(; it != track.notes.end() && it->start <= t1; ++it){
            if(it->end < t0) continue;
            const double x0 = timeToX(it->start);
            const double width = std::max(1.5, timeToX(it->end) - x0);
            const QRectF rect(x0, pitchY(it->pitch) + 0.5, width, std::max(2.0, rowH - 1.0));
            if(width < 4.0) painter.drawRect(rect);
            else painter.drawRoundedRect(rect, 2.0, 2.0);
        }
    }
    painter.setOpacity(1.0);
}

void PianoRollView::drawGrid(QPainter &painter){
    const QRectF plot = plotRect();
    const double rowH = rowHeight();

    for(int pitch = m_minPitch - 1; pitch <= m_maxPitch + 1; ++pitch){
        const double y = pitchY(pitch);
        if(isBlackKey(pitch)) painter.fillRect(QRectF(plot.left(), y, plot.width(), rowH), QColor(0, 0, 0, 55));
        if(pitch % 12 == 0){
            painter.setPen(QPen(QColor(QStringLiteral("#2f3440")), 1));
            painter.drawLine(QPointF(plot.left(), y + rowH), QPointF(plot.right(), y + rowH));
        }
    }

    double step = kTickSteps[sizeof(kTickSteps) / sizeof(kTickSteps[0]) - 1];
    for(double candidate : kTickSteps)
        if(candidate * m_scale >= kMinTickGap){
            step = candidate;
            break;
        }
    painter.setPen(QPen(QColor(255, 255, 255, 18), 1));
    const long long first = static_cast<long long>(std::floor(xToTime(kGutter) / step));
    for(long long k = std::max(0LL, first);; ++k){
        const double x = timeToX(static_cast<double>(k) * step);
        if(x > viewport()->width() || static_cast<double>(k) * step > duration()) break;
        if(x >= kGutter) painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
    }
}

void PianoRollView::drawSelection(QPainter &painter){
    const QRectF plot = plotRect();
    const QColor accent(QStringLiteral("#6c8cff"));
    const double x0 = timeToX(m_from);
    const double x1 = timeToX(m_to);

    QColor tint = accent;
    tint.setAlpha(34);
    painter.fillRect(QRectF(x0, plot.top(), x1 - x0, plot.height()), tint);
}

void PianoRollView::drawPlayhead(QPainter &painter){
    if(m_playhead < 0.0) return;
    const double x = timeToX(m_playhead);
    if(x < kGutter || x > viewport()->width()) return;
    const QColor color(QStringLiteral("#ffd166"));
    painter.setPen(QPen(color, 1.5));
    painter.drawLine(QPointF(x, kRuler), QPointF(x, viewport()->height()));
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    const QPointF head[3] = {QPointF(x - 5, kRuler - 9), QPointF(x + 5, kRuler - 9), QPointF(x, kRuler - 1)};
    painter.drawPolygon(head, 3);
}

void PianoRollView::drawRuler(QPainter &painter){
    const QColor accent(QStringLiteral("#6c8cff"));
    const int width = viewport()->width();
    painter.fillRect(QRect(0, 0, width, kRuler), QColor(QStringLiteral("#1c1f26")));

    const double x0 = timeToX(m_from);
    const double x1 = timeToX(m_to);
    QColor band = accent;
    band.setAlpha(60);
    painter.fillRect(QRectF(std::max<double>(x0, kGutter), 0, x1 - std::max<double>(x0, kGutter), kRuler), band);

    double step = kTickSteps[sizeof(kTickSteps) / sizeof(kTickSteps[0]) - 1];
    for(double candidate : kTickSteps)
        if(candidate * m_scale >= kMinTickGap){
            step = candidate;
            break;
        }
    const int decimals = step < 0.1 ? 2 : step < 1.0 ? 1 : 0;

    painter.setPen(QColor(QStringLiteral("#8b93a1")));
    QFont font = painter.font();
    font.setPixelSize(10);
    painter.setFont(font);
    painter.setClipRect(QRect(kGutter, 0, width - kGutter, kRuler));
    const long long first = static_cast<long long>(std::floor(xToTime(kGutter) / step));
    for(long long k = std::max(0LL, first);; ++k){
        const double time = static_cast<double>(k) * step;
        const double x = timeToX(time);
        if(x > width || time > duration()) break;
        painter.drawLine(QPointF(x, kRuler - 6), QPointF(x, kRuler));
        painter.drawText(QRectF(x + 3, 0, 80, kRuler - 4), Qt::AlignLeft | Qt::AlignVCenter, clock(time, decimals));
    }
    painter.setClipping(false);

    painter.setPen(QPen(QColor(QStringLiteral("#2a2e38")), 1));
    painter.drawLine(0, kRuler - 1, width, kRuler - 1);

    if(m_drag == Drag::None || m_drag == Drag::Pan) return;
    painter.setClipRect(QRect(kGutter, 0, width - kGutter, kRuler));
    for(double time : {m_from, m_to}){
        const QString text = clock(time, 2);
        const double x = timeToX(time);
        const QRectF pill(x - 30, 3, 60, kRuler - 8);
        painter.setPen(Qt::NoPen);
        painter.setBrush(accent);
        painter.drawRoundedRect(pill, 6, 6);
        painter.setPen(QColor(QStringLiteral("#0f1115")));
        painter.drawText(pill, Qt::AlignCenter, text);
    }
    painter.setClipping(false);
}

void PianoRollView::drawGutter(QPainter &painter){
    const int height = viewport()->height();
    painter.fillRect(QRect(0, kRuler, kGutter, height - kRuler), QColor(QStringLiteral("#1c1f26")));
    painter.setPen(QPen(QColor(QStringLiteral("#2a2e38")), 1));
    painter.drawLine(kGutter - 1, kRuler, kGutter - 1, height);

    const double rowH = rowHeight();
    QFont font = painter.font();
    font.setPixelSize(10);
    painter.setFont(font);
    painter.setClipRect(QRect(0, kRuler, kGutter - 1, height - kRuler));
    for(int pitch = m_minPitch; pitch <= m_maxPitch; ++pitch){
        const bool label = pitch % 12 == 0 || (rowH >= 12.0 && !isBlackKey(pitch));
        if(!label) continue;
        static const char *const names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        const QString text = QStringLiteral("%1%2").arg(QLatin1String(names[pitch % 12])).arg(pitch / 12 - 1);
        painter.setPen(pitch % 12 == 0 ? QColor(QStringLiteral("#e6e8ec")) : QColor(QStringLiteral("#8b93a1")));
        painter.drawText(QRectF(0, pitchY(pitch), kGutter - 6, rowH), Qt::AlignRight | Qt::AlignVCenter, text);
    }
    painter.setClipping(false);
}

void PianoRollView::paintEvent(QPaintEvent *){
    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(viewport()->rect(), QColor(QStringLiteral("#14161b")));

    if(!m_song || !m_hasNotes){
        painter.setPen(QColor(QStringLiteral("#8b93a1")));
        painter.drawText(viewport()->rect().adjusted(16, 16, -16, -16), Qt::AlignCenter | Qt::TextWordWrap,
                         tr("Выберите дорожки с нотами, чтобы увидеть их здесь"));
        return;
    }

    const QRectF plot = plotRect();
    painter.save();
    painter.setClipRect(plot);
    drawGrid(painter);
    drawNotes(painter, kDimOpacity);
    drawSelection(painter);

    const double x0 = std::max<double>(timeToX(m_from), plot.left());
    const double x1 = std::min<double>(timeToX(m_to), plot.right());
    if(x1 > x0){
        painter.setClipRect(QRectF(x0, plot.top(), x1 - x0, plot.height()));
        drawNotes(painter, 1.0);
    }
    painter.setClipRect(plot);

    const QColor accent(QStringLiteral("#6c8cff"));
    painter.setPen(QPen(accent, 2));
    painter.setBrush(accent);
    for(double time : {m_from, m_to}){
        const double x = timeToX(time);
        painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        painter.drawRoundedRect(QRectF(x - 3, plot.center().y() - 14, 6, 28), 3, 3);
    }
    drawPlayhead(painter);
    painter.restore();

    drawGutter(painter);
    drawRuler(painter);
    painter.setClipRect(QRect(kGutter, 0, viewport()->width() - kGutter, kRuler));
    drawPlayhead(painter);
    painter.setClipping(false);
}

void PianoRollView::resizeEvent(QResizeEvent *event){
    QAbstractScrollArea::resizeEvent(event);
    updateLayout();
}

void PianoRollView::scrollContentsBy(int, int){
    viewport()->update();
}

void PianoRollView::wheelEvent(QWheelEvent *event){
    if(!m_song){
        event->ignore();
        return;
    }
    const QPoint delta = event->angleDelta();
    if(event->modifiers() & Qt::ControlModifier){
        if(delta.y() != 0) setScale(m_scale * std::pow(kZoomStep, delta.y() / 120.0), event->position().x());
    }
    else{
        const int amount = delta.x() != 0 ? delta.x() : delta.y();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - amount);
    }
    event->accept();
}

void PianoRollView::emitRange(bool finished){
    emit rangeEdited(m_from, m_to, finished);
}

void PianoRollView::updateCursor(double x){
    if(m_drag == Drag::Pan){
        viewport()->setCursor(Qt::ClosedHandCursor);
        return;
    }
    const bool onHandle = m_hasNotes
        && (std::abs(x - timeToX(m_from)) <= kHandleHit || std::abs(x - timeToX(m_to)) <= kHandleHit);
    viewport()->setCursor(onHandle ? Qt::SizeHorCursor : Qt::CrossCursor);
}

void PianoRollView::mousePressEvent(QMouseEvent *event){
    if(!m_song || !m_hasNotes || m_drag != Drag::None){
        QAbstractScrollArea::mousePressEvent(event);
        return;
    }
    const double x = event->position().x();
    if(event->button() == Qt::MiddleButton){
        m_drag = Drag::Pan;
        m_pressPosition = event->position().toPoint();
        m_panValue = horizontalScrollBar()->value();
        updateCursor(x);
        event->accept();
        return;
    }
    if(event->button() != Qt::LeftButton || x < kGutter){
        QAbstractScrollArea::mousePressEvent(event);
        return;
    }

    const double toFrom = std::abs(x - timeToX(m_from));
    const double toTo = std::abs(x - timeToX(m_to));
    if(std::min(toFrom, toTo) <= kHandleHit) m_drag = toFrom <= toTo ? Drag::ResizeFrom : Drag::ResizeTo;
    else{
        m_drag = Drag::Create;
        m_anchor = clampTime(xToTime(x));
    }
    m_pressPosition = event->position().toPoint();
    m_moved = false;
    m_changed = false;
    event->accept();
}

void PianoRollView::mouseMoveEvent(QMouseEvent *event){
    const double x = event->position().x();
    if(m_drag == Drag::None){
        updateCursor(x);
        QAbstractScrollArea::mouseMoveEvent(event);
        return;
    }
    if(m_drag == Drag::Pan){
        horizontalScrollBar()->setValue(m_panValue - (event->position().toPoint().x() - m_pressPosition.x()));
        event->accept();
        return;
    }

    if(x < kGutter + kAutoScroll) horizontalScrollBar()->setValue(horizontalScrollBar()->value() - kScrollStep);
    else if(x > viewport()->width() - kAutoScroll) horizontalScrollBar()->setValue(horizontalScrollBar()->value() + kScrollStep);

    const double time = clampTime(xToTime(x));
    if(m_drag == Drag::Create){
        if(!m_moved && std::abs(x - m_pressPosition.x()) < kMinDrag) return;
        m_moved = true;
        m_from = std::min(m_anchor, time);
        m_to = std::max(m_anchor, time);
    }
    else if(m_drag == Drag::ResizeFrom){
        if(time > m_to){
            m_from = m_to;
            m_to = time;
            m_drag = Drag::ResizeTo;
        }
        else m_from = time;
    }
    else{
        if(time < m_from){
            m_to = m_from;
            m_from = time;
            m_drag = Drag::ResizeFrom;
        }
        else m_to = time;
    }

    viewport()->update();
    if(m_to - m_from >= kMinSpan){
        m_changed = true;
        emitRange(false);
    }
    event->accept();
}

void PianoRollView::mouseReleaseEvent(QMouseEvent *event){
    const bool pan = m_drag == Drag::Pan && event->button() == Qt::MiddleButton;
    const bool edit = m_drag != Drag::None && m_drag != Drag::Pan && event->button() == Qt::LeftButton;
    if(!pan && !edit){
        QAbstractScrollArea::mouseReleaseEvent(event);
        return;
    }
    const bool created = m_drag == Drag::Create;
    const bool click = edit && !m_moved && !m_changed;
    const bool changed = m_changed;
    m_drag = Drag::None;
    m_changed = false;
    if(changed) emitRange(true);
    if(click){
        const QPoint position = event->position().toPoint();
        const bool twice = m_hasClick
            && event->timestamp() - m_lastClickTime <= static_cast<quint64>(QApplication::doubleClickInterval())
            && (position - m_lastClickPosition).manhattanLength() <= QApplication::startDragDistance();
        m_hasClick = !twice;
        m_lastClickTime = event->timestamp();
        m_lastClickPosition = position;
        if(twice) emit rangeResetRequested();
        else if(created) emit seekRequested(clampTime(m_anchor));
    }
    else m_hasClick = false;
    viewport()->update();
    updateCursor(event->position().x());
    event->accept();
}

void PianoRollView::leaveEvent(QEvent *event){
    if(m_drag == Drag::None) viewport()->unsetCursor();
    QAbstractScrollArea::leaveEvent(event);
}
