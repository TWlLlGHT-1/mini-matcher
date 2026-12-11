#include "order_pool.hpp"

int main(){
    {
        Order order_A{1, 1, 1};
        OrderPool order_pool(1);
        auto slot=order_pool.try_insert(order_A);
        if (!slot.has_value()) {
            return 1;
        }
        auto order_B=order_pool.get(slot.value());
        if (!order_B.has_value() || order_B.value().order_id != order_A.order_id) {
            return 1;
        }
        Order order_C{2, 2, 1};
        auto slot1=order_pool.try_insert(order_C);
        if (slot1.has_value()) {
            return 1;
        }
        order_B=order_pool.get(slot.value());
        if (!order_B.has_value() || order_B.value().order_id != order_A.order_id) {
            return 1;
        }
        order_pool.remove(slot.value());
        auto slot2=order_pool.try_insert(order_C);
        if (slot2 != slot) {
            return 1;
        }
    }
    return 0;
}
