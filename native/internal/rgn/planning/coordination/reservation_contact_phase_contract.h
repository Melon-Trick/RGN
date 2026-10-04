#pragma once
#include <concepts>
#include <optional>
namespace rgn::coordination_detail {
struct ReservationContactPhase {
    bool firstWaiting, secondWaiting;
    bool operator==(const ReservationContactPhase&) const = default;
};
// Each waiting interval ends at that trajectory's first moving timestamp. An oracle
// returns the exact first contact of the two selected ranges, or no contact for empty
// intersections. The two mixed waiting/moving intersections cannot both have duration.
// Time is in seconds on the same monotone clock; delays are nonnegative and
// held horizons do not precede moving starts. Empty temporal intersections are
// excluded by the indexed oracle. Exact continuous roots are never translated.
// No callback/storage escapes; each oracle owns its existing work/cancellation charges.
template <class Oracle>
concept ReservationContactPhaseOracle =
    requires(const Oracle& oracle, ReservationContactPhase phase) {
        { oracle(phase) } -> std::same_as<std::optional<double>>;
    };
template <class Strategy, class Oracle>
concept ReservationFirstContactPhaseStrategy =
    ReservationContactPhaseOracle<Oracle>
    && requires(const Strategy& strategy, bool firstWait, bool secondWait, const Oracle& oracle) {
           { strategy(firstWait, secondWait, oracle) } -> std::same_as<std::optional<double>>;
       };
} // namespace rgn::coordination_detail
