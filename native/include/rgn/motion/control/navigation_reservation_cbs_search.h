#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace rgn {
/** Physical CBS search families over a prepared finite departure catalogue.
 * @par Strategy
 * Exact minimizes its prepared objective; boundedArrival and estimatedArrival permit a
 * finite factor >= 1 relative to that catalogue's optimum, with admissible floors and exact
 * terminal costs. This does not bound observed movement latency or all world paths.
 * Bounded families require IEEE binary64, nearest rounding and gradual
 * subnormals throughout the query; incompatible admission returns invalidRequest.
 * Common preparation, safety, ownership and resource limits remain shared.
 * estimatedArrival uses learned EES guidance; its estimate never certifies the
 * objective. Exhaustion may refuse any family. Selection belongs to native composition;
 * consumers use the immutable capability catalogue below.
 */
enum class NavigationReservationCbsSearchAlgorithm : std::uint32_t {
    exact = 0,
    boundedArrival = 1,
    estimatedArrival = 2
};
/// Public configuration identities and objective guarantees consumed by Studio.
/// Factor acceptance validates configuration; it does not probe the query thread.
struct NavigationReservationCbsSearchCapabilities {
    NavigationReservationCbsSearchAlgorithm algorithm;
    const char* key;
    const char* label;
    bool exact;
    [[nodiscard]] bool acceptsFactor(double factor) const noexcept {
        return std::isfinite(factor) && factor >= 1. && (!exact || factor == 1.);
    }
};
inline constexpr std::array reservationCbsSearchAlgorithms{
    NavigationReservationCbsSearchCapabilities{
        NavigationReservationCbsSearchAlgorithm::exact, "exact", "CBS exact", true},
    NavigationReservationCbsSearchCapabilities{
        NavigationReservationCbsSearchAlgorithm::boundedArrival,
        "bounded_arrival",
        "CBS borne - objectif d'arrivee",
        false},
    NavigationReservationCbsSearchCapabilities{
        NavigationReservationCbsSearchAlgorithm::estimatedArrival,
        "estimated_arrival",
        "CBS EES - objectif d'arrivee borne",
        false}};
[[nodiscard]] inline const NavigationReservationCbsSearchCapabilities*
reservationCbsSearchCapabilities(NavigationReservationCbsSearchAlgorithm algorithm) noexcept {
    const auto index = static_cast<std::size_t>(algorithm);
    return index < reservationCbsSearchAlgorithms.size() ? &reservationCbsSearchAlgorithms[index]
                                                         : nullptr;
}
} // namespace rgn
