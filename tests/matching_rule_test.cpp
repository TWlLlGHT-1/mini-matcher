#include <cassert>
#include "matching_rule.hpp"
int main(){
    assert(!can_cross(Side::Buy,99, 100));
    assert(can_cross(Side::Buy,100, 100));
    assert(can_cross(Side::Buy,101, 100));
    assert(can_cross(Side::Sell,99, 100));
    assert(can_cross(Side::Sell,100, 100));
    assert(!can_cross(Side::Sell,101, 100));
}