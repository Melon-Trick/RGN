#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/pair_matching/first_positive_disjoint.h>
#include <rgn/motion/control/reservation/departure/options.h>
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <cfenv>
#include <climits>
#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>
#include <memory_resource>
#include <new>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_pair_matching_fixture.h"
#include "cbs_pair_matching_reference.h"
#if defined(__SSE2__)
    #include <xmmintrin.h>
#endif
namespace cbs_test::canonical_objective {
using namespace rgn::coordination_detail;
using CbsCouplingBoundResult = CbsPairMatchingResult;
using Option = rgn::motion_detail::ReservationDepartureOption;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Event {
    std::size_t kind, a, b;
    bool operator==(const Event&) const = default;
};
struct Model {
    std::size_t count, seed;
    std::array<std::size_t, 3> positions;
    std::vector<double> unary;
    std::array<double, 3> lower;
    std::optional<std::size_t> rank(std::size_t a) const {
        for (std::size_t i = 0; i < 3; ++i)
            if (positions[i] == a)
                return i;
        return std::nullopt;
    }
    std::optional<std::size_t> edge(std::size_t a, std::size_t b) const {
        auto x = rank(a), y = rank(b);
        if (!x || !y)
            return std::nullopt;
        if (*x > *y)
            std::swap(x, y);
        return *x == 0 && *y == 1 ? 0 : *x == 1 && *y == 2 ? 1 : 2;
    }
    bool conflicting(std::size_t a, std::size_t b) const {
        const auto x = rank(a), y = rank(b);
        if (!x || !y)
            return false;
        const auto lo = std::min(*x, *y), hi = std::max(*x, *y);
        if (seed == 0)
            return true;
        if (seed == 1)
            return lo != 0 || hi != 2;
        if (seed == 2)
            return false;
        if (seed == 3)
            return (lo + hi) % 3 == 0;
        return true;
    }
};
struct Context {
    const Model& model;
    std::size_t count;
    std::pmr::memory_resource* memory;
    std::size_t limit, work{};
    rgn::PathStatus refusal;
    std::vector<Event> trace;
    void expand() {
        if (++work > limit)
            throw rgn::query_detail::QueryFailure(refusal);
        trace.push_back({0, work, 0});
    }
    double cost(std::size_t a, Option) {
        trace.push_back({1, a, 0});
        return model.unary[a];
    }
    bool conflict(std::size_t a, Option, std::size_t b, Option) {
        trace.push_back({2, a, b});
        return model.conflicting(a, b);
    }
};
struct Outcome {
    CbsCouplingBoundResult result{};
    rgn::PathStatus status{rgn::PathStatus::success};
    std::size_t work{}, calls{}, bytes{};
    bool hostFailure{}, allocationRefused{};
    std::vector<Event> trace;
    bool operator==(const Outcome& other) const {
        return result.lowerBound == other.result.lowerBound
               && result.normalized == other.result.normalized && status == other.status
               && work == other.work && calls == other.calls && bytes == other.bytes
               && hostFailure == other.hostFailure && allocationRefused == other.allocationRefused
               && trace == other.trace;
    }
};
struct DirectBound {
    template <class C, class N, class O>
    CbsCouplingBoundResult operator()(C& c, N& n, const O& o) const {
        return CbsFirstPositiveDisjointPairMatching{}(c, n, o);
    }
};
struct ForwardBound {
    template <class C, class N, class O>
    CbsCouplingBoundResult operator()(C& c, N& n, const O& o) const {
        return DirectBound{}(c, n, o);
    }
};
template <class Policy>
Outcome run(const Policy& policy,
            const Model& model,
            std::size_t limit,
            rgn::PathStatus refusal,
            std::size_t memoryBytes = 4096,
            std::size_t mode = 0,
            std::size_t failCall = 1) {
    cbs_test::difference_bounds::BoundedMemory memory(memoryBytes);
    Context context{model, model.count, &memory, limit, 0, refusal, {}};
    cbs_test::pair_matching::Node node;
    node.options.resize(model.count);
    for (double unary : model.unary)
        node.cost += unary;
    Outcome out;
    const auto oracle = [&](std::size_t a, std::size_t b, double) {
        ++out.calls;
        context.trace.push_back({3, a, b});
        context.expand();
        if (mode && out.calls == failCall) {
            if (mode == 1) {
                node.cost += 1;
                return CbsMatchingPairCertificate{node.cost, true};
            }
            if (mode == 2 || mode == 3)
                return CbsMatchingPairCertificate{std::nullopt, mode == 3};
            if (mode == 4)
                throw std::runtime_error("pair objective host failure");
        }
        const auto edge = model.edge(a, b);
        require(edge.has_value(), "clear pair reached physical oracle");
        return CbsMatchingPairCertificate{model.lower[*edge], false};
    };
    static_assert(CbsPairMatchingPolicy<Policy, Context, decltype(node), decltype(oracle)>);
    try {
        out.result = policy(context, node, oracle);
    } catch (const rgn::query_detail::QueryFailure& f) {
        out.status = f.status;
    } catch (const std::bad_alloc&) {
        out.status = rgn::PathStatus::budgetExceeded;
        out.allocationRefused = true;
    } catch (const std::runtime_error& error) {
        require(std::string_view(error.what()) == "pair objective host failure",
                "unexpected host failure");
        out.hostFailure = true;
    }
    require(memory.liveBytes() == 0, "pair objective retained PMR on return/refusal");
    out.work = context.work;
    out.bytes = memory.peak;
    out.trace = std::move(context.trace);
    return out;
}
inline Model sample(std::size_t count, std::size_t order) {
    Model m{count, 0, {0, 1, 2}, std::vector<double>(count, 1), {3, 3, 3}};
    if (order == 1)
        m.positions = {count - 1, count - 2, count - 3};
    if (order == 2)
        m.positions = {count / 2, count - 1, 0};
    return m;
}
inline std::size_t prefixCount{}, transitionCount{}, memoryCount{}, capabilityCount{};
inline void prefixes(const Model& model) {
    const auto complete = run(DirectBound{}, model, 100000, rgn::PathStatus::budgetExceeded);
    require(complete.result.lowerBound.has_value(), "sample failed");
    for (std::size_t limit = 0; limit <= complete.work; ++limit)
        for (auto status : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
            const auto a = run(DirectBound{}, model, limit, status),
                       b = run(ForwardBound{}, model, limit, status);
            require(a == b, "pair objective substitution changed paid prefix");
            if (limit < complete.work) {
                require(a.status == status && a.work == limit + 1,
                        "pair objective lost budget/cancel status");
                require(a.trace.size() <= complete.trace.size()
                            && std::equal(a.trace.begin(), a.trace.end(), complete.trace.begin()),
                        "pair objective queried beyond refused prefix");
            }
            ++prefixCount;
        }
}
inline void oracleStates(const Model& model) {
    for (std::size_t mode : {1U, 2U, 3U, 4U})
        for (std::size_t call : {1U}) {
            const auto a = run(DirectBound{},
                               model,
                               100000,
                               rgn::PathStatus::budgetExceeded,
                               4096,
                               mode,
                               call),
                       b = run(ForwardBound{},
                               model,
                               100000,
                               rgn::PathStatus::budgetExceeded,
                               4096,
                               mode,
                               call);
            require(a == b && a.calls == call,
                    "pair objective failed to stop on oracle transition");
            require(a.status == rgn::PathStatus::success, "oracle transition changed query status");
            if (mode == 1)
                require(a.result.lowerBound && a.result.normalized, "normalization not restarted");
            if (mode == 2 || mode == 3)
                require(!a.result.lowerBound && a.result.normalized == (mode == 3),
                        "infeasible normalization lost");
            if (mode == 4)
                require(a.hostFailure, "host exception not propagated");
            ++transitionCount;
        }
}
inline void pmr(const Model& model) {
    const auto expected = std::vector<bool>(model.count).capacity() / CHAR_BIT;
    for (std::size_t bytes : std::array<std::size_t, 4>{0, expected - 1, expected, expected + 1}) {
        const auto a = run(DirectBound{}, model, 100000, rgn::PathStatus::budgetExceeded, bytes),
                   b = run(ForwardBound{}, model, 100000, rgn::PathStatus::budgetExceeded, bytes);
        require(a == b && a.allocationRefused == (bytes < expected),
                "pair objective PMR admission changed");
        if (a.allocationRefused)
            require(a.work == 0 && a.calls == 0 && a.bytes == 0,
                    "pair objective queried before scratch admission");
        ++memoryCount;
    }
}
inline void unsupported() {
    for (std::size_t count : {2U, 3U, 8U, 24U})
        for (std::size_t seed : {0U, 3U, 7U, 17U})
            for (std::size_t mode : {0U, 1U, 2U, 3U, 4U, 5U}) {
                const auto
                    a = cbs_test::pair_matching::run(
                        DirectBound{}, count, seed, mode, 10000, rgn::PathStatus::budgetExceeded),
                    b = cbs_test::pair_matching::run(
                        ForwardBound{}, count, seed, mode, 10000, rgn::PathStatus::budgetExceeded);
                require(a == b && a.status == rgn::PathStatus::invalidRequest && a.work == 0
                            && a.calls == 0 && a.bytes == 0,
                        "unsupported numeric capability reached queries/allocation");
                ++capabilityCount;
            }
}
inline void fallbacks() {
    std::size_t cases{};
    for (std::size_t count : {0U, 1U})
        for (std::size_t seed : {0U, 3U, 7U, 17U})
            for (std::size_t mode : {0U, 1U, 2U, 3U, 4U, 5U})
                for (std::size_t limit : {0U, 1U, 3U, 7U, 128U, 10000U})
                    for (auto status :
                         {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
                        require(
                            cbs_test::pair_matching::run(
                                DirectBound{}, count, seed, mode, limit, status)
                                == cbs_test::pair_matching::run(CbsLegacyPairMatchingReference{},
                                                                count,
                                                                seed,
                                                                mode,
                                                                limit,
                                                                status),
                            "zero/single extent fallback changed legacy");
                        ++cases;
                    }
    const auto initial = std::fegetround();
    for (auto mode : {FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO}) {
        require(std::fesetround(mode) == 0, "rounding fixture refused");
        unsupported();
    }
    require(std::fesetround(initial) == 0, "rounding restore failed");
#if defined(__SSE2__)
    const auto csr = _mm_getcsr();
    for (auto flags : {0x8000U, 0x40U, 0x8040U}) {
        _mm_setcsr(csr | flags);
        unsupported();
    }
    _mm_setcsr(csr);
#endif
    std::cerr << "small_legacy_fallback_cases=" << cases
              << " unsupported_numeric_refusals_each=" << capabilityCount << '\n';
}
inline void matrices() {
    for (std::size_t count : {3U, 4U, 8U, 24U})
        for (std::size_t order : {0U, 1U, 2U}) {
            const auto model = sample(count, order);
            prefixes(model);
            oracleStates(model);
            pmr(model);
        }
    std::cerr << "paid_prefixes_each=" << prefixCount
              << " oracle_transitions_each=" << transitionCount
              << " pmr_floors_each=" << memoryCount << '\n';
}
inline void values() {
    std::cout << std::setprecision(17);
    Model model;
    std::size_t cases{};
    while (std::cin >> model.count >> model.seed >> model.positions[0] >> model.positions[1]
           >> model.positions[2] >> model.lower[0] >> model.lower[1] >> model.lower[2]) {
        model.unary.resize(model.count);
        for (auto& value : model.unary)
            require(bool(std::cin >> value), "invalid input extent");
        const auto a = run(DirectBound{}, model, 100000, rgn::PathStatus::budgetExceeded),
                   b = run(ForwardBound{}, model, 100000, rgn::PathStatus::budgetExceeded);
        require(a == b && a.status == rgn::PathStatus::success && a.result.lowerBound
                    && !a.result.normalized,
                "pair objective bound substitution/refusal");
        std::cout << *a.result.lowerBound << ' ' << a.work << ' ' << a.calls << ' ' << a.bytes
                  << '\n';
        ++cases;
    }
    std::cerr << "composed_numeric_values_each=" << cases << '\n';
}

inline void counterexamples() {
    const std::array<std::pair<const char*, double>, 6> cases{{
        {"24 1 0 1 2 2.1430172143725356e+301 3.214525821558802e+301 1.0715086071862683e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 1.0715086071862673e+301 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301",
         1.5001120500607746e+302},
        {"24 3 0 1 2 1.0715086071862683e+301 3.214525821558802e+301 1.0715086071862683e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 1.0715086071862673e+301 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301",
         1.5001120500607746e+302},
        {"24 3 12 23 0 1.0715086071862683e+301 3.214525821558802e+301 1.0715086071862683e+301 "
         "1.0715086071862673e+301 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301",
         1.5001120500607746e+302},
        {"64 1 0 1 2 2.1430172143725356e+301 3.214525821558802e+301 1.0715086071862683e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 1.0715086071862673e+301 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301",
         3.643129264433309e+302},
        {"64 3 0 1 2 1.0715086071862683e+301 3.214525821558802e+301 1.0715086071862683e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 1.0715086071862673e+301 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301",
         3.643129264433309e+302},
        {"64 3 32 63 0 1.0715086071862683e+301 3.214525821558802e+301 1.0715086071862683e+301 "
         "1.0715086071862673e+301 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301 9.516908214257812e+285 1.0715086071862673e+301 "
         "9.516908214257812e+285 1.0715086071862673e+301 9.516908214257812e+285 "
         "1.0715086071862673e+301",
         3.643129264433309e+302},
    }};
    for (const auto& [input, optimum] : cases) {
        std::istringstream stream(input);
        Model model;
        stream >> model.count >> model.seed >> model.positions[0] >> model.positions[1]
            >> model.positions[2] >> model.lower[0] >> model.lower[1] >> model.lower[2];
        model.unary.resize(model.count);
        for (auto& unary : model.unary)
            require(bool(stream >> unary), "retained numeric fixture truncated");
        const auto raw =
            run(CbsLegacyPairMatchingReference{}, model, 100000, rgn::PathStatus::budgetExceeded);
        const auto repaired = run(DirectBound{}, model, 100000, rgn::PathStatus::budgetExceeded);
        require(raw.result.lowerBound && *raw.result.lowerBound > optimum,
                "retained counterexample no longer reproduces legacy failure");
        require(repaired.result.lowerBound && *repaired.result.lowerBound <= optimum,
                "canonical objective exceeded retained feasible schedule");
    }
    std::cout << "canonical_objective_red_green=6\n";
}
inline void exactAdmission() {
    using Proof = rgn::framework_detail::ExactDyadicSumCertificate;
    require(Proof::admit(24, 16, 0.25, 1024, -2).has_value(), "exact objective proof refused");
    require(!Proof::admit(24, 16, 0.25, 1024, -1074), "heterogeneous precision wrongly certified");
    require(!Proof::admit(64, 16, 1, 0x1p52, 0), "aggregate overflow wrongly certified");
    require(!Proof::admit(1, static_cast<std::size_t>(-1), 1, 1, 0),
            "tick overflow wrongly certified");
    require(!Proof::admit(1, 0, 0.25, 1, 0), "off-grid quantum wrongly certified");
    require(!Proof::admit(0, 0, 1, 1, 0), "empty objective wrongly certified");
    require(!Proof::admit(std::size_t{1} << 40U, 0, 0x1p1000, 0x1p1000, 1000),
            "exact mantissa with overflowing exponent wrongly certified");
    const auto initial = std::fegetround();
    for (auto mode : {FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO}) {
        require(std::fesetround(mode) == 0, "proof rounding fixture refused");
        require(!Proof::admit(24, 16, 0.25, 1024, -2), "unsupported numeric mode certified");
    }
    require(std::fesetround(initial) == 0, "proof rounding restore failed");
    std::cout << "exact_objective_admission_cases=10\n";
}
inline void verify() {
    fallbacks();
    matrices();
    counterexamples();
    exactAdmission();
}

} // namespace cbs_test::canonical_objective
