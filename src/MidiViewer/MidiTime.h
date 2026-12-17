#pragma once
#include <optional>
#include <string>

namespace MidiTime{
    std::optional<double> parse(const std::string &text);
    std::string format(double seconds);
}
