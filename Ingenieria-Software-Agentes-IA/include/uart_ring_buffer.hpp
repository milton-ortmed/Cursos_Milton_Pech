#ifndef UART_RING_BUFFER_HPP
#define UART_RING_BUFFER_HPP

// Cppcheck models the standard library without the compiler's system headers.
// cppcheck-suppress-begin missingIncludeSystem
#include <array>
#include <cstddef>
#include <type_traits>
#include <atomic>
#include <cstring>
// cppcheck-suppress-end missingIncludeSystem

namespace embedded {

// SPSC: one producer calls push; one consumer calls pop and peek.
template <typename T, std::size_t Capacity>
class RingBuffer {
    static_assert(Capacity >= 2, "Capacity must be at least 2");
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of 2");
    static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
    static_assert(std::atomic<std::size_t>::is_always_lock_free,
                  "RingBuffer requires lock-free size_t atomics");

public:
    static constexpr std::size_t Mask = Capacity - 1;

    RingBuffer() : head_(0), tail_(0) {}

    bool push(const T& item) noexcept {
        auto h = head_.load(std::memory_order_relaxed);
        auto t = tail_.load(std::memory_order_acquire);

        if (h - t >= Capacity) {
            return false;
        }

        std::memcpy(&buffer_[h & Mask], &item, sizeof(T));
        head_.store(h + 1, std::memory_order_release);
        return true;
    }

    bool pop(T& out) noexcept {
        auto t = tail_.load(std::memory_order_relaxed);
        auto h = head_.load(std::memory_order_acquire);

        if (h == t) {
            return false;
        }

        std::memcpy(&out, &buffer_[t & Mask], sizeof(T));
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }

    bool peek(T& out) const noexcept {
        auto t = tail_.load(std::memory_order_relaxed);
        auto h = head_.load(std::memory_order_acquire);

        if (h == t) {
            return false;
        }

        std::memcpy(&out, &buffer_[t & Mask], sizeof(T));
        return true;
    }

    std::size_t size() const noexcept {
        return head_.load(std::memory_order_relaxed) - tail_.load(std::memory_order_acquire);
    }

    constexpr std::size_t capacity() const noexcept {
        return buffer_.size();
    }

    bool empty() const noexcept {
        return head_.load(std::memory_order_relaxed) == tail_.load(std::memory_order_relaxed);
    }

    bool full() const noexcept {
        auto h = head_.load(std::memory_order_relaxed);
        auto t = tail_.load(std::memory_order_relaxed);
        return (h - t) >= Capacity;
    }

    // Call only while both the producer and the consumer are stopped.
    void clear() noexcept {
        head_.store(0, std::memory_order_relaxed);
        tail_.store(0, std::memory_order_relaxed);
    }

private:
    std::array<T, Capacity> buffer_{};
    std::atomic<std::size_t> head_;
    std::atomic<std::size_t> tail_;
};

} // namespace embedded

#endif // UART_RING_BUFFER_HPP
