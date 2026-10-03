#pragma once

#include <rgn/motion/control/reservation_cbs_occupancy.h>

#include <concepts>
#include <optional>
#include <span>

namespace rgn::coordination_detail {
// Synchronous acceptance over admitted catalogs and borrowed fixed occupancy.
// False certifies rejection; exceptions propagate without acceptance. The
// consumer owns diagnostics, work charges and the lifetime of these services.
template <class Accept>
concept CbsDepartureAcceptance = requires(const Accept& accept,
                                          std::size_t agent,
                                          motion_detail::ReservationDepartureOption option,
                                          std::span<const CbsFixedOccupancy> fixed) {
    { accept(agent, option, fixed) } -> std::same_as<bool>;
};

// Return the first accepted option in canonical arrival/route/tick order, after
// the strict exclusion and at/after the inclusive minimum. Inputs are validated
// catalog indices and a positive finite quantum; work/control exceptions escape.
// No option means the admitted finite domain is exhausted. Borrow synchronously;
// neither search nodes nor publication belong to this low-level service.
template <class Oracle>
concept CbsDepartureOracle =
    requires(const Oracle& oracle,
             std::size_t agent,
             std::optional<motion_detail::ReservationDepartureOption> option,
             std::span<const CbsFixedOccupancy> fixed) {
        {
            oracle(agent, option, fixed, option)
        } -> std::same_as<std::optional<motion_detail::ReservationDepartureOption>>;
    };

// The relative domain also requires restricting enumeration to one route.
// Keep this stronger capability separate from ordinary-domain substitution.
template <class Oracle>
concept CbsRoutedDepartureOracle =
    CbsDepartureOracle<Oracle>
    && requires(const Oracle& oracle,
                std::size_t agent,
                std::optional<motion_detail::ReservationDepartureOption> option,
                std::span<const CbsFixedOccupancy> fixed,
                std::optional<std::size_t> route) {
           {
               oracle(agent, option, fixed, option, route)
           } -> std::same_as<std::optional<motion_detail::ReservationDepartureOption>>;
       };
} // namespace rgn::coordination_detail
