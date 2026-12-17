#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct MidiNote{
    int pitch = 0;
    int velocity = 0;
    std::uint64_t startTick = 0;
    std::uint64_t endTick = 0;
    double start = 0.0;
    double end = 0.0;
};

struct MidiTrack{
    static constexpr int kDrumChannel = 9;

    std::string name;
    int channel = 0;
    int program = 0;
    std::vector<MidiNote> notes;

    bool isDrums() const{ return channel == kDrumChannel; }
};

struct MidiSong{
    std::vector<MidiTrack> tracks;
    double duration = 0.0;
};
