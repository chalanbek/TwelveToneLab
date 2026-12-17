#include "MidiSelection.h"

#include <algorithm>

namespace {
constexpr double kTimeTolerance = 1e-6;
}

namespace MidiSelection{

bool overlaps(const MidiNote &note, double from, double to){
    return to - from > kTimeTolerance
        && note.start < to - kTimeTolerance
        && note.end > from + kTimeTolerance;
}

PCPitches collect(const MidiSong &song, const std::vector<std::size_t> &tracks, double from, double to){
    std::vector<const MidiNote *> notes;
    for(std::size_t index : tracks){
        if(index >= song.tracks.size() || song.tracks[index].isDrums()) continue;
        for(const MidiNote &note : song.tracks[index].notes)
            if(overlaps(note, from, to)) notes.push_back(&note);
    }

    std::sort(notes.begin(), notes.end(), [](const MidiNote *a, const MidiNote *b){
        return a->start != b->start ? a->start < b->start : a->pitch < b->pitch;
    });

    PCPitches result;
    for(const MidiNote *note : notes)
        result.addPc(note->pitch % 12);
    return result;
}

}
