#include "MidiPlayer.h"
#include "MidiViewer/MidiSynth.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QCoreApplication>
#include <QCursor>
#include <QFileInfo>
#include <QDir>
#include <QGuiApplication>
#include <QIODevice>
#include <QMediaDevices>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <algorithm>

namespace {
constexpr int    kSampleRate    = 44100;
constexpr int    kFrameBytes    = 4;
constexpr double kBufferSeconds = 0.12;
constexpr int    kTickMs        = 30;
constexpr int    kReadyBytes    = 16384;
}

class AudioSource : public QIODevice {
public:
    AudioSource(MidiSynth *synth, QObject *parent) : QIODevice(parent), m_synth(synth){}

    void setSampleRate(int rate){ m_rate = rate; }

    qint64 bytesAvailable() const override{
        return kReadyBytes + QIODevice::bytesAvailable();
    }

protected:
    qint64 readData(char *data, qint64 maxSize) override{
        const int frames = static_cast<int>(maxSize / kFrameBytes);
        if(frames <= 0) return 0;
        m_buffer.resize(2 * static_cast<std::size_t>(frames));
        m_synth->render(m_buffer.data(), frames);
        auto *out = reinterpret_cast<qint16 *>(data);
        for(std::size_t i = 0; i < m_buffer.size(); ++i)
            out[i] = static_cast<qint16>(m_buffer[i] * 32767.0f);
        return static_cast<qint64>(frames) * kFrameBytes;
    }

    qint64 writeData(const char *, qint64) override{
        return 0;
    }

private:
    MidiSynth *m_synth;
    std::vector<float> m_buffer;
    int m_rate = kSampleRate;
};

MidiPlayer::MidiPlayer(QObject *parent)
    : QObject(parent), m_synth(std::make_unique<MidiSynth>(kSampleRate))
{
    m_source = new AudioSource(m_synth.get(), this);
    m_timer = new QTimer(this);
    m_timer->setInterval(kTickMs);
    connect(m_timer, &QTimer::timeout, this, &MidiPlayer::tick);

    QSettings settings;
    m_soundFontPath = settings.value(QStringLiteral("audio/soundFont")).toString();
    if(m_soundFontPath.isEmpty() || !QFileInfo::exists(m_soundFontPath)) m_soundFontPath = findSoundFont();
}

MidiPlayer::~MidiPlayer(){
    releaseSink();
}

void MidiPlayer::releaseSink(){
    if(!m_sink) return;
    QAudioSink *sink = m_sink;
    m_sink = nullptr;
    sink->disconnect(this);
    sink->stop();
    sink->deleteLater();
}

QString MidiPlayer::findSoundFont(){
    QStringList directories;
    const QString appDir = QCoreApplication::applicationDirPath();
    directories << appDir << appDir + QStringLiteral("/soundfonts") << appDir + QStringLiteral("/../soundfonts");
    for(const QString &base : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation))
        directories << base + QStringLiteral("/sounds/sf2") << base + QStringLiteral("/soundfonts");
    directories << QStringLiteral("/usr/share/sounds/sf2") << QStringLiteral("/usr/share/soundfonts");

    for(const QString &directory : directories){
        const QStringList files = QDir(directory).entryList({QStringLiteral("*.sf2"), QStringLiteral("*.SF2")},
                                                            QDir::Files, QDir::Name);
        if(!files.isEmpty()) return QDir(directory).absoluteFilePath(files.first());
    }
    return QString();
}

void MidiPlayer::setSong(const MidiSong *song){
    stop();
    m_song = song;
    m_synth->setSong(song);
    m_tracks.clear();
    m_from = 0.0;
    m_to = song ? song->duration : 0.0;
    m_cursor = -1.0;
    m_lastPosition = -2.0;
    applyRange();
}

void MidiPlayer::setTracks(const std::vector<int> &tracks){
    if(tracks == m_tracks) return;
    m_tracks = tracks;
    std::vector<std::size_t> selected;
    for(int index : tracks)
        if(index >= 0) selected.push_back(static_cast<std::size_t>(index));
    m_synth->setTracks(selected);
}

void MidiPlayer::setRange(double from, double to){
    m_from = from;
    m_to = to;
    applyRange();
}

void MidiPlayer::setRangeOnly(bool rangeOnly){
    m_rangeOnly = rangeOnly;
    applyRange();
}

void MidiPlayer::setLoop(bool loop){
    m_loop = loop;
}

void MidiPlayer::setVolume(int percent){
    m_synth->setVolume(static_cast<float>(std::clamp(percent, 0, 100)) / 100.0f);
}

double MidiPlayer::playbackStart() const{
    return m_rangeOnly ? m_from : 0.0;
}

double MidiPlayer::playbackEnd() const{
    return m_rangeOnly ? m_to : (m_song ? m_song->duration : 0.0);
}

void MidiPlayer::applyRange(){
    m_synth->setRange(playbackStart(), playbackEnd());
    if(m_state != State::Stopped) return;
    if(m_cursor >= 0.0) m_cursor = std::clamp(m_cursor, playbackStart(), playbackEnd());
    publishPosition(m_cursor >= 0.0 ? m_cursor : playbackStart());
}

void MidiPlayer::publishPosition(double position){
    if(position == m_lastPosition) return;
    m_lastPosition = position;
    emit positionChanged(position);
}

bool MidiPlayer::loadSoundFont(const QString &path){
    if(!m_synth->loadSoundFont(path.toStdString())) return false;
    m_soundFontPath = path;
    m_soundFontLoaded = true;
    QSettings().setValue(QStringLiteral("audio/soundFont"), path);
    emit soundSourceChanged();
    return true;
}

QString MidiPlayer::soundFontPath() const{
    return m_soundFontPath;
}

bool MidiPlayer::usesSoundFont() const{
    return !m_soundFontPath.isEmpty();
}

bool MidiPlayer::ensureSoundFont(){
    if(m_soundFontLoaded || m_soundFontPath.isEmpty()) return true;
    QGuiApplication::setOverrideCursor(QCursor(Qt::WaitCursor));
    const bool loaded = m_synth->loadSoundFont(m_soundFontPath.toStdString());
    QGuiApplication::restoreOverrideCursor();
    if(loaded) m_soundFontLoaded = true;
    else{
        emit errorOccurred(tr("Не удалось загрузить SoundFont «%1», используется встроенный синтезатор")
                               .arg(QFileInfo(m_soundFontPath).fileName()));
        m_soundFontPath.clear();
        emit soundSourceChanged();
    }
    return true;
}

bool MidiPlayer::ensureSink(){
    if(m_sink) return true;
    const QAudioDevice device = QMediaDevices::defaultAudioOutput();
    if(device.isNull()){
        emit errorOccurred(tr("Не найдено устройство вывода звука"));
        return false;
    }
    QAudioFormat format;
    format.setSampleRate(kSampleRate);
    format.setChannelCount(2);
    format.setSampleFormat(QAudioFormat::Int16);
    if(!device.isFormatSupported(format)){
        format.setSampleRate(device.preferredFormat().sampleRate());
        format.setChannelCount(2);
        format.setSampleFormat(QAudioFormat::Int16);
        if(!device.isFormatSupported(format)){
            emit errorOccurred(tr("Устройство вывода звука не поддерживает нужный формат"));
            return false;
        }
    }
    m_synth->setSampleRate(format.sampleRate());
    m_sink = new QAudioSink(device, format, this);
    m_sink->setBufferSize(static_cast<qsizetype>(format.sampleRate() * kFrameBytes * kBufferSeconds));
    connect(m_sink, &QAudioSink::stateChanged, this, [this](QAudio::State state){
        if(state != QAudio::StoppedState || m_state == State::Stopped) return;
        emit errorOccurred(tr("Воспроизведение прервано: ошибка звукового устройства"));
        stop();
    });
    return true;
}

MidiPlayer::State MidiPlayer::state() const{
    return m_state;
}

double MidiPlayer::position() const{
    return m_synth->position();
}

void MidiPlayer::setState(State state){
    if(m_state == state) return;
    m_state = state;
    emit stateChanged(state);
}

void MidiPlayer::play(){
    if(!m_song) return;
    if(m_state == State::Paused){
        m_sink->resume();
        setState(State::Playing);
        return;
    }
    if(m_state == State::Playing) return;
    if(!ensureSink()) return;
    ensureSoundFont();

    const double start = std::clamp(m_cursor >= 0.0 ? m_cursor : playbackStart(), playbackStart(), playbackEnd());
    m_synth->setRange(playbackStart(), playbackEnd());
    m_synth->seek(start >= playbackEnd() ? playbackStart() : start);
    m_source->open(QIODevice::ReadOnly);
    m_sink->start(m_source);
    m_timer->start();
    setState(State::Playing);
}

void MidiPlayer::pause(){
    if(m_state != State::Playing) return;
    m_sink->suspend();
    setState(State::Paused);
}

void MidiPlayer::toggle(){
    if(m_state == State::Playing) pause();
    else play();
}

void MidiPlayer::stop(){
    if(m_state == State::Stopped) return;
    m_timer->stop();
    releaseSink();
    m_source->close();
    m_cursor = -1.0;
    setState(State::Stopped);
    publishPosition(playbackStart());
}

void MidiPlayer::seek(double time){
    if(!m_song) return;
    const double target = std::clamp(time, playbackStart(), playbackEnd());
    if(m_state == State::Stopped){
        m_cursor = target;
        publishPosition(target);
        return;
    }
    m_synth->seek(target);
    publishPosition(target);
}

void MidiPlayer::tick(){
    if(m_synth->atEnd()){
        if(m_loop){
            m_synth->seek(playbackStart());
            return;
        }
        stop();
        return;
    }
    if(m_state != State::Playing) return;
    const double buffered = static_cast<double>(m_sink->bufferSize() - m_sink->bytesFree())
        / (kFrameBytes * m_synth->sampleRate());
    publishPosition(std::max(playbackStart(), m_synth->position() - buffered));
}
