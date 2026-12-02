#pragma once
enum class Side { Buy, Sell };

bool can_cross(Side incoming_side,
               int limit_price_ticks,
               int best_opposite_price_ticks);