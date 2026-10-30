#pragma once
#include <concepts>
#include <cstddef>
#include <memory>
#include <memory_resource>
#include <vector>
namespace rgn::coordination_detail {
enum class CbsNodeRetentionResult {
    whole,
    canonical,
    unsupported,
    insufficientMemory,
    notPresent
};
// Complete immutable canonical state/options, not a fingerprint. It determines
// all descendants; cost, inherited floor and serial do not participate in key
// equality. Mutable unadmitted nodes own these fields, admission freezes them.
// Comparisons are pure/nonthrowing and complete; nothrow moves preserve their
// values and borrowed PMR. The same resource admits control-block overlap.
template <class Key>
concept CbsOwnedCanonicalKey = requires(const Key& key) {
    typename Key::State;
    typename Key::Option;
    { key.options } -> std::same_as<const std::pmr::vector<typename Key::Option>&>;
    { key.constraints } -> std::same_as<const typename Key::State&>;
    { key.options < key.options } -> std::convertible_to<bool>;
    { key.constraints != key.constraints } -> std::convertible_to<bool>;
    { key.constraints < key.constraints } -> std::convertible_to<bool>;
};
// Serial query-local storage policy called after the node is popped and every
// child is prepared/admitted. No algorithm, host callback, cost or work charge.
// A canonical transfer preserves ALL options/constraints and the ordering/equal
// classes. The policy may borrow PMR, allocates only there, never retain it.
// No further node use after successful transfer. Other strong/weak node aliases
// are unsupported; known strong aliases and throwing moves keep the whole node.
// Allocation refusal is optional and keeps the original fields/tree entry.
template <class Policy, class Context, class Frontier, class Node>
concept CbsExpandedNodeRetention = requires(
    const Policy& policy, Context& context, Frontier& frontier, std::shared_ptr<Node>& node) {
    { policy(context, frontier, node) } -> std::same_as<CbsNodeRetentionResult>;
};
} // namespace rgn::coordination_detail
