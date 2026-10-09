#pragma once
#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/motion/control/cbs/conflict_selection/largest_arrival.h>
#include <rgn/motion/control/cbs/conflict_selection/ranked.h>
#include <rgn/motion/control/cbs/first_conflict.h>
#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>

#include <array>
#include <cstddef>
#include <utility>
namespace rgn::coordination_detail {
// Central composition of the existing public search families. Exact/factor one
// retain the original selector; bounded arrival prefers the largest arrival pair.
// Own the selection by value, dispatch built-ins through an immutable keyed table.
// No new public mode/configuration or borrowed settings lifetime is introduced.
// Unsupported public settings still belong to common search admission.
class CbsConfiguredConflictSelector {
public:
    explicit CbsConfiguredConflictSelector(const NavigationReservationCbsSettings& settings)
        : selection_(rankPolicy(settings)) {}

    template <class Context>
    CbsConflictAssessment
    assess(Context& context,
           std::span<const motion_detail::ReservationDepartureOption> options) const {
        using Action = CbsConflictAssessment (*)(
            Context&, std::span<const motion_detail::ReservationDepartureOption>);
        static constexpr std::array<Action, 2> implementations{
            [](Context& query, std::span<const motion_detail::ReservationDepartureOption> values) {
                return FirstReservationConflict{}.assess(query, values);
            },
            [](Context& query, std::span<const motion_detail::ReservationDepartureOption> values) {
                return CbsRankedConflictSelector<CbsLargestArrivalPairRank>{}.assess(query, values);
            }};
        return implementations[selection_](context, options);
    }
    template <class Context>
    std::optional<CbsConflict>
    select(Context& context,
           std::span<const motion_detail::ReservationDepartureOption> options) const {
        using Action = std::optional<CbsConflict> (*)(
            Context&, std::span<const motion_detail::ReservationDepartureOption>);
        static constexpr std::array<Action, 2> implementations{
            [](Context& query, std::span<const motion_detail::ReservationDepartureOption> values) {
                return FirstReservationConflict{}.select(query, values);
            },
            [](Context& query, std::span<const motion_detail::ReservationDepartureOption> values) {
                return CbsRankedConflictSelector<CbsLargestArrivalPairRank>{}.select(query, values);
            }};
        return implementations[selection_](context, options);
    }

private:
    static std::size_t rankPolicy(const NavigationReservationCbsSettings& settings) noexcept {
        static constexpr foundation_detail::
            StaticAlgorithmTable<NavigationReservationCbsSearchAlgorithm, std::size_t, 3>
                policies(std::array{
                    std::pair{NavigationReservationCbsSearchAlgorithm::exact, std::size_t{0}},
                    std::pair{NavigationReservationCbsSearchAlgorithm::boundedArrival,
                              std::size_t{1}},
                    std::pair{NavigationReservationCbsSearchAlgorithm::estimatedArrival,
                              std::size_t{1}}});
        const auto* policy = policies.find(settings.searchAlgorithm);
        return policy && settings.maximumObjectiveFactor > 1. ? *policy : 0;
    }
    const std::size_t selection_;
};
} // namespace rgn::coordination_detail
