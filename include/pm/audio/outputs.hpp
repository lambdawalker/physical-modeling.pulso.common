// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cstddef>
#include <span>

namespace pm::audio {

// Zero-based stereo pairs. Reserve the existing room bus even if some voices
// are inactive. Binding is checked once per block, outside the sample loop.
template<std::size_t Voices, std::size_t RoomPair = Voices>
struct Outputs {
    static_assert(Voices > 0 && RoomPair <= Voices);
    static constexpr std::size_t voices = Voices;
    static constexpr std::size_t room = RoomPair;
    static constexpr std::size_t channels = 2 * (voices + 1);

    static constexpr std::size_t pair(std::size_t slot) noexcept {
        return slot + (slot >= room);
    }

    struct Stereo {
        float* left;
        float* right;
    };

    // Use the channel count actually supplied by the host. A missing pair
    // yields an empty result. Check the block once with valid() before mixing.
    struct Block {
        std::span<float* const> buffers;

        [[nodiscard]] bool valid() const noexcept {
            if (buffers.size() != channels) return false;
            for (auto p : buffers) if (!p) return false;
            return true;
        }
        [[nodiscard]] bool clear(std::size_t frames) const noexcept {
            if (!valid()) return false;
            for (auto p : buffers) std::fill_n(p, frames, 0.f);
            return true;
        }
        [[nodiscard]] Stereo voice(std::size_t slot) const noexcept {
            return slot < voices ? bus(pair(slot)) : Stereo{};
        }
        [[nodiscard]] Stereo wet() const noexcept { return bus(room); }

    private:
        Stereo bus(std::size_t index) const noexcept {
            const auto left = 2 * index;
            if (left + 1 >= buffers.size()) return {};
            return {buffers[left], buffers[left + 1]};
        }
    };
};

} // namespace pm::audio
