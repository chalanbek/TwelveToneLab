#pragma once
#include <cstddef>
#include <vector>
#include "MidiData.h"
#include "PcCalculator/PCPitches.h"

namespace MidiSelection{
    bool overlaps(const MidiNote &note, double from, double to);
    PCPitches collect(const MidiSong &song, const std::vector<std::size_t> &tracks, double from, double to);
}
