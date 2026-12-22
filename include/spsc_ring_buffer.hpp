#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <vector>

template <typename T>
class SpscRingBuffer {
    static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
    static_assert(std::is_default_constructible_v<T>, "T must be default constructible");
    static_assert(std::is_nothrow_copy_constructible_v<T>, "Copy construction must not throw");
    static_assert(std::is_nothrow_copy_assignable_v<T>, "Copy assignment must not throw");
    static_assert(std::is_nothrow_move_constructible_v<T>, "Move construction must not throw");
    static_assert(!std::is_same_v<T, bool>, "Packed vector<bool> slots are not supported");

public:
    explicit SpscRingBuffer(std::size_t capacity);

    SpscRingBuffer(const SpscRingBuffer&) = delete;
    SpscRingBuffer& operator=(const SpscRingBuffer&) = delete;
    SpscRingBuffer(SpscRingBuffer&&) = delete;
    SpscRingBuffer& operator=(SpscRingBuffer&&) = delete;

    [[nodiscard]] bool try_push(const T& value) noexcept;
    [[nodiscard]] std::optional<T> try_pop() noexcept;
    [[nodiscard]] std::size_t capacity() const noexcept;

private:
    static std::size_t checked_capacity(std::size_t capacity);
    static constexpr std::size_t kCacheLineSize = 64;

    const std::size_t capacity_;
    const std::size_t mask_;
    std::vector<T> buffer_;

    alignas(kCacheLineSize) std::atomic<std::size_t> write_index_{0};
    alignas(kCacheLineSize) std::atomic<std::size_t> read_index_{0};
    alignas(kCacheLineSize) std::size_t cached_read_index_{0};
    alignas(kCacheLineSize) std::size_t cached_write_index_{0};
};

template <typename T>
std::size_t SpscRingBuffer<T>::checked_capacity(std::size_t capacity) {
    if (capacity == 0 || (capacity & (capacity - 1)) != 0) {
        throw std::invalid_argument("ring buffer capacity must be a power of two");
    }
    return capacity;
}

template <typename T>
SpscRingBuffer<T>::SpscRingBuffer(std::size_t capacity)
    : capacity_(checked_capacity(capacity)),
      mask_(capacity_ - 1),
      buffer_(capacity_) {}

template <typename T>
bool SpscRingBuffer<T>::try_push(const T& value) noexcept {
    const auto write = write_index_.load(std::memory_order_relaxed);
    if (write - cached_read_index_ == capacity_) {
        cached_read_index_ = read_index_.load(std::memory_order_acquire);
        if (write - cached_read_index_ == capacity_) {
            return false;
        }
    }

    buffer_[write & mask_] = value;
    write_index_.store(write + 1, std::memory_order_release);
    return true;
}

template <typename T>
std::optional<T> SpscRingBuffer<T>::try_pop() noexcept {
    const auto read = read_index_.load(std::memory_order_relaxed);
    if (read == cached_write_index_) {
        cached_write_index_ = write_index_.load(std::memory_order_acquire);
        if (read == cached_write_index_) {
            return std::nullopt;
        }
    }

    const T& slot = buffer_[read & mask_];
    T value = slot;
    read_index_.store(read + 1, std::memory_order_release);
    return value;
}

template <typename T>
std::size_t SpscRingBuffer<T>::capacity() const noexcept {
    return capacity_;
}
