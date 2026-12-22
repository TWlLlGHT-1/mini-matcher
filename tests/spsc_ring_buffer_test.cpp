#include "spsc_ring_buffer.hpp"

#include <stdexcept>
#include <thread>

bool test_capacity() {
    SpscRingBuffer<int> queue{1};
    static_assert(noexcept(queue.try_push(1)));
    static_assert(noexcept(queue.try_pop()));
    static_assert(noexcept(queue.capacity()));

    if (queue.capacity() != 1 || !queue.try_push(10) || queue.try_push(20)) {
        return false;
    }
    return queue.try_pop() == 10 && !queue.try_pop() &&
           queue.try_push(30) && queue.try_pop() == 30;
}

bool rejects_capacity(std::size_t capacity) {
    try {
        SpscRingBuffer<int> queue{capacity};
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

bool test_thread_transfer() {
    SpscRingBuffer<int> spsc_ring_buffer{2};
    constexpr int kCount = 10000;
    bool sequence_ok = true;

    std::thread producer([&spsc_ring_buffer] {
        int value = 0;
        while (value < kCount) {
            if (spsc_ring_buffer.try_push(value)) {
                ++value;
            }
        }
    });

    std::thread consumer([&spsc_ring_buffer, &sequence_ok] {
        int expected = 0;
        while (expected < kCount) {
            const auto value = spsc_ring_buffer.try_pop();
            if (!value.has_value()) {
                continue;
            }
            if (*value != expected) {
                sequence_ok = false;
            }
            ++expected;
        }
    });

    producer.join();
    consumer.join();

    return sequence_ok && !spsc_ring_buffer.try_pop().has_value();
}

int main() {
    if (!test_capacity() || !rejects_capacity(0) || !rejects_capacity(3)) {
        return 1;
    }

    {
        SpscRingBuffer<int> spsc_ring_buffer{2};
        bool pushed = spsc_ring_buffer.try_push(10);
        if (!pushed) {
            return 1;
        }
        pushed = spsc_ring_buffer.try_push(20);
        if (!pushed) {
            return 1;
        }
        pushed = spsc_ring_buffer.try_push(30);
        if (pushed) {
            return 1;
        }

        auto popped = spsc_ring_buffer.try_pop();
        if (popped != 10) {
            return 1;
        }
        pushed = spsc_ring_buffer.try_push(30);
        if (!pushed) {
            return 1;
        }
        popped = spsc_ring_buffer.try_pop();
        if (popped != 20) {
            return 1;
        }
        popped = spsc_ring_buffer.try_pop();
        if (popped != 30) {
            return 1;
        }
        popped = spsc_ring_buffer.try_pop();
        if (popped.has_value()) {
            return 1;
        }
    }

    {
        if (!test_thread_transfer()) {
            return 1;
        }
    }
    return 0;
}
