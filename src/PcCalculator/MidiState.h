#pragma once
#include <vector>
#include "PCDefines.h"

struct MidiState{
    PCString path;
    PCBytesPtr data;
    std::vector<int> tracks;
    double from = 0.0;
    double to = 0.0;
    bool configured = false;
};
