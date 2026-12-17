#pragma once
#include <optional>
#include <string>
#include <vector>
#include "MidiData.h"

enum class MidiError{
    None,
    CannotOpen,
    TooLarge,
    NotMidi,
    Unsupported,
    Corrupted
};

namespace MidiReader{
    std::optional<MidiSong> parse(const std::vector<std::uint8_t> &data, MidiError *error = nullptr);
    std::optional<MidiSong> load(const std::string &path, MidiError *error = nullptr);
}
