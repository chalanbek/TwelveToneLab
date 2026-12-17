#include "MidiTime.h"

#include <cmath>

namespace MidiTime{

Parts split(double seconds){
    const long long total = std::llround(std::fmax(seconds, 0.0) * 1000.0);
    return {static_cast<int>(total / 3600000),
            static_cast<int>(total / 60000 % 60),
            static_cast<int>(total / 1000 % 60),
            static_cast<int>(total % 1000)};
}

double join(const Parts &parts){
    return parts.hours * 3600.0 + parts.minutes * 60.0 + parts.seconds + parts.milliseconds / 1000.0;
}

std::string format(double seconds){
    const Parts parts = split(seconds);
    auto pad = [](int value, std::size_t width){
        std::string text = std::to_string(value);
        if(text.size() < width) text.insert(0, width - text.size(), '0');
        return text;
    };
    std::string result = pad(parts.minutes, parts.hours ? 2 : 1) + ':' + pad(parts.seconds, 2)
                       + '.' + pad(parts.milliseconds, 3);
    if(parts.hours) result.insert(0, std::to_string(parts.hours) + ':');
    return result;
}

}
