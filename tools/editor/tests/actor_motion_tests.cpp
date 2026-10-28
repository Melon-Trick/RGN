#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/avoidance/physical_avoidance.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <utility>

#include <rgn_editor/actors/runtime/motion_publication.h>

#include "assertions.h"
#include "rgn/motion/avoidance/local_avoidance.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/trajectory/motion_plan.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/world/geometry/trajectory_constraint.h"
#include "rgn_editor/actors/runtime/actor_state.h"

namespace {
using namespace rgn_editor;
using namespace rgn;
using editor_tests::require;

void publicationContracts() {
    LocalAvoidanceSystem solver;
    ActorState actor;
    constexpr float dt = .5F;
    require(certifyActorSupport(actor, solver, solver, dt).status
                == ActorSupportStatus::missingVelocity,
            "unknown solver identity cannot certify support");
    const auto id = solver.addAgent({});
    require(id.has_value(), "register actor with the real native solver");
    actor.avoidanceId = *id;
    actor.avoidanceOffset = {0, 0, .9F};
    require(certifyActorSupport(actor, solver, solver, dt).status
                == ActorSupportStatus::outsideSupport,
            "ordinary motion without a certified plan is rejected");

    actor.actionPosition = Vec3{1, 0, 0};
    const auto certified = certifyActorSupport(actor, solver, solver, dt);
    require(certified.status == ActorSupportStatus::admitted && certified.next == Vec3{1, 0, 0}
                && actor.position == Vec3{},
            "action geometry is delegated without publishing a position");
    require(publishActorMotion(actor, solver, solver, dt), "publish authored action anchor");
    require(actor.position == Vec3{1, 0, 0} && actor.velocity == Vec3{2, 0, 0}
                && actor.acceleration == Vec3{4, 0, 0}
                && solver.position(*id) == std::optional<Vec3>{{1, 0, .9F}}
                && actor.trail.back() == actor.position,
            "anchor integration, derivatives and collision center agree");

    actor.proposedMotion = MovementState{{3, 0, 0}, {1, 0, 0}, {2, 0, 0}};
    const auto fullAction = certifyActorSupport(actor, solver, solver, dt);
    require(fullAction.status == ActorSupportStatus::admitted
                && fullAction.next == actor.proposedMotion->position,
            "support must certify the acknowledged full action state actually published");
    require(publishActorMotion(actor, solver, solver, dt), "publish acknowledged action state");
    require(actor.position == Vec3{3, 0, 0} && actor.velocity == Vec3{1, 0, 0}
                && actor.acceleration == Vec3{2, 0, 0},
            "full action observation overrides positional proposal and finite difference");

    actor.proposedDynamics.emplace();
    actor.proposedDynamics->motion.state.transform.translation = {5, 0, 0};
    actor.proposedDynamics->motion.state.linearVelocity = {3, 0, 0};
    require(publishActorMotion(actor, solver, solver, dt), "publish certified model state");
    require(actor.position == Vec3{5, 0, 0} && actor.velocity == Vec3{3, 0, 0}
                && !actor.proposedDynamics,
            "model pose has priority and its proposal is consumed");

    actor.landed = true;
    require(publishActorMotion(actor, solver, solver, dt), "publish held kinematic landing");
    require(actor.velocity == Vec3{} && actor.acceleration == Vec3{},
            "host landing policy preserves the held kinematic stop");
    actor.trail.resize(10'000);
    require(publishActorMotion(actor, solver, solver, dt) && actor.trail.size() == 10'000,
            "trail storage remains bounded");

    // Solver refusal leaves the complete actor observation/proposal unpublished;
    // foreign solver state still requires reset before retrying motion.
    require(solver.removeAgent(*id), "remove solver identity");
    actor.proposedDynamics.emplace();
    actor.proposedDynamics->motion.state.transform.translation = {7, 0, 0};
    const auto beforeRefusal = actor.position;
    require(!publishActorMotion(actor, solver, solver, dt) && actor.position == beforeRefusal
                && actor.proposedDynamics.has_value(),
            "sync refusal stops metadata publication and requires caller reset");
}

class PhysicalObservation final : public IPhysicalAvoidance {
public:
    std::optional<MovementState> state;
    mutable unsigned reads{};
    bool observeMotion(std::uint64_t,
                       const NavigationAgentProfile&,
                       const MovementState&,
                       const AvoidanceMotionSettings&) override {
        return false;
    }
    bool observeMotion(std::uint64_t, const MovementState&) override {
        return false;
    }
    bool clearMotion(std::uint64_t) override {
        return false;
    }
    std::optional<MovementState> motionState(std::uint64_t) const noexcept override {
        ++reads;
        return state;
    }
    AvoidanceStepResult lastStep() const noexcept override {
        return {};
    }
};
class IntervalSupport final : public TrajectoryConstraint {
public:
    Vec3 origin{}, axis{};
    float extent{};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::ground, 1, 1};
    }
    bool contains(Vec3 point) const override {
        const auto delta = point - origin;
        const auto along = dot(delta, axis);
        return point.finite() && along >= 0 && along <= extent && delta == axis * along;
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return radius == 0 && contains(a) && contains(b);
    }
};
struct PoseFixture {
    LocalAvoidanceSystem solver;
    PhysicalObservation physical;
    ActorState actor;
    std::shared_ptr<IntervalSupport> support{std::make_shared<IntervalSupport>()};
    static constexpr float dt = .5F;
    PoseFixture(float scale, Vec3 axis) {
        support->origin = Vec3{8, -16, 4} * scale;
        support->axis = axis;
        support->extent = 4 * scale;
        actor.position = at(1);
        actor.preferred = axis * scale;
        // A reserved command publishes its orientation along with its velocity.
        // The fixture must provide a rigid frame, like the native command producer.
        actor.movement.desiredForward = axis;
        actor.movement.desiredUp = {0, 0, 1};
        const auto identity = solver.addAgent(actor.position);
        require(identity.has_value(), "fixture solver identity");
        actor.avoidanceId = *identity;
        Path path;
        path.points = {{at(0)}, {at(4)}};
        MotionPlanSettings settings;
        settings.smoothing.mode = SmoothingMode::linear;
        require(actor.controller.setMotionPlan(
                    MotionPlan::buildConstrained(std::move(path), support, 0, settings)),
                "fixture retained convex support");
        actor.reservation = NavigationReservationExecution{}
                                .source(std::make_shared<NavigationReservations>())
                                .owner(1, 1)
                                .body(actor.controller.agent().radius, {});
        require(actor.reservation->valid(), "fixture has a valid reservation binding");
    }
    Vec3 at(float value) const {
        return support->origin + support->axis * (value * support->extent / 4);
    }
    ActorSupportResult certify() const {
        return certifyActorSupport(actor, solver, physical, dt);
    }
    void publish(Vec3 expected) {
        const auto result = certify();
        require(result.status == ActorSupportStatus::admitted && result.next == expected,
                "support observes the authoritative candidate without publishing it");
        require(publishActorMotion(actor, solver, physical, dt) && actor.position == expected
                    && solver.position(actor.avoidanceId) == std::optional{expected},
                "published anchor and synchronized body match the certified candidate");
    }
};
void reservedSources(float scale, Vec3 axis) {
    PoseFixture fixture(scale, axis);
    auto& actor = fixture.actor;
    fixture.physical.state = MovementState{fixture.at(6)};
    fixture.publish(fixture.at(1.5F));
    require(actor.velocity == axis * scale && fixture.physical.reads == 0,
            "reserved command never borrows the unrelated solver pose");
    fixture.physical.state = MovementState{fixture.at(2)};
    actor.preferred = axis * (10 * scale);
    const auto before = actor.position;
    const auto rejected = fixture.certify();
    require(rejected.status == ActorSupportStatus::outsideSupport
                && rejected.next == fixture.at(6.5F) && actor.position == before,
            "a safe solver pose cannot authorize the reserved displacement outside support");
    actor.proposedMotion = MovementState{fixture.at(3), axis * scale, {}};
    fixture.publish(fixture.at(3));
    actor.proposedMotion->position = fixture.at(6);
    require(fixture.certify().status == ActorSupportStatus::outsideSupport,
            "complete action state without a delegated rail still checks actual support");
}
void authoredAndSolverSources(float scale, Vec3 axis) {
    PoseFixture fixture(scale, axis);
    auto& actor = fixture.actor;
    actor.actionPosition = fixture.at(2);
    actor.proposedMotion = MovementState{fixture.at(3), {}, {}};
    fixture.publish(fixture.at(3));
    actor.proposedDynamics.emplace();
    actor.proposedDynamics->motion.state.transform.translation = fixture.at(4);
    actor.proposedDynamics->motion.state.linearVelocity = axis * scale;
    fixture.publish(fixture.at(4));
    require(actor.velocity == axis * scale, "model pose and velocity retain priority");
    actor.proposedMotion.reset();
    fixture.publish(fixture.at(2));
    actor.actionPosition.reset();
    actor.reservation.reset();
    fixture.physical.state = MovementState{fixture.at(1), axis * (2 * scale), {}};
    fixture.publish(fixture.at(1));
    require(actor.velocity == axis * (2 * scale), "ordinary physical pose remains authoritative");
    fixture.physical.state.reset();
    fixture.publish(fixture.at(1));
    require(actor.velocity == Vec3{}, "ordinary fallback uses solver velocity, not preference");
    const auto before = actor.position;
    require(fixture.solver.removeAgent(actor.avoidanceId), "retire solver observation");
    require(!publishActorMotion(actor, fixture.solver, fixture.physical, PoseFixture::dt)
                && actor.position == before,
            "missing fallback observation refuses before changing the actor pose");
}
void variedSources() {
    std::size_t variants{};
    for (const float scale : {.5F, 1.F, 4.F})
        for (const Vec3 axis :
             std::array{Vec3{1, 0, 0}, Vec3{-1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, -1, 0}}) {
            reservedSources(scale, axis);
            authoredAndSolverSources(scale, axis);
            ++variants;
        }
    std::cout << "actor_pose_variants=" << variants << '\n';
}
} // namespace

int main() {
    try {
        publicationContracts();
        variedSources();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
