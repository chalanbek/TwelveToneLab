#include "MidiViewer/MidiSynth.h"

#include <gtest/gtest.h>
#include <cmath>

namespace {
constexpr int kRate = 44100;

MidiSong testSong(){
    MidiSong song;
    song.tracks.resize(3);
    song.tracks[0].notes = {{69, 100, 0, 0, 0.0, 1.0}};
    song.tracks[1].notes = {{81, 100, 0, 0, 0.0, 1.0}};
    song.tracks[2].channel = MidiTrack::kDrumChannel;
    song.tracks[2].notes = {{69, 100, 0, 0, 0.0, 1.0}};
    song.duration = 1.0;
    return song;
}

int crossings(const std::vector<float> &buffer){
    int count = 0;
    for(std::size_t i = 1; i < buffer.size() / 2; ++i)
        if((buffer[2 * (i - 1)] < 0.0f) != (buffer[2 * i] < 0.0f)) ++count;
    return count;
}

double energy(const std::vector<float> &buffer){
    double sum = 0.0;
    for(float value : buffer) sum += static_cast<double>(value) * value;
    return sum;
}

std::vector<float> play(MidiSynth &synth, int frames){
    std::vector<float> buffer(2 * static_cast<std::size_t>(frames));
    synth.render(buffer.data(), frames);
    return buffer;
}

TEST(MidiSynthTest, onlySelectedTracksSound){
    const MidiSong song = testSong();
    MidiSynth synth(kRate);
    synth.setSong(&song);

    synth.setTracks({0});
    synth.seek(0.0);
    const int low = crossings(play(synth, kRate / 2));
    EXPECT_NEAR(low, 440, 30);

    synth.setTracks({1});
    synth.seek(0.0);
    const int high = crossings(play(synth, kRate / 2));
    EXPECT_NEAR(high, 880, 60);

    synth.setTracks({});
    synth.seek(0.0);
    EXPECT_EQ(energy(play(synth, kRate / 2)), 0.0);

    synth.setTracks({2});
    synth.seek(0.0);
    EXPECT_EQ(energy(play(synth, kRate / 2)), 0.0);
}

TEST(MidiSynthTest, rangeAndSeek){
    const MidiSong song = testSong();
    MidiSynth synth(kRate);
    synth.setSong(&song);
    synth.setTracks({0});
    synth.setRange(0.5, 0.75);
    synth.seek(0.5);
    EXPECT_GT(energy(play(synth, kRate / 10)), 0.0);
    EXPECT_FALSE(synth.atEnd());
    play(synth, kRate / 2);
    EXPECT_NEAR(synth.position(), 0.75, 0.001);
    play(synth, kRate);
    EXPECT_TRUE(synth.atEnd());
    EXPECT_EQ(energy(play(synth, kRate / 10)), 0.0);
}

TEST(MidiSynthTest, soundFontMissing){
    MidiSynth synth(kRate);
    EXPECT_FALSE(synth.loadSoundFont("/nonexistent.sf2"));
    EXPECT_FALSE(synth.hasSoundFont());
}
}
