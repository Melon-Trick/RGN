#pragma once
#include <rgn/framework/ordering/integral_sequence.h>
#include <rgn/motion/control/reservation_cbs_search.h>

#include <compare>
#include <cstdint>
namespace rgn::coordination_detail {
// Finite route/departure catalog: each fixed equality removes one dimension.
// The other branch retains the whole strictly greater option tail. Both
// branches preserve the common objective.
class ReservationCbsOptionDomain {
public:
    struct State {
        explicit State(std::pmr::memory_resource* memory) : fixed(memory) {}
        std::pmr::vector<std::uint8_t> fixed;
        auto operator<=>(const State& other) const noexcept {
            return foundation_detail::compareIntegralSequences<std::uint8_t>(fixed, other.fixed);
        }
        bool operator==(const State& other) const noexcept {
            return (*this <=> other) == 0;
        }
    };
    using Node = CbsSearchNode<State>;
    template <class Context>
    std::optional<double> prepare(Context&, const Node& node) const {
        return node.cost;
    }
    template <class Context>
    void initialize(Context& context, Node& node) const {
        node.constraints.fixed.resize(context.count);
    }
    template <class Context>
    CbsBranches<Node>
    split(Context& context, const Node& node, std::size_t moving, std::size_t anchor) const {
        CbsBranches<Node> result;
        if (node.constraints.fixed[moving])
            std::swap(moving, anchor);
        if (node.constraints.fixed[moving])
            return result;
        std::pmr::vector<CbsFixedOccupancy> fixed(context.memory);
        fixed.reserve(context.count);
        for (std::size_t a = 0; a < context.count; ++a)
            if (node.constraints.fixed[a])
                fixed.push_back({a, node.options[a]});
        if (!node.constraints.fixed[anchor]) {
            const auto option = context.earliest(anchor, node.options[anchor], fixed, std::nullopt);
            if (option) {
                auto child = context.clone(node);
                child->options[anchor] = *option;
                context.assignCost(*child);
                result.add(std::move(child));
            }
            fixed.push_back({anchor, node.options[anchor]});
        }
        auto child = context.clone(node);
        child->constraints.fixed[anchor] = true;
        for (std::size_t a = 0; a < context.count; ++a)
            if (!child->constraints.fixed[a]) {
                const auto option = context.earliest(a, std::nullopt, fixed, node.options[a]);
                if (!option)
                    return result;
                child->options[a] = *option;
            }
        context.assignCost(*child);
        result.add(std::move(child));
        return result;
    }
};
} // namespace rgn::coordination_detail
