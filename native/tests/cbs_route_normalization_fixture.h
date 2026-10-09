#pragma once

#include <rgn/motion/control/cbs/route_support_normalization.h>
#include <rgn/motion/control/reservation_cbs_relative_domain.h>
#include <rgn/motion/control/reservation_cbs_search.h>

#include <array>
#include <memory_resource>
#include <stdexcept>

namespace cbs_test::route_support {
template <class Domain = rgn::coordination_detail::ReservationCbsRelativeDomain>
inline void normalization() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    using Node = typename Domain::Node;
    // Independent expected unary minima, then cancellation at each visited route.
    // All mutations concern a clone that has not entered a frontier.
    for (bool reverse : {false, true})
        for (bool keepSecond : {false, true})
            for (std::size_t failAt : {0U, 1U, 2U}) {
                std::array<std::byte, 4096> storage{};
                std::pmr::monotonic_buffer_resource memory(
                    storage.data(), storage.size(), std::pmr::null_memory_resource());
                std::size_t admitted{}, work{};
                const auto earliest = [](std::size_t,
                                         std::optional<CbsOption>,
                                         std::span<const CbsFixedOccupancy>,
                                         std::optional<CbsOption>,
                                         std::optional<std::size_t> route = std::nullopt) {
                    return std::optional<CbsOption>{{route.value_or(0), 0}};
                };
                const auto cost = [](std::size_t agent, CbsOption option) {
                    return double(agent + 1) + double(option.route);
                };
                CbsSearchContext context{std::size_t{2},
                                         std::size_t{2},
                                         admitted,
                                         &memory,
                                         earliest,
                                         [](std::size_t, CbsOption, std::size_t, CbsOption) {
                                             return std::optional<double>{};
                                         },
                                         cost,
                                         [&] {
                                             if (++work == failAt)
                                                 throw query_detail::QueryFailure(
                                                     PathStatus::cancelled);
                                         },
                                         [](std::span<const CbsOption>) {}};
                Node parent(&memory);
                parent.options = {{0, 0}, {0, 0}};
                parent.constraints.routes = {3, 3};
                context.assignCost(parent);
                auto child = context.clone(parent);
                const auto a = reverse ? 1U : 0U, b = reverse ? 0U : 1U;
                const CbsRouteSupportNormalization policy;
                static_assert(CbsRouteSupportNormalizer<decltype(policy), decltype(context), Node>);
                const std::size_t expectedWork = keepSecond ? 1 : 2;
                bool cancelled = false;
                try {
                    const auto status = policy(context, *child, a, b, {2, keepSecond ? 3U : 2U});
                    if (status != CbsRouteNormalizationStatus::changed
                        || child->options[a] != CbsOption{1, 0}
                        || child->options[b] != CbsOption{keepSecond ? 0U : 1U, 0}
                        || child->cost != (keepSecond ? 4 : 5) || work != expectedWork)
                        throw std::runtime_error("route normalization changed unary minima");
                    const auto same = policy(context, *child, a, b, {2, keepSecond ? 3U : 2U});
                    if (same != CbsRouteNormalizationStatus::unchanged || work != expectedWork)
                        throw std::runtime_error("unchanged support repeated departure work");
                    const auto dead = policy(context, *child, a, b, {0, 2});
                    if (dead != CbsRouteNormalizationStatus::infeasible || work != expectedWork)
                        throw std::runtime_error("empty support queried an impossible departure");
                } catch (const query_detail::QueryFailure& error) {
                    cancelled = error.status == PathStatus::cancelled;
                }
                if (cancelled != (failAt && failAt <= expectedWork) || admitted
                    || parent.options.size() != 2 || parent.options[0] != CbsOption{0, 0}
                    || parent.options[1] != CbsOption{0, 0} || parent.constraints.routes.size() != 2
                    || parent.constraints.routes[0] != 3 || parent.constraints.routes[1] != 3
                    || parent.cost != 3)
                    throw std::runtime_error("normalization mutated an admitted parent or refusal");
            }
}
} // namespace cbs_test::route_support
