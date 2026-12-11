#include "order_book.hpp"

#include <cstdint>
#include <iostream>

namespace {

bool has_best_order(const OrderBook& book, Side side, std::uint64_t order_id) {
    const auto order = book.best(side);
    return order.has_value() && order->order_id == order_id;
}

bool test_full_pool_and_best_buy() {
    OrderBook book{2};
    return book.add_resting(Side::Buy, {1, 1}) &&
           book.add_resting(Side::Buy, {2, 2}) &&
           !book.add_resting(Side::Sell, {3, 3}) &&
           has_best_order(book, Side::Buy, 2);
}

bool test_duplicate_order_ids() {
    OrderBook book{3};
    if (!book.add_resting(Side::Buy, {42, 99}) ||
        !book.add_resting(Side::Sell, {43, 101})) {
        return false;
    }

    if (book.add_resting(Side::Buy, {42, 98}) ||
        book.add_resting(Side::Sell, {42, 100}) ||
        book.add_resting(Side::Buy, {43, 98}) ||
        book.add_resting(Side::Sell, {43, 100})) {
        return false;
    }

    return book.add_resting(Side::Sell, {44, 100}) &&
           has_best_order(book, Side::Buy, 42) &&
           has_best_order(book, Side::Sell, 44);
}

bool test_cancel() {
    OrderBook book{5};
    if (book.cancel(102) ||
        !book.add_resting(Side::Sell, {101, 60}) ||
        !book.add_resting(Side::Sell, {102, 50}) ||
        !book.add_resting(Side::Sell, {103, 50}) ||
        !book.add_resting(Side::Sell, {104, 50}) ||
        !book.add_resting(Side::Buy, {201, 40})) {
        return false;
    }

    if (!book.cancel(103) || book.cancel(103) ||
        !has_best_order(book, Side::Sell, 102)) {
        return false;
    }
    if (!book.cancel(102) || !has_best_order(book, Side::Sell, 104)) {
        return false;
    }
    if (!book.cancel(104) || !has_best_order(book, Side::Sell, 101)) {
        return false;
    }

    return book.add_resting(Side::Sell, {105, 55}) &&
           has_best_order(book, Side::Sell, 105) &&
           book.cancel(201) && !book.best(Side::Buy).has_value();
}

}  // namespace

int main() {
    if (!test_full_pool_and_best_buy()) {
        std::cerr << "Full pool or best buy check failed\n";
        return 1;
    }
    if (!test_duplicate_order_ids()) {
        std::cerr << "Duplicate order ID or slot reuse check failed\n";
        return 1;
    }
    if (!test_cancel()) {
        std::cerr << "Cancellation, price priority, or slot reuse check failed\n";
        return 1;
    }
    return 0;
}
