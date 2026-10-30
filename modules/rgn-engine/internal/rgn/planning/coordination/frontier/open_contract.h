#pragma once
#include <concepts>
#include <memory_resource>
#include <utility>
namespace rgn::coordination_detail {
// Query-local, non-copyable/non-mobile owner of admitted nodes and PMR storage.
// Push adds one node, pop removes one (nonempty precondition), clear releases
// every payload but may retain capacity. Borrowed memory outlives the query.
// Ordering belongs to the chosen search family's guarantee, not this port.
// Geometry, canonical admission, budgets and strategy selection stay outside.
template <class Open, class Node>
concept CbsOpenOwner = !std::copy_constructible<Open> && !std::move_constructible<Open>
                       && requires(Open& open, const Open& view, Node node) {
                              { open.pop() } -> std::same_as<Node>;
                              { view.empty() } -> std::same_as<bool>;
                              { open.clear() } -> std::same_as<void>;
                          };
template <class Open, class Node>
concept CbsOpenQueue = CbsOpenOwner<Open, Node> && requires(Open& open, Node node) {
    { open.push(std::move(node)) } -> std::same_as<void>;
};
// Borrowed only during construction. A factory returns a directly constructed
// owner: guaranteed copy elision, no move/copy or retained factory reference.
template <class Factory, class Open>
concept CbsOpenFactory = requires(const Factory& factory, std::pmr::memory_resource* memory) {
    { factory.make(memory) } -> std::same_as<Open>;
};
} // namespace rgn::coordination_detail
