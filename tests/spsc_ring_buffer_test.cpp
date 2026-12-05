#include "spsc_ring_buffer.hpp"
#include <cassert>

int main(){
    SpscRingBuffer spsc_ring_buffer{2};
    bool pushed=spsc_ring_buffer.try_push(10);
    assert(pushed);
    pushed=spsc_ring_buffer.try_push(20);
    assert(pushed);
    pushed=spsc_ring_buffer.try_push(30);
    assert(!pushed);
    auto poped=spsc_ring_buffer.try_pop();
    assert(poped.value() == 10);
    pushed=spsc_ring_buffer.try_push(30);
    assert(pushed);
    poped=spsc_ring_buffer.try_pop();
    assert(poped.value() == 20);
    poped=spsc_ring_buffer.try_pop();
    assert(poped.value() == 30);
    poped=spsc_ring_buffer.try_pop();
    assert(!poped.has_value());
    return 0;
}