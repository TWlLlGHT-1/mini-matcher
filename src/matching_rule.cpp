#include "matching_rule.hpp"
bool can_cross(Side incoming_side,
               int limit_price_ticks,
               int best_opposite_price_ticks){
    if(incoming_side == Side::Buy){
        return limit_price_ticks>=best_opposite_price_ticks;
    }
    else{
        return limit_price_ticks<=best_opposite_price_ticks;
    }
}
