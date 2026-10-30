#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/pair_matching/exact_dyadic_disjoint.h>
#include <rgn/motion/control/cbs/pair_matching/first_positive_disjoint.h>
#include <rgn/motion/control/cbs/relative_bands/delay_bands.h>
#include <rgn/motion/control/reservation/departure/options.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <stdexcept>
#include <vector>
namespace cbs_test::closed_influence {
using Bound = rgn::coordination_detail::ReservationDifferenceBound;
using Bands = rgn::coordination_detail::ReservationDelayBands;
using Option = rgn::motion_detail::ReservationDepartureOption;
inline void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
struct Matrix {
    std::size_t count;
    std::vector<Bound> values;
    Bound get(std::size_t a, std::size_t b) const {
        return values[a * count + b];
    }
};
// Independent full schedules, not the pair-seeded closure recurrence.
inline std::vector<std::vector<std::size_t>>
leaves(const Matrix& matrix, std::size_t cap, const std::vector<std::size_t>& unary) {
    std::vector<std::vector<std::size_t>> result;
    std::vector<std::size_t> ticks(matrix.count);
    for (;;) {
        bool valid = true;
        for (std::size_t a = 0; a < matrix.count; ++a) {
            valid = valid && ticks[a] >= unary[a];
            for (std::size_t b = 0; b < matrix.count; ++b)
                valid = valid
                        && static_cast<Bound>(ticks[b]) - static_cast<Bound>(ticks[a])
                               >= matrix.get(a, b);
        }
        if (valid)
            result.push_back(ticks);
        std::size_t j = 0;
        while (j < matrix.count && ticks[j] == cap) {
            ticks[j] = 0;
            ++j;
        }
        if (j == matrix.count)
            break;
        ++ticks[j];
    }
    return result;
}
inline Matrix generatedMatrix(std::size_t count, std::size_t cap, std::size_t seed) {
    Matrix matrix{count, std::vector<Bound>(count * count, -static_cast<Bound>(cap))};
    std::vector<std::size_t> potential(count);
    for (std::size_t a = 0; a < count; ++a) {
        potential[a] = (seed * 7 + a * 3 + a * a) % (cap + 1);
        matrix.values[a * count + a] = 0;
    }
    for (std::size_t a = 0; a < count; ++a)
        for (std::size_t b = 0; b < count; ++b)
            if (a != b && ((a * 11 + b * 7 + seed) % 3 != 0))
                matrix.values[a * count + b] = static_cast<Bound>(potential[b])
                                               - static_cast<Bound>(potential[a])
                                               - static_cast<Bound>((a * 13 + b * 3 + seed) % 4);
    for (std::size_t k = 0; k < count; ++k)
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = 0; b < count; ++b)
                matrix.values[a * count + b] =
                    std::max(matrix.get(a, b), matrix.get(a, k) + matrix.get(k, b));
    return matrix;
}
inline std::size_t total(const std::vector<std::size_t>& ticks) {
    std::size_t sum = 0;
    for (auto tick : ticks)
        sum += tick;
    return sum;
}
inline std::vector<std::size_t> componentMinimum(
    const std::vector<std::vector<std::size_t>>& schedules, std::size_t count, std::size_t cap) {
    std::vector<std::size_t> least(count, cap);
    for (const auto& t : schedules)
        for (std::size_t a = 0; a < count; ++a)
            least[a] = std::min(least[a], t[a]);
    return least;
}
inline std::size_t exhaustivePairMinimum(const std::vector<std::vector<std::size_t>>& schedules,
                                         const std::vector<std::size_t>& least,
                                         std::size_t a,
                                         std::size_t b,
                                         std::size_t radius,
                                         std::size_t& checks) {
    std::size_t optimum = std::numeric_limits<std::size_t>::max();
    for (const auto& t : schedules) {
        ++checks;
        if (t[a] - least[a] + t[b] - least[b] >= radius)
            optimum = std::min(optimum, total(t));
    }
    return optimum;
}
template <class View>
void refusalPrefixes(const Bands& bands,
                     const View& view,
                     const std::vector<std::size_t>& initial,
                     std::size_t work,
                     std::size_t& prefixes) {
    // Only transient tick scratch may change on refusal; nothing is published.
    for (std::size_t quota : {0U, 1U, 3U, 9U})
        if (quota < work) {
            auto transient = initial;
            std::size_t admitted = 0;
            bool refused = false;
            try {
                static_cast<void>(bands.propagate(
                    view,
                    [&](std::size_t j) { return transient[j]; },
                    [&](std::size_t j, std::size_t minimum) {
                        transient[j] = minimum;
                        return true;
                    },
                    [&] {
                        if (admitted == quota)
                            throw rgn::query_detail::QueryFailure(rgn::PathStatus::budgetExceeded);
                        ++admitted;
                    }));
            } catch (const rgn::query_detail::QueryFailure& e) {
                refused = e.status == rgn::PathStatus::budgetExceeded;
            }
            require(refused && admitted == quota,
                    "closed propagation preserves exact refusal prefixes");
            ++prefixes;
        }
}
template <class View>
std::size_t seededPropagationMinimum(const Bands& bands,
                                     const View& view,
                                     const std::vector<std::size_t>& least,
                                     std::size_t a,
                                     std::size_t b,
                                     std::size_t radius,
                                     std::size_t cap,
                                     std::size_t& prefixes) {
    std::size_t best = std::numeric_limits<std::size_t>::max();
    for (std::size_t x = 0; x <= radius; ++x) {
        auto initial = least;
        initial[a] += x;
        initial[b] += radius - x;
        if (initial[a] > cap || initial[b] > cap)
            continue;
        auto ticks = initial;
        std::size_t work = 0;
        const bool admitted = bands.propagate(
            view,
            [&](std::size_t j) { return ticks[j]; },
            [&](std::size_t j, std::size_t minimum) {
                ticks[j] = minimum;
                return true;
            },
            [&] { ++work; });
        if (admitted)
            best = std::min(best, total(ticks));
        refusalPrefixes(bands, view, initial, work, prefixes);
    }
    return best;
}
struct Campaign {
    std::size_t cases{}, schedules{}, strict{}, prefixes{};
};
template <class Layout>
void sample(const Layout& layout,
            std::size_t count,
            std::size_t cap,
            std::size_t seed,
            Campaign& campaign) {
    const auto matrix = generatedMatrix(count, cap, seed);
    std::vector<std::size_t> unary(count);
    for (std::size_t a = 0; a < count; ++a)
        unary[a] = ((seed * 7 + a * 3 + a * a) % (cap + 1)) / 2;
    const auto valid = leaves(matrix, cap, unary);
    require(!valid.empty(), "generated potential witnesses feasibility");
    const auto least = componentMinimum(valid, count, cap);
    Bands bands(count, cap, std::pmr::get_default_resource());
    std::pmr::vector<typename Layout::Storage> stored;
    bands.initialize(stored, layout);
    const auto view = layout.view(stored, count);
    for (std::size_t a = 0; a < count; ++a)
        for (std::size_t b = 0; b < count; ++b)
            view.set(a, b, matrix.get(a, b));
    for (std::size_t a = 0; a < count; ++a)
        for (std::size_t b = a + 1; b < count; ++b)
            for (std::size_t radius = 0; radius <= std::max(cap - least[a], cap - least[b]);
                 ++radius) {
                const auto optimum =
                    exhaustivePairMinimum(valid, least, a, b, radius, campaign.schedules);
                const auto actual = seededPropagationMinimum(
                    bands, view, least, a, b, radius, cap, campaign.prefixes);
                require(actual == optimum,
                        "paid native closure equals independent pair-constrained optimum");
                if (optimum != std::numeric_limits<std::size_t>::max()
                    && optimum > total(least) + radius)
                    ++campaign.strict;
                ++campaign.cases;
            }
}
template <class Layout>
void finite(const Layout& layout) {
    Campaign campaign;
    for (std::size_t count : {2U, 3U, 4U})
        for (std::size_t cap : {4U, 6U})
            for (std::size_t seed = 0; seed < 32; ++seed)
                sample(layout, count, cap, seed, campaign);
    require(campaign.strict > 0, "downstream coupling has strict finite examples");
    std::cout << "closed_influence_cases=" << campaign.cases << " schedules=" << campaign.schedules
              << " strict=" << campaign.strict << " paid_prefixes=" << campaign.prefixes << '\n';
}
inline void overlappingGlobalBounds() {
    constexpr std::size_t count = 5, cap = 2;
    Matrix matrix{count, std::vector<Bound>(count * count, -static_cast<Bound>(cap))};
    for (std::size_t a = 0; a < count; ++a)
        matrix.values[a * count + a] = 0;
    for (std::size_t a = 0; a < 4; ++a)
        matrix.values[a * count + 4] = 0;
    const auto valid = leaves(matrix, cap, std::vector<std::size_t>(count));
    std::size_t joint = 100, first = 100, second = 100;
    for (const auto& t : valid) {
        std::size_t sum = 0;
        for (auto tick : t)
            sum += tick;
        const bool a = t[0] + t[1] >= 2, b = t[2] + t[3] >= 2;
        if (a)
            first = std::min(first, sum);
        if (b)
            second = std::min(second, sum);
        if (a && b)
            joint = std::min(joint, sum);
    }
    struct Node {
        std::vector<Option> options;
        double cost{};
    };
    struct Context {
        std::size_t count;
        std::pmr::memory_resource* memory;
        static void expand() {}
        static bool conflict(std::size_t a, Option, std::size_t b, Option) {
            return (a == 0 && b == 1) || (a == 2 && b == 3);
        }
        static double cost(std::size_t, Option) {
            return 0;
        }
    };
    Context context{count, std::pmr::get_default_resource()};
    Node node{std::vector<Option>(count)};
    const auto exact = rgn::framework_detail::ExactDyadicSumCertificate::admit(count, cap, 1, 2, 0);
    require(exact.has_value(), "integer overlap fixture must have exact objective arithmetic");
    const rgn::coordination_detail::CbsExactDyadicDisjointPairMatching matching(*exact);
    const auto result = matching(context, node, [](std::size_t, std::size_t, double) {
        return rgn::coordination_detail::CbsMatchingPairCertificate{2.0, false};
    });
    require(first == 3 && second == 3 && joint == 5 && first + second > joint,
            "two global bounds overlap on a shared downstream agent");
    require(result.lowerBound && *result.lowerBound == 4
                && *result.lowerBound <= static_cast<double>(joint)
                && std::max(first, second) <= joint,
            "current disjoint pair bound and maximum global refinement remain admissible");
    std::cout << "closed_global_overlap_regression=1 pair_matching=4 max_global=3 joint=5 "
                 "forbidden_sum=6\n";
}
} // namespace cbs_test::closed_influence
