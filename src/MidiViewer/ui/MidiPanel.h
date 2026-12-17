#pragma once
#include <QWidget>
#include <optional>
#include "MidiViewer/MidiData.h"
#include "PcCalculator/MidiState.h"
#include "PcCalculator/PCPitches.h"

class QLabel;
class QListWidget;
class PianoRollView;
class QToolButton;
class TimeEdit;

class MidiPanel : public QWidget {
    Q_OBJECT
public:
    explicit MidiPanel(QWidget *parent = nullptr);

    static bool canOpen(const QString &path);
    void setState(const MidiState &state);
    void showOpenError(const QString &path);

signals:
    void closeRequested();
    void fileDropped(const QString &path);
    void stateEdited(const MidiState &state);
    void fillRequested(const PCVector &pcs);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget *buildEmptyPage();
    QWidget *buildSongPage();
    void load();
    void fillTracks();
    void showState();
    void commitTracks();
    void commitRange();
    void checkAll(bool checked);
    void selectWholeFile();
    void updatePreview();
    void fill();
    void setDropHighlighted(bool highlighted);
    PCPitches selectedPitches() const;
    QString droppedPath(const QDropEvent *event) const;

    std::optional<MidiSong> m_song;
    MidiState m_state;
    QWidget *m_emptyPage = nullptr;
    QWidget *m_songPage = nullptr;
    QLabel *m_emptyError = nullptr;
    QLabel *m_nameLabel = nullptr;
    QLabel *m_durationLabel = nullptr;
    QToolButton *m_tracksToggle = nullptr;
    QWidget *m_tracksBox = nullptr;
    QListWidget *m_trackList = nullptr;
    PianoRollView *m_roll = nullptr;
    TimeEdit *m_fromEdit = nullptr;
    TimeEdit *m_toEdit = nullptr;
    QLabel *m_errorLabel = nullptr;
    QLabel *m_previewLabel = nullptr;
    QWidget *m_fillButton = nullptr;
    bool m_dropHighlighted = false;
};
