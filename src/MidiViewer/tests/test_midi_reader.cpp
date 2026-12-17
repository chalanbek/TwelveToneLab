#include "MidiViewer/MidiReader.h"

#include <gtest/gtest.h>
#include <initializer_list>

namespace {
using Bytes = std::vector<std::uint8_t>;

void append(Bytes &data, std::uint32_t value, int bytes){
    for(int i = bytes - 1; i >= 0; --i)
        data.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
}

Bytes midi(int format, std::initializer_list<Bytes> tracks, int division = 96){
    Bytes data{'M', 'T', 'h', 'd'};
    append(data, 6, 4);
    append(data, static_cast<std::uint32_t>(format), 2);
    append(data, static_cast<std::uint32_t>(tracks.size()), 2);
    append(data, static_cast<std::uint32_t>(division), 2);
    for(const Bytes &track : tracks){
        data.insert(data.end(), {'M', 'T', 'r', 'k'});
        append(data, static_cast<std::uint32_t>(track.size()), 4);
        data.insert(data.end(), track.begin(), track.end());
    }
    return data;
}

TEST(MidiReaderTest, singleNote){
    const auto song = MidiReader::parse(midi(0, {{
        0, 0xFF, 0x03, 2, 'A', 'b',
        0, 0xC0, 5,
        0, 0x90, 60, 100,
        96, 0x80, 60, 0,
        0, 0xFF, 0x2F, 0}}));
    ASSERT_TRUE(song);
    ASSERT_EQ(song->tracks.size(), 1u);
    EXPECT_EQ(song->tracks[0].name, "Ab");
    EXPECT_EQ(song->tracks[0].program, 5);
    ASSERT_EQ(song->tracks[0].notes.size(), 1u);
    EXPECT_EQ(song->tracks[0].notes[0].pitch, 60);
    EXPECT_DOUBLE_EQ(song->tracks[0].notes[0].end, 0.5);
    EXPECT_DOUBLE_EQ(song->duration, 0.5);
}

TEST(MidiReaderTest, runningStatusAndZeroVelocity){
    const auto song = MidiReader::parse(midi(0, {{
        0, 0x90, 60, 100,
        0, 64, 100,
        96, 60, 0,
        0, 0xFF, 0x01, 1, 'x',
        0, 64, 0}}));
    ASSERT_TRUE(song);
    ASSERT_EQ(song->tracks.size(), 1u);
    EXPECT_EQ(song->tracks[0].notes.size(), 2u);
}

TEST(MidiReaderTest, tempoMapFromFirstTrack){
    const auto song = MidiReader::parse(midi(1, {
        {96, 0xFF, 0x51, 3, 0x0F, 0x42, 0x40},
        {0, 0x90, 60, 100, 0x81, 0x40, 0x80, 60, 0}}));
    ASSERT_TRUE(song);
    ASSERT_EQ(song->tracks.size(), 1u);
    EXPECT_DOUBLE_EQ(song->duration, 1.5);
}

TEST(MidiReaderTest, channelsAreSplitAndDrumsDetected){
    const auto song = MidiReader::parse(midi(0, {{
        0, 0x90, 60, 100,
        0, 0x99, 36, 100,
        96, 0x80, 60, 0,
        0, 0x89, 36, 0}}));
    ASSERT_TRUE(song);
    ASSERT_EQ(song->tracks.size(), 2u);
    EXPECT_FALSE(song->tracks[0].isDrums());
    EXPECT_TRUE(song->tracks[1].isDrums());
}

TEST(MidiReaderTest, unclosedNoteEndsWithTrack){
    const auto song = MidiReader::parse(midi(0, {{0, 0x90, 60, 100, 96, 0xFF, 0x2F, 0}}));
    ASSERT_TRUE(song);
    ASSERT_EQ(song->tracks.size(), 1u);
    EXPECT_DOUBLE_EQ(song->tracks[0].notes[0].end, 0.5);
}

TEST(MidiReaderTest, smpteDivision){
    const auto song = MidiReader::parse(midi(0, {{0, 0x90, 60, 100, 0x87, 0x68, 0x80, 60, 0}}, 0xE728));
    ASSERT_TRUE(song);
    EXPECT_DOUBLE_EQ(song->duration, 1.0);
}

TEST(MidiReaderTest, errors){
    MidiError error = MidiError::None;
    EXPECT_FALSE(MidiReader::parse({}, &error));
    EXPECT_EQ(error, MidiError::NotMidi);

    EXPECT_FALSE(MidiReader::parse(midi(2, {{}}), &error));
    EXPECT_EQ(error, MidiError::Unsupported);

    EXPECT_FALSE(MidiReader::parse(midi(0, {{0, 0x90, 60}}), &error));
    EXPECT_EQ(error, MidiError::Corrupted);

    EXPECT_FALSE(MidiReader::parse(midi(0, {{0, 60, 100}}), &error));
    EXPECT_EQ(error, MidiError::Corrupted);

    Bytes cut = midi(0, {{0, 0x90, 60, 100, 96, 0x80, 60, 0}});
    cut.resize(cut.size() - 3);
    EXPECT_FALSE(MidiReader::parse(cut, &error));
    EXPECT_EQ(error, MidiError::Corrupted);

    EXPECT_FALSE(MidiReader::load("/nonexistent.mid", &error));
    EXPECT_EQ(error, MidiError::CannotOpen);
}
}
