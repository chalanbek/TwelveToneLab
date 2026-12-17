#include "MidiViewer/MidiTime.h"

#include <gtest/gtest.h>

namespace {
TEST(MidiTimeTest, parse){
    EXPECT_EQ(MidiTime::parse("12"), 12.0);
    EXPECT_EQ(MidiTime::parse(" 75,5 "), 75.5);
    EXPECT_EQ(MidiTime::parse("1:05.250"), 65.25);
    EXPECT_FALSE(MidiTime::parse(""));
    EXPECT_FALSE(MidiTime::parse("-1"));
    EXPECT_FALSE(MidiTime::parse("1:60"));
    EXPECT_FALSE(MidiTime::parse("1:2:3"));
}

TEST(MidiTimeTest, format){
    EXPECT_EQ(MidiTime::format(0.0), "0:00.000");
    EXPECT_EQ(MidiTime::format(65.25), "1:05.250");
    EXPECT_EQ(MidiTime::format(59.9999), "1:00.000");
}
}
