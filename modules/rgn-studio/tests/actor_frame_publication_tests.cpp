#include <rgn/motion/avoidance/avoidance_settings.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_shape.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <functional>
#include <iostream>
#include <limits>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/runner/frame_publication.h>

#include "allocation_failure.h"
#include "assertions.h"

namespace {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
class ObservedSolver final : public ILocalAvoidance {
public:
    LocalAvoidanceSystem native;
    std::function<bool(std::size_t)> before;
    std::function<void(std::size_t)> after;
    std::size_t calls{};
    bool valid() const noexcept override {
        return native.valid();
    }
    std::optional<AgentId> addAgent(Vec3 p) override {
        return native.addAgent(p);
    }
    std::optional<AgentId> addAgent(Vec3 p, const AvoidanceAgentSettings& s) override {
        return native.addAgent(p, s);
    }
    bool removeAgent(AgentId id) override {
        return native.removeAgent(id);
    }
    std::size_t agentCount() const noexcept override {
        return native.agentCount();
    }
    bool setPreferredVelocity(AgentId id, Vec3 v) override {
        return native.setPreferredVelocity(id, v);
    }
    bool setShape(AgentId id, NavigationShape shape) override {
        return native.setShape(id, shape);
    }
    std::optional<Vec3> position(AgentId id) const override {
        return native.position(id);
    }
    std::optional<Vec3> velocity(AgentId id) const override {
        return native.velocity(id);
    }
    bool step() override {
        return native.step();
    }
    bool setPosition(AgentId id, Vec3 p) override {
        const auto index = calls++;
        if (before && !before(index))
            return false;
        const auto result = native.setPosition(id, p);
        if (after)
            after(index);
        return result;
    }
};
struct Fixture {
    ObservedSolver solver;
    std::vector<ActorState> actors{3};
    std::array<ActorMotionPublication, 3> staging;
    std::array<Vec3, 3> original;
    float scale;
    explicit Fixture(float selectedScale = 1, bool reverse = false) : scale(selectedScale) {
        for (std::size_t i = 0; i < actors.size(); ++i) {
            auto& actor = actors[i];
            original[i] = Vec3{static_cast<float>(i) * 8, 2, -4} * scale;
            actor.position = original[i];
            actor.velocity = {scale, 0, 0};
            actor.acceleration = {0, scale, 0};
            actor.proposedMotion =
                MovementState{actor.position + Vec3{scale, 0, 0}, {scale, 0, 0}, {0, scale, 0}};
            actor.proposedMotion->support = NavigationSupportState::supported;
            actor.movement.desiredForward = {1, 0, 0};
            actor.movement.desiredUp = {0, 0, 1};
            actor.trail = {actor.position};
            actor.runnable = true;
            actor.dynamics.receipt = NavigationDrivenStepReceipt{
                NavigationDrivenStepOrigin::hostParking,
                TrajectoryConstraintStamp{navigation_domains::volume, 11, 13}};
            const auto id = solver.addAgent(actor.position);
            require(id.has_value(), "fixture solver identity");
            actor.avoidanceId = *id;
        }
        actors.back().proposedDynamics.emplace();
        actors.back().proposedDynamics->motion.state.transform.translation =
            actors.back().proposedMotion->position;
        actors.back().proposedDynamics->motion.state.linearVelocity = {scale, 0, 0};
        actors.back().proposedDynamics->receipt = NavigationDrivenStepReceipt{
            NavigationDrivenStepOrigin::actionPrediction,
            TrajectoryConstraintStamp{navigation_domains::volume, 23, 29}};
        if (reverse) {
            std::swap(actors.front(), actors.back());
            std::swap(original.front(), original.back());
        }
    }
    void unchanged() const {
        for (std::size_t i = 0; i < actors.size(); ++i) {
            require(actors[i].position == original[i] && actors[i].trail.size() == 1
                        && actors[i].trail.front() == original[i]
                        && actors[i].velocity == Vec3{scale, 0, 0}
                        && actors[i].acceleration == Vec3{0, scale, 0}
                        && actors[i].physicalSupport == NavigationSupportState::unknown
                        && actors[i].dynamics.motion.state.transform.translation == Vec3{}
                        && actors[i].dynamics.receipt
                        && actors[i].dynamics.receipt->origin
                               == NavigationDrivenStepOrigin::hostParking
                        && actors[i].dynamics.receipt->constraint
                               == std::optional{TrajectoryConstraintStamp{
                                   navigation_domains::volume, 11, 13}},
                    "no physical observation or trace prefix is published");
        }
        require(std::ranges::any_of(
                    actors, [](const auto& actor) { return actor.proposedDynamics.has_value(); }),
                "unpublished model proposal remains retained");
    }
    ActorPublicationResult publish(std::size_t limit = 4) {
        return publishActorMotionFrame(actors, staging, solver, solver.native, .5F, limit);
    }
};
void refusals(float scale, bool reverse) {
    for (std::size_t at = 0; at < 3; ++at) {
        for (const bool throwing : {false, true}) {
            Fixture f(scale, reverse);
            f.solver.before = [&](std::size_t index) {
                f.unchanged();
                if (index == at && throwing)
                    throw std::runtime_error("sync refused");
                return index != at;
            };
            bool caught{};
            ActorPublicationResult result;
            try {
                result = f.publish();
            } catch (const std::runtime_error&) {
                caught = true;
            }
            require(caught == throwing
                        && (throwing
                            || (result.status == ActorPublicationStatus::synchronizationFailed
                                && result.index == at)),
                    "foreign refusal/exception preserves exact failure position");
            f.unchanged();
            require(f.solver.calls == at + 1, "no later synchronization after refusal");
            if (at)
                require(f.solver.position(f.actors.front().avoidanceId)
                            != std::optional{f.original.front()},
                        "foreign solver may be partial and needs reset");
        }
    }
}
void receiptPublications() {
    std::size_t variants{};
    for (const float scale : {.5F, 1.F, 4.F})
        for (const bool reverse : {false, true})
            for (const auto origin : {NavigationDrivenStepOrigin::model,
                                      NavigationDrivenStepOrigin::hostParking,
                                      NavigationDrivenStepOrigin::reservedHold,
                                      NavigationDrivenStepOrigin::actionPrediction,
                                      NavigationDrivenStepOrigin::observedActionAcknowledgement}) {
                Fixture f(scale, reverse);
                std::array<bool, 3> proposed{};
                for (std::size_t i = 0; i < f.actors.size(); ++i) {
                    proposed[i] = f.actors[i].proposedDynamics.has_value();
                    if (proposed[i])
                        f.actors[i].proposedDynamics->receipt->origin = origin;
                }
                f.solver.before = [&](std::size_t) {
                    f.unchanged();
                    return true;
                };
                require(f.publish().status == ActorPublicationStatus::success,
                        "receipt group publication");
                for (std::size_t i = 0; i < f.actors.size(); ++i) {
                    const auto& receipt = f.actors[i].dynamics.receipt;
                    require(receipt.has_value() == proposed[i],
                            "only the current dynamics payload has a receipt");
                    if (receipt)
                        require(receipt->origin == origin
                                    && receipt->constraint
                                           == std::optional{TrajectoryConstraintStamp{
                                               navigation_domains::volume, 23, 29}},
                                "origin and complete source publish with the actual body");
                }
                f.solver.before = {};
                require(f.publish().status == ActorPublicationStatus::success,
                        "following non-model frame");
                require(std::ranges::none_of(
                            f.actors,
                            [](const auto& actor) { return actor.dynamics.receipt.has_value(); }),
                        "a later frame cannot reuse the previous receipt");
                ++variants;
            }
    std::cout << "Studio_receipt_publication variants=" << variants
              << " refused_sync=36 refused_allocation=3\n";
}
void allocationContracts() {
    for (std::size_t at = 0; at < 3; ++at) {
        Fixture f;
        for (std::size_t i = 0; i < at; ++i)
            f.actors[i].trail.reserve(4);
        allocation_failure::arm(0);
        bool caught{};
        try {
            static_cast<void>(f.publish());
        } catch (const std::bad_alloc&) {
            caught = true;
        }
        const auto injected = allocation_failure::disarm();
        require(caught && injected && !f.solver.calls,
                "trace admission failure precedes every synchronization");
        f.unchanged();
    }
    Fixture f;
    f.solver.before = [&](std::size_t) {
        f.unchanged();
        return true;
    };
    f.solver.after = [&](std::size_t index) {
        if (index + 1 == f.actors.size())
            allocation_failure::armPersistent();
    };
    const auto result = f.publish(2);
    const auto allocation = allocation_failure::disarm();
    require(result.status == ActorPublicationStatus::success && !allocation,
            "final publication contains no allocation after the last foreign callback");
    for (const auto& actor : f.actors)
        require(actor.position == actor.proposedMotion->position && actor.trail.size() == 2
                    && !actor.proposedDynamics,
                "complete group observations, traces and proposal consumption");
}
void boundsAndRecording() {
    Fixture shortBuffer;
    require(publishActorMotionFrame(shortBuffer.actors,
                                    std::span(shortBuffer.staging).first(2),
                                    shortBuffer.solver,
                                    shortBuffer.solver.native,
                                    .5F,
                                    4)
                    .status
                == ActorPublicationStatus::invalidRequest,
            "caller staging extent is checked before mutation");
    shortBuffer.unchanged();
    for (const std::size_t limit : {0U, 1U, 2U, 5U}) {
        Fixture f;
        for (std::size_t step = 0; step < 8; ++step)
            require(f.publish(limit).status == ActorPublicationStatus::success,
                    "bounded record replay");
        for (const auto& actor : f.actors)
            require(actor.trail.size() == std::max(std::size_t{1}, std::min(limit, std::size_t{9})),
                    "user append limit neither truncates old samples nor adds hidden samples");
    }
}
void invalidObservations() {
    for (const auto dt : {0.F,
                          -1.F,
                          std::numeric_limits<float>::infinity(),
                          std::numeric_limits<float>::quiet_NaN()}) {
        Fixture f;
        require(
            publishActorMotionFrame(f.actors, f.staging, f.solver, f.solver.native, dt, 4).status
                    == ActorPublicationStatus::invalidRequest
                && !f.solver.calls,
            "invalid timesteps cannot publish or synchronize a frame");
        f.unchanged();
        require(!publishActorMotion(f.actors.front(), f.solver, f.solver.native, dt, 4)
                    && !f.solver.calls,
                "single actor rejects the same invalid timestep before synchronization");
        f.unchanged();
    }
    Fixture absent;
    absent.actors.front().proposedMotion.reset();
    require(absent.solver.removeAgent(absent.actors.front().avoidanceId), "retire observation");
    require(absent.publish().status == ActorPublicationStatus::invalidObservation
                && !absent.solver.calls,
            "missing observation refuses before every synchronization");
    absent.unchanged();
    Fixture invalid;
    invalid.actors.front().proposedMotion->position.x = std::numeric_limits<float>::infinity();
    require(invalid.publish().status == ActorPublicationStatus::invalidObservation
                && !invalid.solver.calls,
            "nonfinite authored observations cannot publish a frame");
    invalid.unchanged();
}
template <class Edit>
std::size_t refuseMetadata(const Edit& edit) {
    std::size_t count{};
    for (float scale : {.5F, 1.F, 4.F})
        for (bool reverse : {false, true})
            for (std::size_t at = 0; at < 3; ++at)
                for (bool single : {false, true}) {
                    Fixture f(scale, reverse);
                    edit(f.actors[at]);
                    if (single) {
                        require(
                            !publishActorMotion(f.actors[at], f.solver, f.solver.native, .5F, 4),
                            "single actor refuses invalid metadata");
                    } else {
                        const auto result = f.publish();
                        require(result.status == ActorPublicationStatus::invalidObservation
                                    && result.index == at,
                                "invalid metadata refuses the complete frame at its source");
                    }
                    require(!f.solver.calls, "invalid metadata precedes every synchronization");
                    f.unchanged();
                    ++count;
                }
    return count;
}
void invalidAccelerations() {
    std::size_t count{};
    for (float bad : {std::numeric_limits<float>::quiet_NaN(),
                      std::numeric_limits<float>::infinity(),
                      -std::numeric_limits<float>::infinity()})
        for (auto component : {&Vec3::x, &Vec3::y, &Vec3::z})
            for (bool landing : {false, true})
                for (bool command : {false, true})
                    count += refuseMetadata([&](ActorState& actor) {
                        if (command) {
                            actor.reservation.emplace();
                            actor.proposedMotion.reset();
                            actor.movement.desiredAcceleration.*component = bad;
                        } else {
                            actor.proposedMotion->acceleration.*component = bad;
                        }
                        actor.landed = landing;
                    });
    std::cout << "actor_metadata_acceleration_refusals=" << count << '\n';
}
void invalidOrientations() {
    std::size_t count{};
    for (Vec3 bad : {Vec3{},
                     Vec3{0, 0, 1},
                     Vec3{std::numeric_limits<float>::quiet_NaN(), 0, 0},
                     Vec3{std::numeric_limits<float>::infinity(), 0, 0}})
        for (bool command : {false, true})
            for (bool swap : {false, true})
                count += refuseMetadata([&](ActorState& actor) {
                    actor.reservation.emplace();
                    Vec3 forward = bad, up{0, 0, 1};
                    if (swap)
                        std::swap(forward, up);
                    if (command) {
                        actor.proposedMotion.reset();
                        actor.movement.desiredForward = forward;
                        actor.movement.desiredUp = up;
                    } else {
                        actor.proposedMotion->forward = forward;
                        actor.proposedMotion->up = up;
                    }
                });
    std::cout << "actor_metadata_orientation_refusals=" << count << '\n';
}
void invalidModelMetadata() {
    std::size_t count{};
    for (int field = 0; field < 9; ++field)
        count += refuseMetadata([&](ActorState& actor) {
            actor.proposedDynamics.emplace();
            auto& value = *actor.proposedDynamics;
            value.motion.state.transform.translation = actor.proposedMotion->position;
            const auto bad = std::numeric_limits<float>::quiet_NaN();
            switch (field) {
                case 0:
                    value.motion.state.angularVelocity.y = bad;
                    break;
                case 1:
                    value.motion.state.engineSpeedRadians = bad;
                    break;
                case 2:
                    value.motion.state.transform.up = {};
                    break;
                case 3:
                    value.motion.linearAcceleration.z = bad;
                    break;
                case 4:
                    value.motion.angularAcceleration.x = bad;
                    break;
                case 5:
                    value.motion.tractionUsage = -.5F;
                    break;
                case 6:
                    value.motion.rolloverRisk = -.5F;
                    break;
                case 7:
                    value.control.throttle = bad;
                    break;
                case 8:
                    value.control.lift = 2;
                    break;
                default:
                    throw std::logic_error("unknown metadata fixture field");
            }
        });
    std::cout << "actor_metadata_model_refusals=" << count << '\n';
}
void invalidSupport() {
    std::size_t count{};
    for (auto bad : {3U, std::numeric_limits<unsigned>::max()})
        count += refuseMetadata([&](ActorState& actor) {
            actor.proposedMotion->support = static_cast<NavigationSupportState>(bad);
        });
    std::cout << "actor_metadata_support_refusals=" << count << '\n';
}
void derivedAndValidMetadata() {
    Fixture overflow;
    auto& actor = overflow.actors.front();
    actor.proposedMotion.reset();
    actor.actionPosition = actor.position;
    actor.velocity.x = -std::numeric_limits<float>::max();
    // The selected pose is finite; its finite difference overflows in float.
    // It must be rejected before the first solver setter or a landing hold.
    actor.actionPosition->x += .25F;
    const auto before = actor.position;
    require(overflow.publish().status == ActorPublicationStatus::invalidObservation
                && !overflow.solver.calls && actor.position == before,
            "derived acceleration overflow cannot publish");
    std::size_t count{};
    for (const auto support : {NavigationSupportState::unknown,
                               NavigationSupportState::unsupported,
                               NavigationSupportState::supported})
        for (bool single : {false, true}) {
            Fixture f;
            auto& selected = f.actors[1];
            selected.reservation.emplace();
            selected.proposedMotion->forward = {0, 2, 0};
            selected.proposedMotion->up = {0, 0, 3};
            selected.proposedMotion->support = support;
            selected.proposedMotion->acceleration = {1.e30F, 0, 0};
            // Unselected positional input cannot veto the selected complete state.
            selected.actionPosition = Vec3{std::numeric_limits<float>::quiet_NaN(), 0, 0};
            const auto expected = *selected.proposedMotion;
            const bool ok = single ? publishActorMotion(selected, f.solver, f.solver.native, .5F, 4)
                                   : f.publish().status == ActorPublicationStatus::success;
            require(
                ok && selected.position == expected.position
                    && selected.velocity == expected.velocity
                    && selected.acceleration == expected.acceleration
                    && selected.physicalSupport == expected.support
                    && selected.dynamics.motion.state.transform.forward == expected.forward
                    && selected.dynamics.motion.state.transform.up == expected.up,
                "valid metadata is preserved without normalization, contact inference or limits");
            ++count;
        }
    std::cout << "actor_metadata_derived_refusals=1 valid_publications=" << count << '\n';
}
void terminalUnchanged(const Fixture& fixture) {
    fixture.unchanged();
    for (const auto& actor : fixture.actors)
        require(actor.status.empty() && !actor.arrived && !actor.parked && actor.completedLegs == 0,
                "terminal metadata remains unpublished during preparation and callbacks");
}
void terminalPublication(unsigned category, float scale, bool reverse) {
    Fixture fixture(scale, reverse);
    FramePublication terminal;
    terminal.capture(fixture.actors);
    fixture.solver.before = [&](std::size_t index) {
        terminalUnchanged(fixture);
        if (index == 1 && category == 2)
            throw std::runtime_error("terminal synchronization exception");
        return index != 1 || category != 1;
    };
    fixture.solver.after = [&](std::size_t index) {
        if (category == 0 && index + 1 == fixture.actors.size())
            allocation_failure::armPersistent();
    };
    ActorPublicationResult result;
    bool caught{};
    try {
        if (category == 4)
            allocation_failure::arm(0);
        for (auto& value : terminal.prepared()) {
            value.status = "Prepared terminal observation for every actor";
            value.arrived = value.parked = true;
            value.completedLegs = 1;
        }
        if (category == 3)
            allocation_failure::arm(0);
        result = fixture.publish();
        if (result.status == ActorPublicationStatus::success)
            terminal.publish(fixture.actors);
    } catch (const std::exception&) {
        caught = true;
    }
    const bool injected = allocation_failure::disarm();
    if (category == 0) {
        require(!caught && !injected && result.status == ActorPublicationStatus::success,
                "motion and terminal commit do not allocate after synchronization");
        for (const auto& actor : fixture.actors)
            require(actor.arrived && actor.parked && actor.completedLegs == 1
                        && actor.status == "Prepared terminal observation for every actor"
                        && actor.position == actor.proposedMotion->position
                        && actor.trail.size() == 2,
                    "motion and terminal observations publish as one serialized frame");
        return;
    }
    require(caught == (category >= 2) && injected == (category >= 3),
            "typed synchronization refusal or injected exception remains observable");
    if (category == 1)
        require(result.status == ActorPublicationStatus::synchronizationFailed,
                "terminal composition preserves typed synchronization refusal");
    terminalUnchanged(fixture);
    if (category >= 3)
        require(!fixture.solver.calls, "all allocation admission precedes synchronization");
}
void terminalContracts() {
    for (unsigned category = 0; category < 5; ++category)
        for (const float scale : {.5F, 1.F, 4.F})
            terminalPublication(category, scale, scale == 4.F);
    std::cout << "Studio_terminal_publication categories=5 variants=15 committed=3 "
                 "sync_refused=3 sync_exceptions=3 trace_refused=3 metadata_refused=3\n";
}

void invalidMetadata() {
    invalidAccelerations();
    invalidOrientations();
    invalidModelMetadata();
    invalidSupport();
    derivedAndValidMetadata();
}
} // namespace
int main() {
    try {
        for (const float scale : {.5F, 1.F, 4.F})
            for (const bool reverse : {false, true})
                refusals(scale, reverse);
        receiptPublications();
        allocationContracts();
        boundsAndRecording();
        invalidObservations();
        invalidMetadata();
        terminalContracts();
        std::cout
            << "actor_frame_refusals=36 actor_frame_growth_failures=3 actor_frame_trace_limits=4\n";
    } catch (const std::exception& error) {
        static_cast<void>(allocation_failure::disarm());
        std::cerr << error.what() << '\n';
        return 1;
    }
}
