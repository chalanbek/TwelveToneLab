#pragma once
#include <string>

namespace MidiTime{
    struct Parts{
        int hours = 0;
        int minutes = 0;
        int seconds = 0;
        int milliseconds = 0;
    };

    Parts split(double seconds);
    double join(const Parts &parts);
    std::string format(double seconds);
}
