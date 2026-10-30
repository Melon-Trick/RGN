#pragma once
#include <concepts>
#include <optional>
namespace rgn::coordination_detail {
// Borrow two validated immutable timed route views synchronously. Hints select
// times only; the visitor certifies real leaves through the common collision
// kernel. Return only its engaged result. Absence declines, never proves clear.
// The index adapter admits the initial full-route hint; every refinement and
// traversal admits caller work and propagates cancellation.
// No allocation, retained callbacks, host I/O or mutation.
template <class Policy, class View, class Expand, class Visitor>
concept ReservationWitnessHintStrategy = requires(const Policy& policy,
                                                  View a,
                                                  View b,
                                                  double radius,
                                                  const Expand& expand,
                                                  const Visitor& certify) {
    { policy(a, b, radius, expand, certify) } -> std::same_as<std::optional<double>>;
};
} // namespace rgn::coordination_detail
