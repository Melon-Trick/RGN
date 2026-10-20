#pragma once
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/scene/document.h>

#include "assertions.h"

namespace stationary_guidance_test {
// Exact binary32 tangency below unit coordinate magnitude: two quarter-unit
// radii plus the two native numeric reserves. A strict broad certificate cannot
// reject this pair; narrow admits touching. Quota tests share this geometry so
// a newly proved broad separation cannot silently remove their intended work.
struct NarrowTangentChord {
    static constexpr rgn::Vec3 from{-.5F, 0x1.0001p-1F, 0};
    static constexpr rgn::Vec3 to{.5F, 0x1.0001p-1F, 0};
    static constexpr rgn::NavigationStationaryGroundBody sphere{{}, {}, {}, {}, .25F};
};
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
class Ground final : public TrajectoryConstraint, public ConcurrentTrajectoryQueries {
public:
    mutable std::function<void()> callback;
    mutable std::atomic_size_t stampCalls{0};
    std::function<void()> onStamp;
    std::uint64_t revision{1};
    bool allowed{true};
    bool concurrent{true};
    bool concurrentTrajectoryQueries() const noexcept override {
        return concurrent;
    }
    TrajectoryConstraintStamp stamp() const override {
        ++stampCalls;
        if (onStamp)
            onStamp();
        return {navigation_domains::ground, 71, revision};
    }
    bool contains(Vec3 p) const override {
        return p.finite() && p.z == 0;
    }
    bool permitsSegment(Vec3 a, Vec3 b, float) const override {
        if (callback) {
            auto call = std::exchange(callback, {});
            call();
        }
        return allowed && contains(a) && contains(b);
    }
};
struct Fixture {
    Document document;
    std::shared_ptr<Ground> ground{std::make_shared<Ground>()};
    std::vector<ActorState> actors;
    std::size_t mover{}, fixed{1};
    Fixture(float scale = 1,
            bool rotated = false,
            bool reverse = false,
            SmoothingMode mode = SmoothingMode::linear,
            BodyKind kind = BodyKind::capsule) {
        document.actors.resize(2);
        document.arrivalPlacement.enabled = true;
        document.arrivalPlacement.allowStationaryGuidance = true;
        document.arrivalPlacement.maximumPreparationBytes = 1048576;
        document.arrivalPlacement.guidancePairChecks = 100000;
        actors.resize(2);
        const auto transform = [=](float x, float y) {
            return rotated ? Vec3{-scale * y + 7, scale * x - 9, 0} : Vec3{scale * x, scale * y, 0};
        };
        const auto provider = std::make_shared<GroundNavigationProvider>();
        for (std::size_t i = 0; i < 2; ++i) {
            auto& def = document.actors[i];
            def.body = kind;
            def.profile.radius = .2F * scale;
            def.profile.height = .4F * scale;
            def.controller.arrivalRadius(.5F * scale);
            def.controller.waypointTolerance = .1F * scale;
            def.controller.motionPlan.smoothing.mode = mode;
            def.controller.motionPlan.fitting.maximumCurveDeviation = .05F * scale;
            auto& actor = actors[i];
            actor.position = transform(i == 0 ? -4.F : 0.F, 0);
            actor.avoidanceOffset = {0, 0, .2F * scale};
            actor.targets = {transform(4, 0)};
            actor.arrivalSubset = NavigationArrivalSubset{actor.targets.front(), .1F * scale};
            actor.groundProvider = provider;
            actor.runnable = true;
            Path path;
            path.points = {{actor.position}, {actor.targets.front()}};
            actor.controller = MovementController(def.profile, def.controller);
            require(actor.controller.setMotionPlan(MotionPlan::buildConstrained(
                        std::move(path), ground, 0, def.controller.motionPlan)),
                    "fixture native source plan");
        }
        actors[fixed].arrived = actors[fixed].parked = true;
        for (std::size_t frame = 0; frame < 240; ++frame)
            static_cast<void>(
                actors[mover].controller.update(actors[mover].observedMovement(), 1.F / 60));
        require(actors[mover].controller.progress().status == NavigationProgressStatus::stalled,
                "native progress monitor supplies the recovery trigger");
        if (reverse) {
            std::swap(actors[0], actors[1]);
            std::swap(document.actors[0], document.actors[1]);
            mover = 1;
            fixed = 0;
        }
    }
};
} // namespace stationary_guidance_test
