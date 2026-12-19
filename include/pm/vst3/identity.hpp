// SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <cstdint>
#include <cstdio>

namespace pm::vst3 {
// DPF combines this word with the product's existing four-byte brand and
// component type. The high byte is outside the legacy ASCII ID space.
constexpr uint32_t id(uint32_t version, bool multi) noexcept {
    return (multi ? 0x81000000u : 0x80000000u) | version;
}

inline auto display(const char* product, uint32_t version) noexcept {
    std::array<char, 64> text{};
    std::snprintf(text.data(), text.size(), "%s %u.%u.%u", product,
                  version >> 16, (version >> 8) & 255u, version & 255u);
    return text;
}
}
