#include "MidiViewer/MidiSelection.h"

#include <gtest/gtest.h>

namespace {
MidiSong testSong(){
    MidiSong song;
    song.tracks.resize(3);
    song.tracks[0].notes = {{60, 100, 0, 0, 0.0, 1.0}, {64, 100, 0, 0, 1.0, 2.0}};
    song.tracks[1].notes = {{79, 100, 0, 0, 0.5, 3.0}};
    song.tracks[2].channel = MidiTrack::kDrumChannel;
    song.tracks[2].notes = {{37, 100, 0, 0, 0.0, 3.0}};
    return song;
}

TEST(MidiSelectionTest, boundaries){
    const MidiSong song = testSong();
    EXPECT_EQ(MidiSelection::collect(song, {0}, 0.0, 1.0), PC_INIT_LIST_TR(0));
    EXPECT_EQ(MidiSelection::collect(song, {0}, 1.0, 2.0), PC_INIT_LIST_TR(4));
    EXPECT_EQ(MidiSelection::collect(song, {0}, 0.9, 1.1), PC_INIT_LIST_TR(0, 4));
}

TEST(MidiSelectionTest, tracksAndDrums){
    const MidiSong song = testSong();
    EXPECT_EQ(MidiSelection::collect(song, {0, 1, 2}, 0.0, 3.0), PC_INIT_LIST_TR(0, 4, 7));
    EXPECT_EQ(MidiSelection::collect(song, {1}, 0.0, 3.0), PC_INIT_LIST_TR(7));
}

TEST(MidiSelectionTest, emptyInput){
    const MidiSong song = testSong();
    EXPECT_EQ(MidiSelection::collect(song, {}, 0.0, 3.0).size(), 0);
    EXPECT_EQ(MidiSelection::collect(song, {7}, 0.0, 3.0).size(), 0);
    EXPECT_EQ(MidiSelection::collect(song, {0}, 1.0, 1.0).size(), 0);
    EXPECT_EQ(MidiSelection::collect(song, {0}, 2.0, 1.0).size(), 0);
}
}
