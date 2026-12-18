// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <array>
#include <cstddef>

namespace pm::midi {

// DPF merges note and controller queues. Ordinary CCs at a given sample must
// reach the instrument before notes. Keep each group's original ordering.
// Own one object per processor. The result aliases the caller or the scratch
// array and stays valid until the next call on this instance.
template<class Event, std::size_t Capacity = 512>
class EventOrder {
    static_assert(Capacity > 0);
    std::array<Event, Capacity> ordered_;
    std::array<unsigned, Capacity> indices_;

    static bool controller(const Event& event) noexcept {
        return event.size >= 3 && (event.data[0] & 0xf0) == 0xb0 && event.data[1] < 120;
    }

public:
    static constexpr auto capacity = Capacity;

    [[nodiscard]] const Event* prepare(const Event* events, unsigned count) {
        // Above the negotiated limit preserve the whole input, including its order.
        if (count < 2 || count > Capacity) return events;
        const auto earlier = [events](unsigned i, unsigned j) {
            const auto& a = events[i];
            const auto& b = events[j];
            if (a.frame != b.frame) return a.frame < b.frame;
            if (controller(a) != controller(b)) return controller(a);
            return i < j;
        };
        unsigned k = 1;
        while (k < count && !earlier(k, k - 1)) ++k;
        if (k == count) return events;
        for (unsigned i = 0; i < count; ++i) indices_[i] = i;
        std::sort(indices_.begin(), indices_.begin() + count, earlier);
        for (unsigned i = 0; i < count; ++i) ordered_[i] = events[indices_[i]];
        return ordered_.data();
    }
};

} // namespace pm::midi
