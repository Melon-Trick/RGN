#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/planning/core/query_options.h>

namespace rgn {
/// CBS on complete, physically predicted routes. Resolves conflicts by branching on each
/// participant's departure tick. Exact search minimizes total delay within the
/// table's delay horizon; boundedArrival limits the prepared arrival-sum objective
/// by maximumObjectiveFactor relative to that finite optimum. It does not bound
/// observed physical execution latency.
/// Waits require canWait and an observed body at rest. Trajectories, acceleration, actions
/// and per-agent capabilities are preserved exactly; no retiming or intermediate stop occurs.
/// Goals stay occupied through the common latest possible completion. This does not choose
/// alternative geometric routes. The host still certifies terrain and physical predictions.
/// Shared/high-level allocations and owned forecast payload are admitted before allocation;
/// input storage, returned schedules after this call and allocator metadata are not retained
/// by the search budget. Interrupted or exhausted searches expose no partial schedules.
[[nodiscard]] NavigationReservationRecovery
previewCbsMotionReservations(const NavigationReservations& table,
                             std::span<const NavigationPreparedReservation> agents,
                             const NavigationReservationRecoverySettings& recovery = {},
                             const NavigationReservationCbsSettings& settings = {},
                             const QueryControl& control = {});
/// Preview then atomic publication; callers serialize table/world edits and physical updates
/// for this operation, exactly as for publishMotionReservations. Refusal preserves the table.
[[nodiscard]] NavigationReservationRecovery
publishCbsMotionReservations(NavigationReservations& table,
                             std::span<const NavigationPreparedReservation> agents,
                             const NavigationReservationRecoverySettings& recovery = {},
                             const NavigationReservationCbsSettings& settings = {},
                             const QueryControl& control = {});
} // namespace rgn
