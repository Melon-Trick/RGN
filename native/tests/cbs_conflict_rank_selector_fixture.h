#pragma once
#include <rgn/motion/control/cbs/conflict_selection/configured.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string_view>
namespace cbs_test::conflict_rank {
using namespace rgn;
using namespace rgn::coordination_detail;
using Option = motion_detail::ReservationDepartureOption;
inline void require(bool value) {
    if (!value)
        throw std::runtime_error("CBS conflict rank contract");
}
struct SelectionContext {
    std::size_t count{4}, work{}, limit{6};
    unsigned bits{};
    std::array<double, 4> costs{10, 20, 30, 40};
    bool conflict(std::size_t first, Option, std::size_t second, Option) {
        if (work == limit)
            throw std::runtime_error("admission");
        ++work;
        const auto bit = first * (7 - first) / 2 + second - first - 1;
        return ((bits >> bit) & 1U) != 0;
    }
    double cost(std::size_t actor, Option) const {
        return costs[actor];
    }
};
inline std::optional<CbsConflict> expected(unsigned bits) {
    std::optional<CbsConflict> best;
    std::size_t score{};
    for (std::size_t first = 0; first < 4; ++first)
        for (std::size_t second = first + 1; second < 4; ++second) {
            const auto bit = first * (7 - first) / 2 + second - first - 1;
            if ((bits >> bit) & 1U && (!best || first + second > score)) {
                best = CbsConflict{first, second};
                score = first + second;
            }
        }
    return best;
}
inline void selectorMasks() {
    const std::array<Option, 4> options{};
    for (unsigned bits = 0; bits < 64; ++bits) {
        SelectionContext context{4, 0, 6, bits};
        const auto selected =
            CbsRankedConflictSelector<CbsLargestArrivalPairRank>{}.select(context, options);
        require(selected == expected(bits) && context.work == 6);
    }
}
inline void cancellation() {
    const std::array<Option, 4> options{};
    SelectionContext context{4, 0, 3, 63};
    bool interrupted = false;
    try {
        static_cast<void>(
            CbsRankedConflictSelector<CbsLargestArrivalPairRank>{}.select(context, options));
    } catch (const std::runtime_error& error) {
        interrupted = std::string_view(error.what()) == "admission";
    }
    require(interrupted && context.work == 3);
}
inline void composition() {
    const std::array<Option, 4> options{};
    for (auto algorithm : {NavigationReservationCbsSearchAlgorithm::exact,
                           NavigationReservationCbsSearchAlgorithm::boundedArrival,
                           NavigationReservationCbsSearchAlgorithm::estimatedArrival})
        for (double factor : {1., 1.25, 2.}) {
            auto settings = NavigationReservationCbsSettings{}.search(algorithm).factor(factor);
            const CbsConfiguredConflictSelector owned(settings);
            settings.search(NavigationReservationCbsSearchAlgorithm::exact).factor(1.);
            SelectionContext context{4, 0, 6, 63};
            const auto selected = owned.select(context, options);
            const bool ranked =
                algorithm != NavigationReservationCbsSearchAlgorithm::exact && factor > 1.;
            require(selected == (ranked ? CbsConflict{2, 3} : CbsConflict{0, 1}));
            require(context.work == (ranked ? 6U : 1U));
        }
}
inline std::optional<CbsConflict> rankedOracle(unsigned bits, const std::array<double, 4>& costs) {
    struct Candidate {
        CbsConflict pair;
        double score;
    };
    std::array<Candidate, 6> candidates{};
    std::size_t count{}, bit{};
    for (std::size_t a = 0; a < 4; ++a)
        for (std::size_t b = a + 1; b < 4; ++b, ++bit)
            if ((bits >> bit) & 1U)
                candidates[count++] = {{a, b}, costs[a] + costs[b]};
    if (!count)
        return std::nullopt;
    const auto best =
        std::max_element(candidates.begin(),
                         candidates.begin() + count,
                         [](const auto& a, const auto& b) { return a.score < b.score; });
    return best->pair;
}
inline void rankVariations() {
    const std::array<Option, 4> options{};
    for (double scale : {.125, 1., 8.}) {
        std::array<double, 4> costs{scale, 2 * scale, 3 * scale, 4 * scale};
        do {
            for (unsigned bits = 0; bits < 64; ++bits) {
                SelectionContext context{4, 0, 6, bits, costs};
                const CbsRankedConflictSelector<CbsLargestArrivalPairRank> selector;
                const auto selected = selector.select(context, options);
                require(selected == rankedOracle(bits, costs) && context.work == 6);
                context.work = 0;
                const auto complete = selector.assess(context, options);
                require(complete.conflict == selected && context.work == 6);
            }
        } while (std::next_permutation(costs.begin(), costs.end()));
    }
    for (const auto costs :
         {std::array<double, 4>{40, 30, 20, 10}, std::array<double, 4>{10, 10, 10, 10}}) {
        SelectionContext context{4, 0, 6, 63, costs};
        require(CbsRankedConflictSelector<CbsLargestArrivalPairRank>{}.select(context, options)
                    == std::optional<CbsConflict>{{0, 1}}
                && context.work == 6);
    }
}
} // namespace cbs_test::conflict_rank
