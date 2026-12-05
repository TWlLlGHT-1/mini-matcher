#include "order_pool.hpp"
#include <cassert>

int main(){
    {
        Order order_A{1,1};
        OrderPool order_pool(1);
        auto slot=order_pool.try_insert(order_A);
        assert(slot.has_value());
        auto order_B=order_pool.get(slot.value());
        assert(order_B.value().order_id==order_A.order_id);
        Order order_C{2,2};
        auto slot1=order_pool.try_insert(order_C);
        assert(!slot1.has_value());
        order_B=order_pool.get(slot.value());
        assert(order_B.value().order_id==order_A.order_id);
        order_pool.remove(slot.value());
        auto slot2=order_pool.try_insert(order_C);
        assert(slot2==slot);
    }
    return 0;
}