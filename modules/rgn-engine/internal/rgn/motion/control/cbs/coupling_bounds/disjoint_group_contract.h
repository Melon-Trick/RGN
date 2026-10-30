#pragma once
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>

#include <array>
#include <concepts>
#include <cstddef>
#include <optional>
namespace rgn::coordination_detail {
struct CbsPositivePair {
    std::size_t first, second;
    double current, lowerBound;
};
enum class CbsGroupSelectionState {
    absent,
    ready,
    normalized,
    infeasible
};
struct CbsDisjointGroup {
    double gain{};
    std::array<std::optional<std::size_t>, 2> additional{};
    // Optional real-sum improvement, separately certified and downward bounded.
    // gain remains the original native pair improvement; a coupling accumulator
    // encloses the whole canonical objective before using realGain.
    std::optional<double> realGain;
    // Complete canonical two-term floor, usable directly only when the whole
    // objective consists of this pair. Never add this absolute floor to a sum.
    std::optional<double> pairFloor;
    CbsDisjointGroup() = default;
    CbsDisjointGroup(double nativeGain,
                     std::optional<std::size_t> third,
                     std::optional<double> real = std::nullopt,
                     std::optional<double> floor = std::nullopt)
        : gain(nativeGain), additional{{third, std::nullopt}}, realGain(real), pairFloor(floor) {}
};
struct CbsGroupSelection {
    CbsGroupSelectionState state{CbsGroupSelectionState::absent};
    CbsDisjointGroup group;
    bool normalized{};
};
// A selector borrows a certified positive pair, query/node/oracle and a readonly
// membership predicate. It returns an admissible objective improvement using
// those two agents and up to two additional unused agents. It owns no retained
// context, node, callback or PMR resource. Extra queries must be admitted by
// context.expand; physical certification/normalization remains in the oracle.
// Infeasible and normalized are distinct; an absent group changes no state.
template <class Selector, class Context, class Node, class Oracle, class Used>
concept CbsDisjointGroupSelection = CbsMatchingPairOracle<Oracle>
                                    && requires(const Selector& selector,
                                                Context& context,
                                                Node& node,
                                                const Oracle& oracle,
                                                CbsPositivePair pair,
                                                const Used& used) {
                                           {
                                               selector(context, node, oracle, pair, used)
                                           } -> std::same_as<CbsGroupSelection>;
                                       };
// Query-local objective aggregation is separate from group selection/traversal.
// add consumes an admissible group; value uses the canonical node objective.
// Neither operation retains a group or allocates/queries physical state.
template <class Accumulator>
concept CbsDisjointGroupObjective = requires(Accumulator& sum, CbsDisjointGroup group) {
    { sum.add(group) } -> std::same_as<void>;
    { sum.value() } -> std::same_as<double>;
};
// Traversals preserve context order and pay before every candidate pair, even
// when its second agent is already used. Scratch is local context.memory only;
// normalization/infeasibility/exception destroy it before the caller resumes.
template <class Traversal,
          class Context,
          class Node,
          class Oracle,
          class Selector,
          class Accumulator>
concept CbsDisjointGroupTraversal = CbsDisjointGroupObjective<Accumulator>
                                    && requires(const Traversal& traversal,
                                                Context& context,
                                                Node& node,
                                                const Oracle& oracle,
                                                const Selector& selector,
                                                Accumulator& sum) {
                                           {
                                               traversal(context, node, oracle, selector, sum)
                                           } -> std::same_as<CbsPairMatchingResult>;
                                       };
} // namespace rgn::coordination_detail
