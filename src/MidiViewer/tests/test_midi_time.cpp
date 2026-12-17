#include "MidiViewer/MidiTime.h"

#include <gtest/gtest.h>

namespace {
TEST(MidiTimeTest, splitAndJoin){
    const MidiTime::Parts parts = MidiTime::split(3723.456);
    EXPECT_EQ(parts.hours, 1);
    EXPECT_EQ(parts.minutes, 2);
    EXPECT_EQ(parts.seconds, 3);
    EXPECT_EQ(parts.milliseconds, 456);
    EXPECT_DOUBLE_EQ(MidiTime::join(parts), 3723.456);
    EXPECT_EQ(MidiTime::split(-1.0).milliseconds, 0);
}

TEST(MidiTimeTest, format){
    EXPECT_EQ(MidiTime::format(0.0), "0:00.000");
    EXPECT_EQ(MidiTime::format(65.25), "1:05.250");
    EXPECT_EQ(MidiTime::format(59.9999), "1:00.000");
    EXPECT_EQ(MidiTime::format(3600.0), "1:00:00.000");
}
}
