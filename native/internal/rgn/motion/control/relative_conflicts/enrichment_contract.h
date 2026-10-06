#pragma once
#include <rgn/motion/control/reservation_departure_options.h>

#include <concepts>
#include <cstdint>
namespace rgn::coordination_detail {
template <class Enrich, class Witness>
concept ReservationContactEnrichment = requires(const Enrich& enrich,
                                                std::size_t agent,
                                                motion_detail::ReservationDepartureOption option,
                                                const Witness& witness,
                                                std::uint64_t mask) {
    { enrich(agent, option, agent, option, witness, mask, mask) } -> std::same_as<std::uint64_t>;
};
} // namespace rgn::coordination_detail
