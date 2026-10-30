#pragma once
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <concepts>
#include <optional>

namespace rgn::coordination_detail {
// A mutable, copyable query-local positive contact probe. Inputs use seconds
// and the canonical combined body radius. A returned time certifies an actual
// continuous leaf contact; absence declines and never certifies route clearance.
// Views borrow immutable indices through certify(); copies own cursor/history
// state. No allocation, retained callback, host call or shared mutation is allowed.
// The callback admits geometry traversals/leaf queries and may throw to cancel.
// Pure local admission may decline without querying geometry or adding a charge.
template <class Probe, class Expand>
concept ReservationContactBandProbe = std::copy_constructible<Probe>
                                      && requires(Probe& probe,
                                                  double delay,
                                                  framework_detail::LinearRadiusSum radius,
                                                  const Expand& expand) {
                                             {
                                                 probe(delay, radius, expand)
                                             } -> std::same_as<std::optional<double>>;
                                         };

// Construct from two admitted nonempty route views and a real witness time.
// Construction is paid/cancellable too; no ownership escapes this invocation.
template <class Factory, class Expand>
concept ReservationContactBandProbeFactory = requires(const Factory& factory,
                                                      ReservationTrajectoryIndex::View moving,
                                                      ReservationTrajectoryIndex::View fixed,
                                                      double seconds,
                                                      const Expand& expand) {
    requires ReservationContactBandProbe<decltype(factory(moving, fixed, seconds, expand)), Expand>;
};
} // namespace rgn::coordination_detail
