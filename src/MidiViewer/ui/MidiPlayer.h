#pragma once
#include <QObject>
#include <QString>
#include <memory>
#include <vector>
#include "MidiViewer/MidiData.h"

class AudioSource;
class MidiSynth;
class QAudioSink;
class QTimer;

class MidiPlayer : public QObject {
    Q_OBJECT
public:
    enum class State { Stopped, Playing, Paused };

    explicit MidiPlayer(QObject *parent = nullptr);
    ~MidiPlayer() override;

    void setSong(const MidiSong *song);
    void setTracks(const std::vector<int> &tracks);
    void setRange(double from, double to);
    void setRangeOnly(bool rangeOnly);
    void setLoop(bool loop);
    void setVolume(int percent);

    bool loadSoundFont(const QString &path);
    QString soundFontPath() const;
    bool usesSoundFont() const;

    State state() const;
    double position() const;

    void play();
    void pause();
    void toggle();
    void stop();
    void seek(double time);

signals:
    void stateChanged(MidiPlayer::State state);
    void positionChanged(double position);
    void soundSourceChanged();
    void errorOccurred(const QString &message);

private:
    double playbackStart() const;
    double playbackEnd() const;
    void applyRange();
    bool ensureSink();
    void releaseSink();
    bool ensureSoundFont();
    void tick();
    void setState(State state);
    void publishPosition(double position);
    static QString findSoundFont();

    std::unique_ptr<MidiSynth> m_synth;
    AudioSource *m_source = nullptr;
    QAudioSink *m_sink = nullptr;
    QTimer *m_timer = nullptr;
    const MidiSong *m_song = nullptr;
    State m_state = State::Stopped;
    QString m_soundFontPath;
    bool m_soundFontLoaded = false;
    double m_from = 0.0;
    double m_to = 0.0;
    double m_cursor = -1.0;
    double m_lastPosition = -2.0;
    std::vector<int> m_tracks;
    bool m_rangeOnly = true;
    bool m_loop = false;
};
