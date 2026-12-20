#pragma once
#include <QString>
#include <QWidget>
#include <set>
#include <vector>
#include "PcCalculator/AnalysisState.h"
#include "PcCalculator/PCResult.h"

class AnalysisCanvas;
class QFrame;
class QLabel;
class QScrollArea;
class QTimer;
class QVBoxLayout;

class AnalysisPanel : public QWidget {
    Q_OBJECT
public:
    explicit AnalysisPanel(QWidget *parent = nullptr);

    void setData(const AnalysisState &state, const std::vector<PCResult> &results);
    void showMessage(const QString &text);

signals:
    void addTextRequested();
    void addTextOnCanvasRequested(int index);
    void addMatrixRequested(int index);
    void deleteTextRequested(int id);
    void editTextRequested(int id, const PCString &text);
    void placeRequested(const AnalysisItem &item, int index);
    void removeItemRequested(int index);
    void moveItemRequested(int from, int to);

private:
    void rebuild();
    void rebuildPalette();
    void rebuildCanvas();
    QWidget *buildResultCard(const PCResult &result, bool onCanvas, int canvasIndex);
    QWidget *buildTextCard(const AnalysisTextBlock &block, bool onCanvas, int canvasIndex);
    QWidget *buildMatrixCard(const AnalysisItem &item, int canvasIndex);
    QWidget *buildMissingCard(const AnalysisItem &item, int canvasIndex);
    QWidget *buildEditor(int id);
    void startEditing(int id, int canvasIndex);
    void cancelEditing();
    void saveEditing();
    bool isEditingHere(int id, int canvasIndex) const;
    int firstPlacement(int id) const;
    void placeAtEnd(const AnalysisItem &item);
    void addTextOnCanvas(int index);
    void addMatrixOnCanvas(int index);
    void toggleMatrix(int id);
    void attachDrag(QWidget *card, bool fromCanvas, const AnalysisItem &item, int canvasIndex);
    void beginDrag(QWidget *card, const QPoint &hotspot, bool fromCanvas, const AnalysisItem &item, int canvasIndex);
    void moveDrag(QWidget *card, const QPoint &position);
    void endDrag(QWidget *card, const QPoint &position);
    void cancelDrag();
    void updateDropTarget(const QPoint &panelPosition);
    const PCResult *findResult(int id) const;
    const AnalysisTextBlock *findText(int id) const;

    AnalysisState m_state;
    std::vector<PCResult> m_results;
    QString m_signature;

    AnalysisCanvas *m_canvas = nullptr;
    QVBoxLayout *m_resultsLayout = nullptr;
    QVBoxLayout *m_textsLayout = nullptr;
    QFrame *m_canvasSurface = nullptr;
    QFrame *m_paletteSurface = nullptr;
    QScrollArea *m_canvasScroll = nullptr;
    QLabel *m_messageLabel = nullptr;
    QTimer *m_messageTimer = nullptr;

    bool m_dragActive = false;
    bool m_dragFromCanvas = false;
    AnalysisItem m_dragItem;
    int m_dragCanvasIndex = -1;
    QPoint m_dragHotspot;
    QLabel *m_dragGhost = nullptr;

    int m_editId = -1;
    int m_editCanvasIndex = -1;
    bool m_editConsumed = false;
    bool m_editFocusPending = false;
    QString m_draft;
    int m_pendingTextId = -1;
    int m_pendingCanvasIndex = -1;

    std::set<int> m_expandedMatrices;
    int m_pendingMatrixIndex = -1;
    int m_revealCanvasIndex = -1;
};
