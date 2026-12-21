#include "order_pool.hpp"

int main() {
    OrderPool pool(1);
    const Order first{1, 1, 1};
    const Order second{2, 2, 1};

    const auto slot = pool.try_insert(first);
    if (!slot || pool.at(*slot).order.order_id != first.order_id) {
        return 1;
    }

    // A failed insertion into a full pool must leave the first order intact.
    if (pool.try_insert(second) || pool.at(*slot).order.order_id != first.order_id) {
        return 1;
    }

    if (!pool.remove(*slot)) {
        return 1;
    }
    const auto reused = pool.try_insert(second);
    if (!reused || *reused != *slot || pool.at(*reused).order.order_id != second.order_id) {
        return 1;
    }
    return 0;
}
