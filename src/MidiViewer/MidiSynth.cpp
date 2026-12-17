#define TSF_IMPLEMENTATION
#include <tsf.h>

#include "MidiSynth.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {
constexpr double kTailSeconds    = 0.5;
constexpr double kPi             = 3.14159265358979323846;
constexpr float  kBuiltInGain    = 0.22f;
constexpr float  kSustain        = 0.55f;
constexpr double kAttack         = 0.006;
constexpr double kDecay          = 0.35;
constexpr double kRelease        = 0.09;
constexpr float  kSoundFontGain  = -6.0f;
}

MidiSynth::MidiSynth(int sampleRate)
    : m_sampleRate(sampleRate){}

MidiSynth::~MidiSynth(){
    if(m_font) tsf_close(m_font);
}

bool MidiSynth::loadSoundFont(const std::string &path){
    std::ifstream stream(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
    if(!stream) return false;
    const std::streamoff size = stream.tellg();
    if(size <= 0) return false;
    std::vector<char> data(static_cast<std::size_t>(size));
    stream.seekg(0);
    if(!stream.read(data.data(), size)) return false;

    tsf *font = tsf_load_memory(data.data(), static_cast<int>(size));
    if(!font) return false;

    std::lock_guard<std::mutex> lock(m_mutex);
    if(m_font) tsf_close(m_font);
    m_font = font;
    tsf_set_output(m_font, TSF_STEREO_INTERLEAVED, m_sampleRate, kSoundFontGain);
    m_voices.clear();
    applyPrograms();
    return true;
}

void MidiSynth::unloadSoundFont(){
    std::lock_guard<std::mutex> lock(m_mutex);
    if(m_font) tsf_close(m_font);
    m_font = nullptr;
}

bool MidiSynth::hasSoundFont() const{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_font != nullptr;
}

void MidiSynth::setSampleRate(int sampleRate){
    std::lock_guard<std::mutex> lock(m_mutex);
    m_sampleRate = sampleRate;
    if(m_font) tsf_set_output(m_font, TSF_STEREO_INTERLEAVED, m_sampleRate, kSoundFontGain);
}

int MidiSynth::sampleRate() const{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_sampleRate;
}

void MidiSynth::setSong(const MidiSong *song){
    std::lock_guard<std::mutex> lock(m_mutex);
    m_song = song;
    m_tracks.clear();
    m_events.clear();
    m_cursor = 0;
    m_position = 0.0;
    m_from = 0.0;
    m_to = song ? song->duration : 0.0;
    m_ended = false;
    m_tail = 0;
    silence(true);
}

void MidiSynth::setTracks(const std::vector<std::size_t> &tracks){
    std::lock_guard<std::mutex> lock(m_mutex);
    const std::vector<std::size_t> previous = m_tracks;
    m_tracks = tracks;
    for(std::size_t track : previous)
        if(!isSelected(track)) silenceTrack(track);
    rebuildEvents();
    applyPrograms();
    m_cursor = static_cast<std::size_t>(std::lower_bound(m_events.begin(), m_events.end(), m_position,
        [](const Event &event, double value){ return event.time < value; }) - m_events.begin());
}

void MidiSynth::setRange(double from, double to){
    std::lock_guard<std::mutex> lock(m_mutex);
    m_from = from;
    m_to = to;
}

void MidiSynth::setVolume(float volume){
    std::lock_guard<std::mutex> lock(m_mutex);
    m_volume = std::clamp(volume, 0.0f, 1.0f);
}

void MidiSynth::seek(double time){
    std::lock_guard<std::mutex> lock(m_mutex);
    silence(true);
    m_position = time;
    m_ended = false;
    m_tail = 0;
    m_cursor = static_cast<std::size_t>(std::lower_bound(m_events.begin(), m_events.end(), time,
        [](const Event &event, double value){ return event.time < value; }) - m_events.begin());
    if(!m_song) return;
    for(std::size_t index : m_tracks){
        if(index >= m_song->tracks.size() || m_song->tracks[index].isDrums()) continue;
        for(const MidiNote &note : m_song->tracks[index].notes)
            if(note.start < time && note.end > time) dispatch({time, true, index, note.pitch, note.velocity});
    }
}

double MidiSynth::position() const{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_position;
}

bool MidiSynth::atEnd() const{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_ended && m_tail <= 0;
}

bool MidiSynth::isSelected(std::size_t track) const{
    return std::find(m_tracks.begin(), m_tracks.end(), track) != m_tracks.end();
}

void MidiSynth::rebuildEvents(){
    m_events.clear();
    if(!m_song) return;
    for(std::size_t index : m_tracks){
        if(index >= m_song->tracks.size() || m_song->tracks[index].isDrums()) continue;
        for(const MidiNote &note : m_song->tracks[index].notes){
            m_events.push_back({note.start, true, index, note.pitch, note.velocity});
            m_events.push_back({note.end, false, index, note.pitch, 0});
        }
    }
    std::stable_sort(m_events.begin(), m_events.end(), [](const Event &a, const Event &b){
        return a.time != b.time ? a.time < b.time : a.on < b.on;
    });
}

void MidiSynth::applyPrograms(){
    if(!m_font || !m_song) return;
    for(std::size_t index : m_tracks){
        if(index >= m_song->tracks.size()) continue;
        const int channel = static_cast<int>(index);
        if(!tsf_channel_set_presetnumber(m_font, channel, m_song->tracks[index].program, 0))
            tsf_channel_set_presetnumber(m_font, channel, 0, 0);
    }
}

void MidiSynth::silence(bool hard){
    if(m_font){
        if(hard){
            tsf_reset(m_font);
            applyPrograms();
        }
        else tsf_note_off_all(m_font);
    }
    if(hard) m_voices.clear();
    else
        for(Voice &voice : m_voices) voice.released = true;
}

void MidiSynth::silenceTrack(std::size_t track){
    if(m_font) tsf_channel_note_off_all(m_font, static_cast<int>(track));
    for(Voice &voice : m_voices)
        if(voice.track == track) voice.released = true;
}

void MidiSynth::dispatch(const Event &event){
    if(m_font){
        const int channel = static_cast<int>(event.track);
        if(event.on) tsf_channel_note_on(m_font, channel, event.pitch, static_cast<float>(event.velocity) / 127.0f);
        else tsf_channel_note_off(m_font, channel, event.pitch);
        return;
    }
    if(event.on){
        const double frequency = 440.0 * std::pow(2.0, (event.pitch - 69) / 12.0);
        m_voices.push_back({event.track, event.pitch, 0.0, 2.0 * kPi * frequency / m_sampleRate,
                            static_cast<float>(event.velocity) / 127.0f * kBuiltInGain, 0.0f, false, false});
        return;
    }
    for(Voice &voice : m_voices)
        if(!voice.released && voice.track == event.track && voice.pitch == event.pitch){
            voice.released = true;
            return;
        }
}

void MidiSynth::renderBuiltIn(float *output, int frames){
    const float attack = static_cast<float>(1.0 / (kAttack * m_sampleRate));
    const float decay = static_cast<float>(std::exp(-1.0 / (kDecay * m_sampleRate)));
    const float release = static_cast<float>(std::exp(-1.0 / (kRelease * m_sampleRate)));

    for(Voice &voice : m_voices){
        for(int i = 0; i < frames; ++i){
            if(voice.released) voice.envelope *= release;
            else if(!voice.decaying){
                voice.envelope += attack;
                if(voice.envelope >= 1.0f){
                    voice.envelope = 1.0f;
                    voice.decaying = true;
                }
            }
            else voice.envelope = std::max(kSustain, voice.envelope * decay);

            const float sample = voice.amplitude * voice.envelope * static_cast<float>(
                std::sin(voice.phase) + 0.4 * std::sin(2.0 * voice.phase) + 0.15 * std::sin(3.0 * voice.phase));
            voice.phase += voice.step;
            if(voice.phase > 2.0 * kPi) voice.phase -= 2.0 * kPi;
            output[2 * i] += sample;
            output[2 * i + 1] += sample;
        }
    }
    m_voices.erase(std::remove_if(m_voices.begin(), m_voices.end(),
                                  [](const Voice &voice){ return voice.released && voice.envelope < 0.001f; }),
                   m_voices.end());
}

void MidiSynth::renderVoices(float *output, int frames){
    if(m_font) tsf_render_float(m_font, output, frames, 1);
    else renderBuiltIn(output, frames);
}

void MidiSynth::render(float *output, int frames){
    std::lock_guard<std::mutex> lock(m_mutex);
    std::fill(output, output + 2 * static_cast<std::size_t>(frames), 0.0f);
    const double epsilon = 0.5 / m_sampleRate;
    int done = 0;

    while(done < frames){
        if(m_ended){
            const int chunk = std::min(frames - done, std::max(0, m_tail));
            if(chunk > 0){
                renderVoices(output + 2 * done, chunk);
                m_tail -= chunk;
            }
            break;
        }
        while(m_cursor < m_events.size() && m_events[m_cursor].time <= m_position + epsilon && m_events[m_cursor].time < m_to){
            dispatch(m_events[m_cursor]);
            ++m_cursor;
        }
        if(m_position >= m_to - epsilon){
            m_ended = true;
            silence(false);
            m_tail = static_cast<int>(kTailSeconds * m_sampleRate);
            continue;
        }

        double limit = m_to;
        if(m_cursor < m_events.size()) limit = std::min(limit, m_events[m_cursor].time);
        const int wanted = static_cast<int>(std::ceil((limit - m_position) * m_sampleRate));
        const int chunk = std::clamp(wanted, 1, frames - done);
        renderVoices(output + 2 * done, chunk);
        m_position += static_cast<double>(chunk) / m_sampleRate;
        done += chunk;
    }

    for(std::size_t i = 0; i < 2 * static_cast<std::size_t>(frames); ++i)
        output[i] = std::clamp(output[i] * m_volume, -1.0f, 1.0f);
}
