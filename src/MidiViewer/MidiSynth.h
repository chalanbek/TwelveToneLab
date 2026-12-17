#pragma once
#include <cstddef>
#include <mutex>
#include <string>
#include <vector>
#include "MidiData.h"

struct tsf;

class MidiSynth{
public:
    explicit MidiSynth(int sampleRate = 44100);
    ~MidiSynth();

    MidiSynth(const MidiSynth &) = delete;
    MidiSynth &operator=(const MidiSynth &) = delete;

    bool loadSoundFont(const std::string &path);
    void unloadSoundFont();
    bool hasSoundFont() const;

    void setSampleRate(int sampleRate);
    int sampleRate() const;

    void setSong(const MidiSong *song);
    void setTracks(const std::vector<std::size_t> &tracks);
    void setRange(double from, double to);
    void setVolume(float volume);

    void seek(double time);
    void render(float *output, int frames);
    double position() const;
    bool atEnd() const;

private:
    struct Event{
        double time;
        bool on;
        std::size_t track;
        int pitch;
        int velocity;
    };

    struct Voice{
        std::size_t track;
        int pitch;
        double phase;
        double step;
        float amplitude;
        float envelope;
        bool released;
        bool decaying;
    };

    bool isSelected(std::size_t track) const;
    void rebuildEvents();
    void applyPrograms();
    void silence(bool hard);
    void silenceTrack(std::size_t track);
    void dispatch(const Event &event);
    void renderVoices(float *output, int frames);
    void renderBuiltIn(float *output, int frames);

    mutable std::mutex m_mutex;
    tsf *m_font = nullptr;
    const MidiSong *m_song = nullptr;
    std::vector<std::size_t> m_tracks;
    std::vector<Event> m_events;
    std::size_t m_cursor = 0;
    std::vector<Voice> m_voices;
    int m_sampleRate;
    double m_position = 0.0;
    double m_from = 0.0;
    double m_to = 0.0;
    float m_volume = 0.8f;
    bool m_ended = false;
    int m_tail = 0;
};
