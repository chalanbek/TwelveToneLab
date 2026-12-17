#include "MidiTime.h"

#include <cmath>
#include <regex>

namespace MidiTime{

std::optional<double> parse(const std::string &text){
    static const std::regex pattern(R"(^\s*(?:(\d{1,4}):)?(\d{1,6})(?:[.,](\d{1,6}))?\s*$)");
    std::smatch match;
    if(!std::regex_match(text, match, pattern)) return std::nullopt;

    double seconds = std::stod(match[2].str());
    if(match[3].matched)
        seconds += std::stod(match[3].str()) / std::pow(10.0, static_cast<double>(match[3].length()));
    if(!match[1].matched) return seconds;

    if(seconds >= 60.0) return std::nullopt;
    return std::stod(match[1].str()) * 60.0 + seconds;
}

std::string format(double seconds){
    const long long total = std::llround(std::fmax(seconds, 0.0) * 1000.0);
    const std::string rest = std::to_string(100000 + total % 60000);
    return std::to_string(total / 60000) + ':' + rest.substr(1, 2) + '.' + rest.substr(3, 3);
}

}
