// SPDX-License-Identifier: MIT
#pragma once
#include <atomic>
#include <bit>
#include <type_traits>

namespace pm::audio {
// One UI producer, one audio consumer. A full queue rejects the newest event.
// A drain sees one snapshot, so arrivals during a block wait for the next one.
template<class Event, unsigned Capacity>
class EventQueue {
    static_assert(std::has_single_bit(Capacity)); // indices wrap with the counters
    static_assert(std::is_trivially_copyable_v<Event>);
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    Event queue[Capacity]{};
    std::atomic<unsigned> head{0}, tail{0};
public:
    bool push(const Event& event) noexcept {
        unsigned end = tail.load(std::memory_order_relaxed);
        if (end - head.load(std::memory_order_acquire) >= Capacity) return false;
        queue[end % Capacity] = event;
        tail.store(end + 1, std::memory_order_release);
        return true;
    }

    template<class Play> void drain(Play&& play) {
        unsigned begin = head.load(std::memory_order_relaxed);
        const auto end = tail.load(std::memory_order_acquire);
        while (begin != end) {
            const Event& event = queue[begin++ % Capacity];
            play(event);
        }
        head.store(end, std::memory_order_release);
    }
};
} // namespace pm::audio
