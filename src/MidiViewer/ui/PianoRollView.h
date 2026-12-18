#pragma once
#include <QAbstractScrollArea>
#include <QColor>
#include <vector>
#include "MidiViewer/MidiData.h"

class PianoRollView : public QAbstractScrollArea {
    Q_OBJECT
public:
    explicit PianoRollView(QWidget *parent = nullptr);

    static QColor trackColor(int index);

    void setSong(const MidiSong *song);
    void setTracks(const std::vector<int> &tracks);
    void setRange(double from, double to);
    void setPlayhead(double time);

    void zoomIn();
    void zoomOut();
    void fitAll();

signals:
    void rangeEdited(double from, double to, bool finished);
    void seekRequested(double time);
    void rangeResetRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void scrollContentsBy(int dx, int dy) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    enum class Drag { None, Create, ResizeFrom, ResizeTo, Pan };

    double duration() const;
    double plotWidth() const;
    double fitScale() const;
    double timeToX(double time) const;
    double xToTime(double x) const;
    double clampTime(double time) const;
    double rowHeight() const;
    double pitchY(int pitch) const;
    QRectF plotRect() const;
    void updateLayout();
    void updatePitchRange();
    void setScale(double scale, double anchorX);
    void drawNotes(QPainter &painter, double opacity);
    void drawGrid(QPainter &painter);
    void drawRuler(QPainter &painter);
    void drawGutter(QPainter &painter);
    void drawSelection(QPainter &painter);
    void drawPlayhead(QPainter &painter);
    void emitRange(bool finished);
    void updateCursor(double x);

    const MidiSong *m_song = nullptr;
    std::vector<int> m_tracks;
    std::vector<double> m_maxLength;
    double m_from = 0.0;
    double m_to = 0.0;
    double m_playhead = -1.0;
    double m_scale = 1.0;
    bool m_fit = true;
    bool m_hasNotes = false;
    int m_minPitch = 60;
    int m_maxPitch = 72;

    Drag m_drag = Drag::None;
    double m_anchor = 0.0;
    bool m_moved = false;
    bool m_changed = false;
    QPoint m_pressPosition;
    QPoint m_lastClickPosition;
    quint64 m_lastClickTime = 0;
    bool m_hasClick = false;
    int m_panValue = 0;
};
