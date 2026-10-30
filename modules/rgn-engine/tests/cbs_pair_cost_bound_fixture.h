#pragma once
#include <rgn/motion/control/cbs/pairs/fixed_route_pair_cost_bound.h>
#include <rgn/motion/control/cbs/pairs/memoized_pair_cost_bound.h>
#include <rgn/motion/control/cbs/search/kernel.h>

#include <array>
#include <memory_resource>
#include <stdexcept>
namespace cbs_test::pair_cost_bound {
using namespace rgn;
using namespace rgn::coordination_detail;
struct Exclusion {
    std::size_t* calls;
    std::array<CbsOption, 2>* options;
    template <class Context>
    CbsPairEstimate operator()(Context& context,
                               std::size_t,
                               std::size_t,
                               CbsOption first,
                               CbsOption second,
                               std::size_t maximum,
                               double ceiling) const {
        context.expand();
        ++*calls;
        *options = {first, second};
        if (maximum != 7 || ceiling != 100.)
            throw std::runtime_error("pair cost composition changed exclusion parameters");
        return {15., true};
    }
};
inline void composition() {
    std::size_t cases{};
    for (bool reverse : {false, true})
        for (bool high : {false, true})
            for (int mode = 0; mode < 8; ++mode) {
                std::size_t admitted{}, work{}, departures{}, conflicts{}, kernelCalls{};
                std::array<CbsOption, 2> observed{};
                const std::size_t a = reverse ? 1U : 0U, b = reverse ? 0U : 1U;
                const CbsOption first{high ? 63U : 0U, 1}, second{high ? 30U : 1U, 2};
                const auto earliest = [&](std::size_t agent,
                                          std::optional<CbsOption>,
                                          std::span<const CbsFixedOccupancy>,
                                          std::optional<CbsOption> minimum,
                                          std::optional<std::size_t> route =
                                              std::nullopt) -> std::optional<CbsOption> {
                    ++departures;
                    if ((mode == 5 && agent == a) || (mode == 7 && agent == b))
                        throw query_detail::QueryFailure(PathStatus::cancelled);
                    if (((mode == 0 || mode == 7) && agent == a) || (mode == 1 && agent == b))
                        return std::nullopt;
                    if (!minimum || route != minimum->route)
                        throw std::runtime_error("fixed-route pair oracle lost identity/floor");
                    return minimum;
                };
                const auto conflict =
                    [&](std::size_t, CbsOption, std::size_t, CbsOption) -> std::optional<double> {
                    ++conflicts;
                    return mode == 3 ? std::nullopt : std::optional<double>{0.};
                };
                const auto cost = [](std::size_t agent, CbsOption option) {
                    return 5. + double(agent) + double(option.tick);
                };
                CbsSearchContext context{std::size_t{2},
                                         std::size_t{1},
                                         admitted,
                                         std::pmr::null_memory_resource(),
                                         earliest,
                                         conflict,
                                         cost,
                                         [&] {
                                             if (mode == 6)
                                                 throw query_detail::QueryFailure(
                                                     PathStatus::cancelled);
                                             ++work;
                                         },
                                         [](std::span<const CbsOption>) {}};
                const CbsFixedRoutePairCostBound<Exclusion> strategy{
                    Exclusion{&kernelCalls, &observed}};
                static_assert(CbsPairCostBoundStrategy<decltype(strategy), decltype(context)>);
                const double ceiling = mode == 2 ? 14. : 100.;
                bool cancelled = false;
                try {
                    const auto value = strategy(context, a, b, first, second, 7, ceiling);
                    if (mode < 2) {
                        if (value.cost || !value.exact)
                            throw std::runtime_error(
                                "missing unary option became a feasible bound");
                    } else if (mode == 2) {
                        if (value.cost != 14. || value.exact || conflicts || kernelCalls)
                            throw std::runtime_error("unary cutoff invoked geometry/exclusion");
                    } else if (mode == 3) {
                        if (value.cost != 14. || !value.exact || kernelCalls)
                            throw std::runtime_error("free pair invoked exclusion kernel");
                    } else if (mode == 4) {
                        if (value.cost != 15. || !value.exact || observed[0] != first
                            || observed[1] != second || kernelCalls != 1 || work != 1)
                            throw std::runtime_error(
                                "pair cost substitution changed certificate/ownership/credit");
                    }
                } catch (const query_detail::QueryFailure& failure) {
                    cancelled = failure.status == PathStatus::cancelled;
                }
                if (cancelled != (mode >= 5) || departures != (mode == 5 ? 1U : 2U) || admitted
                    || (mode >= 5 && (work || kernelCalls)))
                    throw std::runtime_error("pair cost control order or refusal was changed");
                ++cases;
            }
    if (cases != 32)
        throw std::runtime_error("pair cost composition axis missing");
}
struct Scalar {
    std::size_t* calls;
    CbsPairEstimate* result;
    bool* cancelled;
    template <class Context>
    CbsPairEstimate operator()(Context&,
                               std::size_t a,
                               std::size_t b,
                               CbsOption first,
                               CbsOption second,
                               std::size_t maximum,
                               double) const {
        ++*calls;
        if (a == b || first.tick != 1 || second.tick != 2 || maximum != 7)
            throw std::runtime_error("memoized strategy lost borrowed query parameters");
        if (*cancelled)
            throw query_detail::QueryFailure(PathStatus::cancelled);
        return *result;
    }
};
inline void memoization() {
    std::size_t cases{};
    for (bool reverse : {false, true})
        for (bool high : {false, true})
            for (int mode = 0; mode < 8; ++mode) {
                std::size_t calls{}, reads{};
                bool cancelRead = mode == 4, cancelStrategy = mode == 3;
                CbsPairEstimate expected =
                    mode == 1 ? CbsPairEstimate{} : CbsPairEstimate{20., mode != 2};
                const auto expand = [&] {
                    ++reads;
                    if (cancelRead)
                        throw query_detail::QueryFailure(PathStatus::cancelled);
                };
                using Expand = decltype(expand);
                struct Context {
                    std::size_t maximumNodes;
                    Expand expand;
                };
                Context context{mode == 5 ? 0U : 1U, expand};
                const Scalar strategy{&calls, &expected, &cancelStrategy};
                static_assert(CbsPairCostBoundStrategy<Scalar, Context>);
                CbsMemoizedPairCostBound cache(7,
                                               mode == 6 ? std::pmr::null_memory_resource()
                                                         : std::pmr::new_delete_resource(),
                                               strategy);
                const std::size_t a = reverse ? 1U : 0U, b = reverse ? 0U : 1U;
                const CbsOption first{high ? 63U : 0U, 1}, second{high ? 30U : 1U, 2};
                bool refused = false;
                try {
                    const auto value = cache.certificate(context, a, b, first, second, 18.);
                    if (value.cost != expected.cost || value.exact != expected.exact)
                        throw std::runtime_error("memoization changed scalar value/completeness");
                } catch (const query_detail::QueryFailure& failure) {
                    refused = (failure.status
                               == (mode == 5 ? PathStatus::budgetExceeded : PathStatus::cancelled));
                } catch (const std::bad_alloc&) {
                    refused = mode == 6;
                }
                if (refused != (mode >= 3 && mode <= 6) || reads != 1
                    || calls
                           != (mode == 3                ? 1U
                               : mode >= 4 && mode <= 6 ? 0U
                                                        : 1U))
                    throw std::runtime_error("cache refusal crossed paid read/strategy boundary");
                if (mode == 4 || mode == 5 || mode == 6) {
                    ++cases;
                    continue;
                }
                if (mode == 3) {
                    cancelStrategy = false;
                    static_cast<void>(cache.certificate(context, a, b, first, second, 18.));
                }
                const auto previousCalls = calls, previousReads = reads;
                const auto retained = cache.certificate(context, a, b, first, second, 18.);
                if (calls != previousCalls || reads != previousReads + 1
                    || retained.cost != expected.cost || retained.exact != expected.exact)
                    throw std::runtime_error(
                        "completed certificate was not reused with exactly one paid read");
                if (mode == 2) {
                    expected = {30., true};
                    const auto exact = cache.certificate(context, a, b, first, second, 21.);
                    if (exact.cost != 30. || !exact.exact || calls != previousCalls + 1
                        || reads != previousReads + 2)
                        throw std::runtime_error(
                            "partial cutoff poisoned a less restrictive query");
                }
                if (mode == 7) {
                    const auto primed =
                        cache.estimateAfterProbe(context, a, b, first, second, 18., retained);
                    if (primed.cost != retained.cost || calls != previousCalls
                        || reads != previousReads + 1)
                        throw std::runtime_error(
                            "primed memoization reread or invoked its scalar strategy");
                }
                ++cases;
            }
    if (cases != 32)
        throw std::runtime_error("memoized strategy substitution axis missing");
}
inline void verify() {
    composition();
    memoization();
}
} // namespace cbs_test::pair_cost_bound
