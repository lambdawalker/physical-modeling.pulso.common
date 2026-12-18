// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include <type_traits>

namespace pm::engines::strike {
// Each instrument defines its own enum. Value 0 selects the instrument's
// default stroke. Values 1..AreaCount address independent 7-bit XY grids.
template<class Area, unsigned AreaCount>
struct Point {
    static_assert(std::is_enum_v<Area> && AreaCount > 0 && AreaCount <= 1024);
    static constexpr unsigned maxCode = AreaCount * 128u * 128u;
    Area face{};
    std::uint8_t x = 64, y = 64;
    constexpr bool operator==(const Point&) const = default;

    // A read-only host meter can carry every valid code exactly in a float.
    constexpr unsigned pack() const {
        unsigned id = static_cast<unsigned>(face);
        if (!id || id > AreaCount || x > 127 || y > 127) return 0;
        return 1u + x + 128u * y + (id - 1u) * 16384u;
    }
    static constexpr Point unpack(unsigned code) {
        if (!code || code > maxCode) return {};
        --code;
        return {static_cast<Area>(1 + (code >> 14)),
                std::uint8_t(code & 127), std::uint8_t((code >> 7) & 127)};
    }
};

// A UI tap is one message, independent of concurrent controller updates.
// Action is a product-defined key or pad index. Both fields use 7 bits.
template<class Position>
struct Strike {
    static_assert(Position::maxCode <= (UINT32_MAX >> 14));
    int action = 0, velocity = 0;
    Position point{};
    constexpr std::uint32_t pack() const {
        if (unsigned(action) > 127 || unsigned(velocity) > 127) return 0;
        return (point.pack() << 14) | (unsigned(velocity) << 7) | unsigned(action);
    }
    static constexpr Strike unpack(std::uint32_t word) {
        return {int(word & 127), int((word >> 7) & 127), Position::unpack(word >> 14)};
    }
};
} // namespace pm::engines::strike
