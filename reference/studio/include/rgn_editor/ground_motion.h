#pragma once
#include <rgn/motion/trajectory/motion_plan.h>

#include <memory>

namespace rgn_editor {
struct ActorDefinition;
class BodyAudit;
/// Compose the retained navigation oracle with the immutable swept body audit.
/// Captures body/profile by value and retains both oracle and audit. Null if the
/// plan has no single support or terrain is absent; creates no path, projection,
/// fitting or arrival certificate. Geometry, stamp derivation, preferred-room and
/// concurrent-query capability remain those of the two supplied contracts.
/// D singleton plan wrappers and I copied profile IDs: O(D+I) capture/O(I) owned
/// profile storage, with one BodySupport allocation as before. The former O(1)
/// plan-reference copy also pinned P+C source/curve bytes; that retention is removed.
/// Oracle/audit implementations remain shared. Allocation, Jolt queries, source
/// fitting and eventual destruction have separate costs; no process-RSS bound.
[[nodiscard]] std::shared_ptr<const rgn::TrajectoryConstraint>
makeGroundBodySupport(const rgn::MotionPlan& navigation,
                      const ActorDefinition& actor,
                      const std::shared_ptr<const BodyAudit>& terrain);

// Prepare collision-free body motion inside the retained Ground corridor. The host's
// actual step capability bounds vertical correction; it cannot authorize a new link.
// Source points/topology remain available in Runner::route. The returned plan owns its
// adjusted points and the immutable terrain audit, including after the runner is reset.
// At most 32 overlap projections per point and 8 passes of 32 lift plus 32 normal
// candidates per edge. Every candidate also satisfies the retained surface envelope.
// This is a kinematic envelope, not gravity or contact-response physics.
rgn::MotionPlan prepareGroundMotion(const rgn::Path& source,
                                    const ActorDefinition& actor,
                                    float navigationRadius,
                                    float maximumStep,
                                    const std::shared_ptr<const BodyAudit>& terrain,
                                    const rgn::MotionPlanSettings& settings);
} // namespace rgn_editor
