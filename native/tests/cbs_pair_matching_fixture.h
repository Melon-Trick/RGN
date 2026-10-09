#pragma once
#include <rgn/motion/control/cbs/pairs/pair_matching.h>
#include <rgn/motion/control/reservation/departure/options.h>

#include <algorithm>
#include <array>
#include <bit>
#include <climits>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <new>
#include <optional>
#include <stdexcept>
#include <vector>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_pair_matching_reference.h"
namespace cbs_test::pair_matching {
using Certificate = rgn::coordination_detail::CbsMatchingPairCertificate;
using Result = rgn::coordination_detail::CbsPairMatchingResult;
using Option = rgn::motion_detail::ReservationDepartureOption;
struct Node {
    std::vector<Option> options;
    double cost{};
};
struct Trace {
    std::size_t kind, first, second;
    auto operator<=>(const Trace&) const = default;
};
struct Context {
    std::size_t count;
    std::pmr::memory_resource* memory;
    std::vector<Trace> trace;
    std::size_t mode, limit, work{};
    rgn::PathStatus refusal;
    void expand() {
        if (++work > limit)
            throw rgn::query_detail::QueryFailure(refusal);
        trace.push_back({0, work, 0});
    }
    bool conflict(std::size_t a, Option first, std::size_t b, Option second) {
        trace.push_back({1, a, b});
        return mode != 3 && ((first.route + second.route + a + b) % 3 != 0);
    }
    double cost(std::size_t a, Option option) {
        trace.push_back({2, a, option.route});
        return 1. + double(a) + double(option.tick);
    }
};
struct Outcome {
    std::optional<double> bound;
    bool normalized{}, allocationRefused{};
    double nodeCost{};
    std::size_t work{}, bytes{}, calls{};
    rgn::PathStatus status{rgn::PathStatus::success};
    std::vector<Trace> trace;
    bool operator==(const Outcome&) const = default;
};
template <class Policy>
Outcome run(const Policy& policy,
            std::size_t count,
            std::size_t seed,
            std::size_t mode,
            std::size_t limit,
            rgn::PathStatus refusal,
            std::size_t memoryBytes = 4096) {
    difference_bounds::BoundedMemory memory(memoryBytes);
    Context context{count, &memory, {}, mode, limit, 0, refusal};
    Node node;
    for (std::size_t a = 0; a < count; ++a) {
        node.options.push_back({(seed + a) % 4, (seed + 2 * a) % 5});
        node.cost += 1. + double(a) + double(node.options.back().tick);
    }
    if (mode == 5)
        node.cost = std::numeric_limits<double>::max() * .75;
    std::size_t calls{};
    const auto certificate = [&](std::size_t a, std::size_t b, double current) {
        ++calls;
        context.trace.push_back({3, a, b});
        if (mode == 2)
            return Certificate{std::nullopt, false};
        if (mode == 4) {
            node.cost += 3;
            return Certificate{current, true};
        }
        if (mode == 5)
            return Certificate{std::numeric_limits<double>::max(), false};
        const auto weight = (seed + 3 * a + b) % 7;
        return Certificate{current + (mode == 1 ? -double(weight) : double(weight)), false};
    };
    static_assert(rgn::coordination_detail::
                      CbsPairMatchingPolicy<Policy, Context, Node, decltype(certificate)>);
    Outcome out;
    try {
        const auto result = policy(context, node, certificate);
        out.bound = result.lowerBound;
        out.normalized = result.normalized;
    } catch (const rgn::query_detail::QueryFailure& f) {
        out.status = f.status;
    } catch (const std::bad_alloc&) {
        out.allocationRefused = true;
        out.status = rgn::PathStatus::budgetExceeded;
    }
    if (memory.liveBytes())
        throw std::runtime_error("matching retained scratch after return or refusal");
    out.nodeCost = node.cost;
    out.work = context.work;
    out.bytes = memory.peak;
    out.calls = calls;
    out.trace = std::move(context.trace);
    return out;
}
// Independent exhaustive maximum disjoint matching is an upper envelope for
// any admissible disjoint aggregation, not a physical feasibility certificate.
inline double maximumMatching(std::size_t count, std::size_t seed, std::uint64_t available) {
    if (!available)
        return 0;
    const auto first = static_cast<std::size_t>(std::countr_zero(available));
    const auto rest = available & ~(std::uint64_t{1} << first);
    double best = maximumMatching(count, seed, rest);
    for (std::size_t second = first + 1; second < count; ++second)
        if (rest & (std::uint64_t{1} << second)) {
            const auto r1 = (seed + first) % 4, r2 = (seed + second) % 4;
            if ((r1 + r2 + first + second) % 3 == 0)
                continue;
            const double weight = double((seed + 3 * first + second) % 7);
            best = std::max(
                best, weight + maximumMatching(count, seed, rest & ~(std::uint64_t{1} << second)));
        }
    return best;
}
template <class Policy>
void verify(const Policy& policy) {
    std::size_t finite{}, prefixes{};
    for (std::size_t count : {0U, 1U, 2U, 3U, 8U, 24U})
        for (std::size_t seed : {0U, 3U, 7U, 17U})
            for (std::size_t mode : {0U, 1U, 2U, 3U, 4U, 5U}) {
                const auto complete =
                    run(policy, count, seed, mode, 10000, rgn::PathStatus::budgetExceeded);
                if (complete.bytes != std::vector<bool>(count).capacity() / CHAR_BIT)
                    throw std::runtime_error(
                        "matching scratch allocation changed its platform bit extent");
                if (mode == 0 && count <= 8) {
                    if (!complete.bound || *complete.bound < complete.nodeCost
                        || *complete.bound > complete.nodeCost
                                                 + maximumMatching(
                                                     count, seed, (std::uint64_t{1} << count) - 1))
                        throw std::runtime_error(
                            "matching bound exceeds independent disjoint envelope");
                }
                if ((mode == 1 || mode == 3) && complete.bound != complete.nodeCost)
                    throw std::runtime_error(
                        "nonpositive or absent conflicts strengthened a bound");
                if (complete.normalized && complete.calls != 1)
                    throw std::runtime_error(
                        "normalization failed to restart before another certificate");
                for (std::size_t limit : {0U, 1U, 3U, 7U, 128U})
                    for (auto status :
                         {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
                        const auto prefix = run(policy, count, seed, mode, limit, status);
                        if (prefix.work > limit + 1
                            || (prefix.work > limit && prefix.status != status))
                            throw std::runtime_error("matching violated paid refusal prefix");
                        ++prefixes;
                    }
                ++finite;
            }
    if (finite != 144 || prefixes != 1440)
        throw std::runtime_error("matching contract matrix incomplete");
    std::cout << "matching_finite_cases=" << finite << " paid_prefixes=" << prefixes << '\n';
}
template <class First, class Second>
void equivalence(const First& first, const Second& second) {
    std::size_t cases{};
    for (std::size_t count : {0U, 1U, 2U, 3U, 8U, 24U})
        for (std::size_t seed : {0U, 3U, 7U, 17U})
            for (std::size_t mode : {0U, 1U, 2U, 3U, 4U, 5U})
                for (std::size_t limit : {0U, 1U, 3U, 7U, 128U, 10000U})
                    for (auto status :
                         {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
                        if (run(first, count, seed, mode, limit, status)
                            != run(second, count, seed, mode, limit, status))
                            throw std::runtime_error(
                                "matching extraction changed trace, refusal, PMR or normalization");
                        ++cases;
                    }
    if (cases != 1728)
        throw std::runtime_error("matching equivalence matrix incomplete");
    std::cout << "matching_legacy_trace_cases=" << cases << '\n';
}
struct ForwardedMatching {
    template <class ContextValue, class NodeValue, class Oracle>
    Result operator()(ContextValue& context, NodeValue& node, const Oracle& oracle) const {
        return rgn::coordination_detail::CbsFirstPositiveDisjointPairMatching{}(
            context, node, oracle);
    }
};
inline void substitutions() {
    const rgn::coordination_detail::CbsFirstPositiveDisjointPairMatching first;
    const ForwardedMatching second;
    verify(first);
    verify(second);
    equivalence(first, second);
    const auto exact = rgn::framework_detail::ExactDyadicSumCertificate::admit(24, 0, 1, 1024, 0);
    if (!exact)
        throw std::runtime_error("integer matching fixture proof refused");
    const rgn::coordination_detail::CbsExactDyadicDisjointPairMatching certified(*exact);
    verify(certified);
    equivalence(rgn::coordination_detail::CbsLegacyPairMatchingReference{}, certified);
    std::size_t cases{};
    for (std::size_t count : {0U, 1U, 2U, 3U, 8U, 24U}) {
        const auto expected = std::vector<bool>(count).capacity() / CHAR_BIT;
        for (std::size_t bytes :
             std::array<std::size_t, 4>{0, expected ? expected - 1 : 0, expected, expected + 1}) {
            const auto a = run(first, count, 7, 0, 10000, rgn::PathStatus::budgetExceeded, bytes);
            const auto b = run(second, count, 7, 0, 10000, rgn::PathStatus::budgetExceeded, bytes);
            if (a != b || a.allocationRefused != (bytes < expected)
                || (a.allocationRefused && (a.work || a.bytes)))
                throw std::runtime_error("matching PMR admission differs from actual bit storage");
            ++cases;
        }
    }
    std::cout << "matching_pmr_cases=" << cases << '\n';
}
} // namespace cbs_test::pair_matching
