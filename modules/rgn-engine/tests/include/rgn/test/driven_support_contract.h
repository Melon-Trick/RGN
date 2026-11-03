#pragma once
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test/motion_plan_fixture.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "obj_mesh.h"

namespace rgn::test::driven_support_contract {
inline void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
enum class Case {
    feasible,
    supportRefusal,
    dynamicsRefusal,
    oracleFailure,
    finalResponse
};
class OracleFailure final : public std::runtime_error {
public:
    OracleFailure() : std::runtime_error("support oracle fixture failure") {}
};
// Convex strip: endpoint clearance certifies the whole chord. All coordinates
// are source-relative and transform with the fixture; no runtime world or body.
class Strip final : public TrajectoryConstraint {
public:
    Vec3 center, direction, side;
    float scale;
    const std::atomic_size_t* failAfterModel{};
    Strip(Vec3 centerValue, Vec3 directionValue, Vec3 sideValue, float scaleValue)
        : center(centerValue), direction(directionValue), side(sideValue), scale(scaleValue) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 1};
    }
    bool contains(Vec3 point) const override {
        return allows(point, 0);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        if (failAfterModel && failAfterModel->load() > 0)
            throw OracleFailure{};
        return allows(a, radius) && allows(b, radius);
    }
    float preferredRoom(Vec3, float, float) const override {
        return 0;
    }

private:
    bool allows(Vec3 p, float radius) const {
        const auto local = p - center;
        return p.finite() && std::isfinite(radius) && radius >= 0
               && std::abs(dot(local, direction)) + radius <= 2 * scale
               && std::abs(dot(local, side)) + radius <= .012F * scale
               && std::abs(local.z) + radius <= scale;
    }
};
// Pure deterministic test dynamics, plus explicit fault variants. Atomic counts
// observe work only; no live body/state or host action is advanced by this model.
class CoupledModel final : public INavigationMotionModel {
public:
    mutable std::atomic_size_t calls;
    CoupledModel(Vec3 direction, Vec3 side, float scale, Case kind)
        : direction_(direction), side_(side), scale_(scale), kind_(kind) {}
    std::string_view name() const noexcept override {
        return "support-coupling-fixture";
    }
    bool valid() const noexcept override {
        return true;
    }
    NavigationMotionStep step(const NavigationMotionState& source,
                              const NavigationMotionControl& control,
                              const NavigationMotionEnvironment&,
                              float dt) const override {
        ++calls;
        NavigationMotionStep result;
        result.state = source;
        result.state.linearVelocity = (direction_ + side_) * (control.throttle * scale_);
        if (kind_ == Case::dynamicsRefusal)
            result.state.linearVelocity = direction_ * (10000 * scale_);
        result.state.transform.translation += result.state.linearVelocity * dt;
        if (kind_ == Case::supportRefusal) {
            result.state.linearVelocity = source.linearVelocity;
            result.state.transform.translation = source.transform.translation + side_ * scale_;
        }
        result.linearAcceleration = (result.state.linearVelocity - source.linearVelocity) / dt;
        return result;
    }

private:
    Vec3 direction_, side_;
    float scale_;
    Case kind_;
};
// Fault at final response only: preserve all forecast calls/work, corrupt the
// returned pose after the genuine final integration. It must never be published.
class FinalResponse final : public motion_detail::IMotionDriverRollout {
public:
    FinalResponse(const CoupledModel& model, Vec3 corruption)
        : source_(model), corruption_(corruption) {}
    bool valid() const noexcept override {
        return source_.valid();
    }
    motion_detail::MotionDriverPrediction
    evaluate(const motion_detail::MotionDriverRolloutInput& input,
             const NavigationMotionControl& control,
             std::size_t& work) const override {
        return source_.evaluate(input, control, work);
    }
    NavigationMotionStep immediate(const motion_detail::MotionDriverRolloutInput& input,
                                   const NavigationMotionControl& control,
                                   std::size_t& work) const override {
        auto result = source_.immediate(input, control, work);
        result.state.transform.translation += corruption_;
        return result;
    }

private:
    motion_detail::StatelessMotionDriverRollout source_;
    Vec3 corruption_;
};
inline NavigationAgentProfile profile(float scale) {
    NavigationAgentProfile result;
    static_cast<void>(result.domains.allow(navigation_domains::volume));
    result.radius = .01F * scale;
    result.height = .02F * scale;
    result.maximumSpeed = 2 * scale;
    result.maximumAcceleration = result.maximumDeceleration = 1000 * scale;
    result.maximumJerk = 100000 * scale;
    return result;
}
inline MovementController controller(const std::shared_ptr<Strip>& strip, float scale) {
    MovementControllerSettings tracking;
    tracking.maximumPredictionSteps = 0;
    tracking.waypointTolerance = tracking.arrivalTolerance = .05F * scale;
    tracking.lookAheadDistance = .5F * scale;
    tracking.slowdownDistance = .2F * scale;
    MovementController result{profile(scale), tracking};
    Path path;
    path.points = {PathPoint{strip->center - strip->direction * scale},
                   PathPoint{strip->center + strip->direction * scale}};
    for (auto& p : path.points) {
        p.direction = p.facingDirection = strip->direction;
        p.recommendedSpeed = 2 * scale;
        p.clearance = .012F * scale;
    }
    const auto plan = MotionPlan::buildConstrained(path, strip, result.agent().radius);
    require(result.setMotionPlan(plan), "retained strip plan admitted before dynamics");
    return result;
}
inline void unchanged(const NavigationProgressSnapshot& before, const MovementController& after) {
    const auto state = after.progress();
    require(state.status == before.status && state.pathPointIndex == before.pathPointIndex
                && state.secondsWithoutProgress == before.secondsWithoutProgress
                && state.referenceRemainingDistance == before.referenceRemainingDistance,
            "refusal or exception rolls tracking back without authority transfer");
}
inline void supportCase(float scale, bool turn, float sign, Case kind) {
    constexpr float interval = 1.F / 64;
    const Vec3 direction = turn ? Vec3{0, sign, 0} : Vec3{sign, 0, 0};
    const auto side = cross(Vec3{0, 0, 1}, direction);
    const auto strip = std::make_shared<Strip>(Vec3{2, -3, .5F} * scale, direction, side, scale);
    auto cursor = controller(strip, scale);
    const auto before = cursor.progress();
    NavigationDrivenState state;
    state.motion.state.transform.translation = strip->center - direction * scale;
    state.motion.state.transform.forward = direction;
    const auto source = state.motion.state;
    NavigationDrivenSettings settings;
    settings.parkingEnabled = false;
    settings.driver.predictionSteps = settings.driver.sweeps = 1;
    settings.driver.horizon = interval;
    settings.driver.orientationWeight = settings.driver.angularVelocityWeight = 0;
    CoupledModel model{direction, side, scale, kind};
    const motion_detail::StatelessMotionDriverRollout ordinary{model};
    const FinalResponse final{model, side * scale};
    const motion_detail::IMotionDriverRollout& rollout =
        kind == Case::finalResponse
            ? static_cast<const motion_detail::IMotionDriverRollout&>(final)
            : static_cast<const motion_detail::IMotionDriverRollout&>(ordinary);
    if (kind == Case::oracleFailure)
        strip->failAfterModel = &model.calls;
    std::optional<NavigationDrivenStepOrigin> origin{NavigationDrivenStepOrigin::hostParking};
    NavigationDrivenMovement candidate;
    bool threw{};
    try {
        candidate = motion_detail::driveMovementStep(
            cursor, rollout, settings, state, interval, false, &origin);
    } catch (const OracleFailure&) {
        threw = true;
    }
    strip->failAfterModel = nullptr;
    require(threw == (kind == Case::oracleFailure), "original oracle failure propagates");
    require(state.motion.state.transform == source.transform
                && state.motion.state.linearVelocity == source.linearVelocity,
            "candidate preparation leaves its observed source intact");
    if (kind == Case::feasible) {
        require(candidate.movement.valid && origin == NavigationDrivenStepOrigin::model
                    && dot(candidate.next.motion.state.linearVelocity, direction) > 0
                    && strip->permitsSegment(source.transform.translation,
                                             candidate.next.motion.state.transform.translation,
                                             requiredMotionPlan(cursor).clearanceRadius()),
                "joint dynamics/support selection finds an admissible moving candidate");
    } else {
        unchanged(before, cursor);
        require(!candidate.movement.valid && !origin, "refusal never publishes a candidate/origin");
        if (threw)
            require(model.calls == 2,
                    "oracle failure stops after the first forecast without retry");
        else {
            const auto expected = kind == Case::dynamicsRefusal
                                      ? NavigationDrivenStatus::commandRejected
                                      : NavigationDrivenStatus::supportRejected;
            require(candidate.status == expected && candidate.modelSteps == model.calls,
                    "typed refusal and all completed forecast work are retained");
        }
    }
}
inline void run() {
    std::cout << "driven_support_contract_begin\n";
    std::array<std::size_t, 5> counts{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (float sign : {-1.F, 1.F})
                for (std::size_t i = 0; i < counts.size(); ++i) {
                    supportCase(scale, turn, sign, static_cast<Case>(i));
                    ++counts[i];
                }
    require(counts == std::array<std::size_t, 5>{12, 12, 12, 12, 12},
            "five support contract categories execute");
    std::cout << "driven_support_contract feasible=" << counts[0] << " support=" << counts[1]
              << " dynamics=" << counts[2] << " exception=" << counts[3] << " final=" << counts[4]
              << "\ndriven_support_contract_end\n";
}
#if defined(RGN_HAS_GROUND)
inline bool recastStep(NavigationEngine& engine,
                       NavigationEngineAgentHandle agent,
                       const NavigationAgentSettings& settings,
                       Vec3 start,
                       Vec3 goal) {
    if (!engine.navigate(agent, start, goal)) {
        std::cout << " routed=0\n";
        return false;
    }
    const auto plan = engine.motionPlan(agent);
    if (!plan || plan->segmentCount() != 1) {
        std::cout << " routed=1 unsupported=1\n";
        return false;
    }
    const auto leaf = plan->segment(0);
    require(leaf.has_value(), "external route has its admitted leaf");
    MovementController cursor{settings.profile(), settings.tracking};
    require(cursor.setMotionPlan(*leaf), "external provider leaf is executable");
    const auto& active = requiredMotionPlan(cursor);
    require(!active.path().points.empty(), "external source is the resolved route anchor");
    NavigationDrivenState observed;
    observed.motion.state.transform.translation = active.path().points.front().position;
    observed.support = NavigationSupportState::supported;
    const auto source = observed;
    NavigationDrivenSettings dynamics;
    dynamics.parkingEnabled = false;
    dynamics.environment.gravity = {};
    dynamics.environment.fluidDensity = 0;
    dynamics.driver.horizon = 1.F / 64;
    dynamics.driver.predictionSteps = 1;
    dynamics.driver.sweeps = 2;
    dynamics.driver.orientationWeight = dynamics.driver.angularVelocityWeight = 0;
    const SixDofMotionModel model;
    const auto before = cursor.progress();
    const auto candidate = driveMovement(cursor, model, dynamics, observed, 1.F / 64);
    require(observed.motion.state.transform == source.motion.state.transform
                && observed.motion.state.linearVelocity == source.motion.state.linearVelocity,
            "external candidate does not mutate its observation");
    std::cout << " routed=1 status=" << static_cast<int>(candidate.status)
              << " accepted=" << candidate.movement.valid << " work=" << candidate.modelSteps
              << '\n';
    if (!candidate.movement.valid) {
        unchanged(before, cursor);
        require(candidate.status == NavigationDrivenStatus::commandRejected
                    || candidate.status == NavigationDrivenStatus::supportRejected,
                "external refusal retains its typed cause");
        return false;
    }
    require(candidate.next.valid()
                && motion_detail::permitsDrivenVelocity(
                    cursor.agent(), {}, {}, candidate.next.motion.state.linearVelocity, 1.F / 64)
                && active.constraint()->permitsSegment(
                    observed.motion.state.transform.translation,
                    candidate.next.motion.state.transform.translation,
                    active.clearanceRadius()),
            "external accepted candidate satisfies native dynamics and retained swept support");
    return true;
}
inline void recastWorld(const std::filesystem::path& file, bool edited) {
    auto mesh = rgn_scene::readObj(file);
    if (edited) {
        for (auto& triangle : mesh.triangles) {
            triangle.a.z += .125F;
            triangle.b.z += .125F;
            triangle.c.z += .125F;
        }
        mesh.bounds.min.z += .125F;
        mesh.bounds.max.z += .125F;
    }
    const TriangleSoup geometry{mesh.triangles};
    NavigationEngine engine;
    GroundBuildSettings build = NavigationGroundSettings{}.buildSettings();
    build.agentRadius = .3F;
    build.maximumGeneratedLinks = 0;
    require(bool(engine.buildGround(geometry, mesh.bounds, build)), "external Ground built");
    NavigationAgentSettings settings;
    settings.body.radius = build.agentRadius;
    settings.body.height = build.agentHeight;
    settings.tracking.maximumPredictionSteps = 0;
    const auto agent = engine.createAgent(settings);
    require(agent.has_value(), "external agent admitted from its public settings");
    std::vector<Vec3> samples;
    for (const auto& triangle : mesh.triangles) {
        const auto center = (triangle.a + triangle.b + triangle.c) / 3.F;
        if (triangle.normal().z > .8F
            && (samples.empty() || distance(samples.back(), center) > 3.F))
            samples.push_back(center);
        if (samples.size() == 6)
            break;
    }
    require(samples.size() >= 2, "external corpus has independently sampled floor anchors");
    std::size_t accepted{}, attempts{};
    for (std::size_t i = 1; i < samples.size(); ++i)
        for (bool reverse : {false, true}) {
            std::cout << "recast_support mesh=" << file.filename().string() << " edited=" << edited
                      << " pair=" << i << " reverse=" << reverse;
            if (recastStep(engine,
                           *agent,
                           settings,
                           reverse ? samples[i] : samples[0],
                           reverse ? samples[0] : samples[i]))
                ++accepted;
            ++attempts;
        }
    require(accepted > 0,
            "each external snapshot exercises at least one accepted driven candidate");
    std::cout << "recast_support_world mesh=" << file.filename().string() << " edited=" << edited
              << " attempts=" << attempts << " accepted=" << accepted << '\n';
}
#endif
inline void recastCorpus(const std::filesystem::path& directory) {
#if defined(RGN_HAS_GROUND)
    for (const auto* name : {"dungeon.obj", "nav_test.obj", "undulating.obj"})
        for (bool edited : {false, true})
            recastWorld(directory / name, edited);
    std::cout << "recast_support_contract worlds=6\n";
#else
    static_cast<void>(directory);
    throw std::runtime_error("Ground capability required for the external support contract");
#endif
}
} // namespace rgn::test::driven_support_contract
