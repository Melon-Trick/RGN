#pragma once
#include <concepts>
namespace rgn::coordination_detail {
// Copyable strict weak order, owned by the heap. Const comparisons preserve
// immutable priorities, do not throw, and do not change geometry, accounting or keys.
template <class Order, class Node>
concept CbsOpenOrder =
    std::copy_constructible<Order> && requires(const Order& order, const Node& a, const Node& b) {
        { order(a, b) } -> std::same_as<bool>;
    };
} // namespace rgn::coordination_detail
