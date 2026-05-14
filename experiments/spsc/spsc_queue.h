#pragma once

#include <array>
#include <atomic>
#include <cstddef>

template <typename T, size_t SIZE>
class SPSCQueue {
    static_assert((SIZE & (SIZE - 1)) == 0, "SIZE must be a power of 2");

public:
    bool try_push(const T& item) {
        const size_t current_head = head.load(std::memory_order_relaxed);
        const size_t current_tail = tail.load(std::memory_order_acquire);

        if (current_head - current_tail >= SIZE) {
            return false;   // full
        }

        buffer[current_head & MASK] = item;
        head.store(current_head + 1, std::memory_order_release);
        return true;
    }

    bool try_pop(T& item) {
        const size_t current_tail = tail.load(std::memory_order_relaxed);
        const size_t current_head = head.load(std::memory_order_acquire);

        if (current_head == current_tail) {
            return false;   // empty
        }

        item = buffer[current_tail & MASK];
        tail.store(current_tail + 1, std::memory_order_release);
        return true;
    }

    size_t size() const {
        return head.load(std::memory_order_acquire) -
               tail.load(std::memory_order_acquire);
    }

private:
    static constexpr size_t MASK = SIZE - 1;

    alignas(64) std::atomic<size_t> head{0};
    alignas(64) std::atomic<size_t> tail{0};
    alignas(64) std::array<T, SIZE> buffer{};
};
