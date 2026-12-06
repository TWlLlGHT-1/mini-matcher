#include "matching_rule.hpp"

int main() {
    if (can_cross(Side::Buy, 99, 100)) {
        return 1;
    }
    if (!can_cross(Side::Buy, 100, 100)) {
        return 1;
    }
    if (!can_cross(Side::Buy, 101, 100)) {
        return 1;
    }
    if (!can_cross(Side::Sell, 99, 100)) {
        return 1;
    }
    if (!can_cross(Side::Sell, 100, 100)) {
        return 1;
    }
    if (can_cross(Side::Sell, 101, 100)) {
        return 1;
    }
    return 0;
}
