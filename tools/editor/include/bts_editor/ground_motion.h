#pragma once
#include <beyond_the_stars/motion/trajectory/motion_plan.h>

#include <memory>

#include <bts_editor/body_audit.h>

namespace bts_editor {
// Prepare collision-free body motion inside the retained Ground corridor. The host's
// actual step capability bounds vertical correction; it cannot authorize a new link.
// Source points/topology remain available in Runner::route. The returned plan owns its
// adjusted points and the immutable terrain audit, including after the runner is reset.
// At most 32 overlap projections per point and 8 passes of 32 lift plus 32 normal
// candidates per edge. Every candidate also satisfies the retained surface envelope.
// This is a kinematic envelope, not gravity or contact-response physics.
beyond_the_stars::MotionPlan
prepareGroundMotion(const beyond_the_stars::Path& source,
                    const ActorDefinition& actor,
                    float navigationRadius,
                    float maximumStep,
                    const std::shared_ptr<const BodyAudit>& terrain,
                    const beyond_the_stars::MotionPlanSettings& settings);
} // namespace bts_editor
