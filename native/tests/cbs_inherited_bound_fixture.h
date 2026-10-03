#pragma once

#include <rgn/motion/control/cbs/first_conflict.h>
#include <rgn/motion/control/cbs/inherited_lower_bound.h>
#include <rgn/motion/control/reservation_cbs_search.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace cbs_test {
using namespace rgn;
using namespace rgn::coordination_detail;
// Test-only feasible sets: root {10,11}, first child {11}, second child {10}.
// Current option cost nine is not a feasible goal; its admissible estimate can
// fall below its ancestor without changing the exact partition or objective.
struct RefinementBoundProbe {
    using State = std::pmr::vector<unsigned char>;
    double scale;
    bool reverse;
    template <class Context>
    void initialize(Context&, CbsSearchNode<State>& node) const {
        node.constraints.push_back(0);
    }
    template <class Context>
    std::optional<double> lowerBound(Context&, const CbsSearchNode<State>& node) const {
        const auto route = node.options.front().route;
        return (route == 0 ? 10. : route == 1 ? 9. : route == 2 ? 10. : 11.) * scale;
    }
    template <class Context>
    CbsBranches<CbsSearchNode<State>>
    split(Context& context, const CbsSearchNode<State>& parent, std::size_t, std::size_t) const {
        CbsBranches<CbsSearchNode<State>> result;
        const auto child = [&](std::size_t route) {
            auto node = context.clone(parent);
            node->options.front().route = route;
            node->constraints.front() = static_cast<unsigned char>(route);
            context.assignCost(*node);
            return node;
        };
        if (parent.options.front().route == 0) {
            result.add(child(reverse ? 2 : 1));
            result.add(child(reverse ? 1 : 2));
        } else if (parent.options.front().route == 1) {
            result.add(child(3));
        } else {
            throw std::runtime_error("refinement must not split a goal");
        }
        return result;
    }
};
inline void inheritedLowerBoundSearch() {
    for (double scale : {.125, 1., 8.})
        for (bool reverse : {false, true}) {
            std::size_t admitted{}, work{};
            CbsSearchContext context{
                std::size_t{2},
                std::size_t{16},
                admitted,
                std::pmr::get_default_resource(),
                [](std::size_t,
                   std::optional<CbsOption>,
                   std::span<const CbsFixedOccupancy>,
                   std::optional<CbsOption>) { return std::optional<CbsOption>{{0, 0}}; },
                [](std::size_t, CbsOption first, std::size_t, CbsOption) {
                    return first.route < 2;
                },
                [scale](std::size_t agent, CbsOption option) {
                    return agent == 0 ? (option.route == 0   ? 0.
                                         : option.route == 1 ? 9.
                                         : option.route == 2 ? 10.
                                                             : 11.)
                                            * scale
                                      : 0.;
                },
                [&] { ++work; },
                [](std::span<const CbsOption>) {}};
            RefinementBoundProbe domain{scale, reverse};
            const auto result = searchReservationCbs(context, domain, FirstReservationConflict{});
            std::cout << "inherited bound scale=" << scale << " reverse=" << reverse
                      << " visits=" << work << " admitted=" << admitted << '\n';
            if (result.status != CbsSearchStatus::success || result.cost != 10. * scale
                || result.options.front().route != 2 || work != 2 || admitted != 3)
                throw std::runtime_error("ancestor lower bound lost before frontier insertion");
        }
}
inline void inheritedLowerBoundContract() {
    const auto minimum = [](unsigned mask) {
        double best = 100;
        for (unsigned i = 0; i < 8; ++i)
            if (mask & (1U << i))
                best = std::min(best, static_cast<double>(i + 1) * .25);
        return best;
    };
    std::size_t subsets{}, estimates{};
    for (unsigned parent = 1; parent < 256; ++parent)
        for (unsigned child = parent; child; child = (child - 1) & parent) {
            ++subsets;
            const auto parentMinimum = minimum(parent), childMinimum = minimum(child);
            for (double ancestor : {0., parentMinimum / 2, parentMinimum})
                for (double estimate : {0., childMinimum / 2, childMinimum}) {
                    ++estimates;
                    const auto bound = CbsInheritedLowerBound::combine(estimate, ancestor);
                    if (!std::isfinite(bound) || bound < estimate || bound < ancestor
                        || bound > childMinimum
                        || CbsInheritedLowerBound::combine(bound, ancestor) != bound
                        || CbsInheritedLowerBound::combine(childMinimum, ancestor) != childMinimum)
                        throw std::runtime_error("inadmissible inherited bound on a nested set");
                }
        }
    for (double value :
         {std::numeric_limits<double>::min(), .125, 1., std::numeric_limits<double>::max()}) {
        const auto next = std::nextafter(value, 0.);
        if (CbsInheritedLowerBound::combine(next, value) != value
            || CbsInheritedLowerBound::combine(value, next) != value)
            throw std::runtime_error("inherited bound changed a rounded estimate");
    }
    std::cout << "inherited bound subsets=" << subsets << " estimates=" << estimates << '\n';
}
} // namespace cbs_test
