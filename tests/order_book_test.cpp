#include "order_book.hpp"
#include "order_pool.hpp"

int main(){
    OrderBook order_book{2};
    Order order_1{1,1};
    Order order_2{2,2};
    Order order_3{3,3};
    bool jud_1 = order_book.add_resting(Side::Buy,order_1);
    bool jud_2 = order_book.add_resting(Side::Buy,order_2);
    bool jud_3 = order_book.add_resting(Side::Sell,order_3);
    if(!jud_1 || !jud_2 || jud_3)return 1;
    auto order_best=order_book.best(Side::Buy);
    if(!order_best.has_value() || order_best.value().order_id != 2)return 1;
    return 0;
}