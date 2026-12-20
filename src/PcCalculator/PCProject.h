#pragma once
#include <cstdint>
#include <optional>
#include "PCDefines.h"
#include "PCSnapshot.h"

namespace PCProject{
    constexpr std::uint32_t kFormatVersion = 2;
    enum class Error{
        None,
        NotProject,
        UnsupportedVersion,
        Corrupted
    };

    PCBytes serialize(const PCSnapshot &snapshot);

    std::optional<PCSnapshot> parse(const PCBytes &data, Error *error = nullptr);
}
