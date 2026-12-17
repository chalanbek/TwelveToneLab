#include "MidiReader.h"

#include <algorithm>
#include <array>
#include <deque>
#include <fstream>
#include <map>

namespace {
constexpr std::size_t kMaxFileSize     = 16 * 1024 * 1024;
constexpr std::uint32_t kDefaultTempo  = 500000;
constexpr double kMicroseconds         = 1000000.0;

class Reader{
public:
    Reader(const std::uint8_t *data, std::size_t size) : m_data(data), m_size(size){}

    bool ok() const{ return m_ok; }
    std::size_t left() const{ return m_size - m_pos; }

    std::uint8_t peek() const{ return m_pos < m_size ? m_data[m_pos] : 0; }

    std::uint8_t byte(){
        if(m_pos >= m_size){
            m_ok = false;
            return 0;
        }
        return m_data[m_pos++];
    }

    std::uint32_t number(int bytes){
        std::uint32_t value = 0;
        for(int i = 0; i < bytes; ++i) value = (value << 8) | byte();
        return value;
    }

    std::uint32_t variable(){
        std::uint32_t value = 0;
        for(int i = 0; i < 4; ++i){
            const std::uint8_t b = byte();
            value = (value << 7) | (b & 0x7Fu);
            if(!(b & 0x80u)) return value;
        }
        m_ok = false;
        return 0;
    }

    Reader take(std::size_t count){
        if(count > left()){
            m_ok = false;
            count = left();
        }
        Reader part(m_data + m_pos, count);
        m_pos += count;
        return part;
    }

    std::string text(){
        std::string result(reinterpret_cast<const char *>(m_data + m_pos), left());
        m_pos = m_size;
        return result;
    }

private:
    const std::uint8_t *m_data;
    std::size_t m_size;
    std::size_t m_pos = 0;
    bool m_ok = true;
};

using TempoMap = std::map<std::uint64_t, std::uint32_t>;

struct OpenNote{
    std::uint64_t tick;
    int velocity;
};

struct ChannelData{
    MidiTrack track;
    std::array<std::deque<OpenNote>, 128> open;
    bool hasProgram = false;
};

void closeNote(ChannelData &channel, int pitch, std::uint64_t tick){
    auto &queue = channel.open[static_cast<std::size_t>(pitch)];
    if(queue.empty()) return;
    const OpenNote note = queue.front();
    queue.pop_front();
    if(tick <= note.tick) return;
    channel.track.notes.push_back({pitch, note.velocity, note.tick, tick, 0.0, 0.0});
}

bool readTrack(Reader data, TempoMap &tempos, std::vector<MidiTrack> &result){
    std::map<int, ChannelData> channels;
    std::string name;
    std::uint64_t tick = 0;
    std::uint8_t status = 0;

    while(data.left() > 0){
        tick += data.variable();
        const std::uint8_t event = data.peek() & 0x80u ? data.byte() : status;

        if(event == 0xFF){
            const std::uint8_t type = data.byte();
            Reader meta = data.take(data.variable());
            if(!data.ok()) return false;
            if(type == 0x2F) break;
            if(type == 0x03 && name.empty()) name = meta.text();
            if(type == 0x51 && meta.left() == 3) tempos[tick] = meta.number(3);
            continue;
        }
        if(event == 0xF0 || event == 0xF7){
            data.take(data.variable());
            if(!data.ok()) return false;
            continue;
        }
        if(event < 0x80 || event > 0xEF) return false;
        status = event;

        const int kind = status & 0xF0;
        const int number = status & 0x0F;
        const int first = data.byte();
        const int second = (kind == 0xC0 || kind == 0xD0) ? 0 : data.byte();
        if(!data.ok() || first > 127 || second > 127) return false;

        ChannelData &channel = channels[number];
        channel.track.channel = number;

        if(kind == 0x90 && second > 0)
            channel.open[static_cast<std::size_t>(first)].push_back({tick, second});
        else if(kind == 0x80 || kind == 0x90)
            closeNote(channel, first, tick);
        else if(kind == 0xC0 && !channel.hasProgram){
            channel.track.program = first;
            channel.hasProgram = true;
        }
    }

    for(auto &[number, channel] : channels){
        for(int pitch = 0; pitch < 128; ++pitch)
            while(!channel.open[static_cast<std::size_t>(pitch)].empty())
                closeNote(channel, pitch, tick);
        if(channel.track.notes.empty()) continue;
        channel.track.name = name;
        std::stable_sort(channel.track.notes.begin(), channel.track.notes.end(),
                         [](const MidiNote &a, const MidiNote &b){
            return a.startTick != b.startTick ? a.startTick < b.startTick : a.pitch < b.pitch;
        });
        result.push_back(std::move(channel.track));
    }
    return data.ok();
}

class Clock{
public:
    Clock(int division, const TempoMap &tempos){
        if(division & 0x8000){
            const int frames = 256 - (division >> 8);
            const double rate = frames == 29 ? 30000.0 / 1001.0 : frames;
            m_points.push_back({0, 0.0, 1.0 / (rate * (division & 0xFF))});
            return;
        }
        m_points.push_back({0, 0.0, kDefaultTempo / kMicroseconds / division});
        for(const auto &[tick, tempo] : tempos){
            const double time = seconds(tick);
            m_points.push_back({tick, time, tempo / kMicroseconds / division});
        }
    }

    double seconds(std::uint64_t tick) const{
        auto it = std::upper_bound(m_points.begin(), m_points.end(), tick,
                                   [](std::uint64_t value, const Point &point){ return value < point.tick; });
        --it;
        return it->time + static_cast<double>(tick - it->tick) * it->secondsPerTick;
    }

private:
    struct Point{
        std::uint64_t tick;
        double time;
        double secondsPerTick;
    };

    std::vector<Point> m_points;
};

bool validDivision(int division){
    if(!(division & 0x8000)) return division > 0;
    const int frames = 256 - (division >> 8);
    return (frames == 24 || frames == 25 || frames == 29 || frames == 30) && (division & 0xFF) > 0;
}

std::optional<MidiSong> fail(MidiError *error, MidiError value){
    if(error) *error = value;
    return std::nullopt;
}
}

namespace MidiReader{

std::optional<MidiSong> parse(const std::vector<std::uint8_t> &data, MidiError *error){
    if(error) *error = MidiError::None;
    if(data.size() > kMaxFileSize) return fail(error, MidiError::TooLarge);

    Reader file(data.data(), data.size());
    if(file.number(4) != 0x4D546864) return fail(error, MidiError::NotMidi);

    Reader header = file.take(file.number(4));
    const std::uint32_t format = header.number(2);
    const std::uint32_t trackCount = header.number(2);
    const int division = static_cast<int>(header.number(2));
    if(!file.ok() || !header.ok()) return fail(error, MidiError::Corrupted);
    if(format > 1) return fail(error, MidiError::Unsupported);
    if(!validDivision(division)) return fail(error, MidiError::Corrupted);

    MidiSong song;
    TempoMap tempos;
    std::uint32_t read = 0;
    while(read < trackCount && file.left() > 0){
        const std::uint32_t id = file.number(4);
        Reader chunk = file.take(file.number(4));
        if(!file.ok()) return fail(error, MidiError::Corrupted);
        if(id != 0x4D54726B) continue;
        if(!readTrack(chunk, tempos, song.tracks)) return fail(error, MidiError::Corrupted);
        ++read;
    }
    if(read != trackCount) return fail(error, MidiError::Corrupted);

    const Clock clock(division, tempos);
    for(MidiTrack &track : song.tracks)
        for(MidiNote &note : track.notes){
            note.start = clock.seconds(note.startTick);
            note.end = clock.seconds(note.endTick);
            song.duration = std::max(song.duration, note.end);
        }
    return song;
}

std::optional<MidiSong> load(const std::string &path, MidiError *error){
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    if(!stream) return fail(error, MidiError::CannotOpen);

    const std::streamoff size = stream.tellg();
    if(size < 0) return fail(error, MidiError::CannotOpen);
    if(static_cast<std::size_t>(size) > kMaxFileSize) return fail(error, MidiError::TooLarge);

    std::vector<std::uint8_t> data(static_cast<std::size_t>(size));
    stream.seekg(0);
    if(size > 0 && !stream.read(reinterpret_cast<char *>(data.data()), size))
        return fail(error, MidiError::CannotOpen);
    return parse(data, error);
}

}
