#include <rgn/motion/control/movement_controller.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/test/ground_linear_fixture.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/trajectory/ground_trajectory_constraint.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#if defined(RGN_HAS_GROUND)
    #include <rgn/engine/session/navigation_service.h>
    #include <rgn/motion/actions/navigation_action_system.h>
    #include <rgn/motion/agent/agent_profile.h>
    #include <rgn/navigation/foundation/navigation_action.h>
    #include <rgn/navigation/ground/ground_navigation_provider.h>
    #include <rgn/planning/multi_domain/multi_domain_planner.h>
    #include <rgn/world/geometry/triangle_soup.h>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <ratio>
#include <tuple>
#include <utility>
#include <vector>

namespace {
using namespace rgn;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

void addQuad(NavigationCorridorSnapshot& data,
             float x0,
             float y0,
             float x1,
             float y1,
             float z0 = 0.0F,
             float z1 = 0.0F) {
    const auto vertex = data.vertices.size();
    const auto triangle = data.triangles.size();
    data.vertices.insert(data.vertices.end(),
                         {{x0, y0, z0}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z0}});
    data.triangles.push_back({vertex, vertex + 1, vertex + 2});
    data.triangles.push_back({vertex, vertex + 2, vertex + 3});
    data.cells.push_back({data.cells.size() + 1, vertex, 4, 4, triangle, 2, false});
}

auto corridor() {
    auto data = std::make_shared<NavigationCorridorSnapshot>();
    data->domain = navigation_domains::ground;
    data->source = 1;
    return data;
}

void evidencePoint(std::ostream& output, Vec3 point) {
    output << '[' << point.x << ',' << point.y << ',' << point.z << ']';
}

bool loopCompletionCase(
    float offset, Vec3 translation, float mirror, bool reverse, std::ostream* evidence) {
    bool ok = true;
    auto support = corridor();
    support->bakedAgentRadius = 0.3F;
    support->bakedAgentHeight = 2.0F;
    addQuad(*support,
            translation.x - 8,
            translation.y - 8,
            translation.x + 8,
            translation.y + 8,
            translation.z,
            translation.z);
    Path path;
    path.points = {{{0, 0, 0}}, {{4, 0, 0}}, {{4, 4, 0}}, {{0, 4, 0}}, {{offset, 0, 0}}};
    for (auto& point : path.points) {
        point.position.x *= mirror;
        point.position += translation;
    }
    if (reverse)
        std::reverse(path.points.begin(), path.points.end());
    path.topology = {{0, path.points.size() - 1, support}};
    const auto buildStarted = std::chrono::steady_clock::now();
    const auto plan = MotionPlan::buildGround(path, 0.3F, 1.8F);
    const auto buildMilliseconds =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - buildStarted)
            .count();
    if (!require(plan.status() == MotionPlanStatus::certifiedGround && plan.trajectory(),
                 "loop completion fixture must retain a certified Ground curve"))
        return false;
    for (const bool direct : {false, true}) {
        auto* capture = direct ? nullptr : evidence;
        MovementController controller;
        if (direct) {
            NavigationTrajectorySettings fitting;
            fitting.agentRadius = plan.clearanceRadius();
            auto built = NavigationTrajectory::build(path, *plan.constraint(), fitting);
            if (!require(built.trajectory && controller.setTrajectory(std::move(*built.trajectory)),
                         "direct trajectory must exercise the same ordered completion contract"))
                return false;
        } else if (!controller.setMotionPlan(plan)) {
            return false;
        }
        const auto* trajectory = controller.trajectory();
        const float length = trajectory->length();
        if (capture) {
            *capture << "{\"length\":" << length << ",\"build_ms\":" << buildMilliseconds
                     << ",\"source\":[";
            for (std::size_t index = 0; index < path.points.size(); ++index) {
                if (index != 0)
                    *capture << ',';
                evidencePoint(*capture, path.points[index].position);
            }
            *capture << "],\"corridor\":[";
            for (std::size_t index = 0; index < support->vertices.size(); ++index) {
                if (index != 0)
                    *capture << ',';
                evidencePoint(*capture, support->vertices[index]);
            }
            *capture << ']';
        }
        MovementState state;
        state.position = path.points.front().position;
        for (std::size_t frame = 0; frame < 10; ++frame) {
            const auto initial = controller.update(state, 0.05F);
            if (capture && frame == 0)
                *capture << ",\"initial\":{\"remaining\":" << initial.remainingDistance
                         << ",\"arrived\":" << (initial.reachedPathEnd ? "true" : "false")
                         << "},\"samples\":[";
            ok &=
                require(initial.valid && !initial.reachedPathEnd && initial.remainingDistance > 10,
                        "proximity to the endpoint must not complete an untraversed loop");
        }
        float previousRemaining = length;
        for (std::size_t index = 1; index <= 500; ++index) {
            const float traversed = length * static_cast<float>(index) / 500;
            const auto sample = trajectory->sample(traversed);
            if (!sample)
                return false;
            state.position = sample->position;
            const auto started = std::chrono::steady_clock::now();
            const auto command = controller.update(state, 0.05F);
            const auto milliseconds = std::chrono::duration<double, std::milli>(
                                          std::chrono::steady_clock::now() - started)
                                          .count();
            if (capture) {
                if (index != 1)
                    *capture << ',';
                *capture << "{\"arc\":" << traversed << ",\"position\":";
                evidencePoint(*capture, state.position);
                *capture << ",\"remaining\":" << command.remainingDistance
                         << ",\"arrived\":" << (command.reachedPathEnd ? "true" : "false")
                         << ",\"update_ms\":" << milliseconds << '}';
            }
            ok &= require(command.valid && command.remainingDistance <= previousRemaining + 0.001F,
                          "ordered loop observations must preserve monotone progress");
            if (length - traversed > 0.3F)
                ok &= require(
                    !command.reachedPathEnd
                        && std::abs(command.remainingDistance - (length - traversed)) < 0.1F,
                    "loop progress must follow the observed arc without jumping to its end");
            if (index == 500)
                ok &=
                    require(command.reachedPathEnd && command.remainingDistance == 0,
                            "a fully consumed loop must still complete at its supported endpoint");
            previousRemaining = command.remainingDistance;
        }
        if (capture)
            *capture << "]}\n";
        if (!controller.setMotionPlan(plan))
            return false;
        const auto restarted =
            controller.update(MovementState{path.points.front().position}, 0.05F);
        ok &= require(restarted.valid && !restarted.reachedPathEnd
                          && restarted.remainingDistance > 10,
                      "replacing a completed loop must reset its ordered arrival state");
    }
    return ok;
}

bool loopCompletion(std::ostream* evidence) {
    bool ok = true;
    for (const float offset : {0.0F, 0.1F})
        for (const Vec3 translation : {Vec3{}, Vec3{64, -32, 4}})
            for (const float mirror : {-1.0F, 1.0F})
                for (const bool reverse : {false, true})
                    ok &= loopCompletionCase(
                        offset,
                        translation,
                        mirror,
                        reverse,
                        offset == 0 && translation == Vec3{} && mirror == 1 && !reverse ? evidence
                                                                                        : nullptr);
    return ok;
}

bool fallbackSteering() {
    auto support = corridor();
    support->bakedAgentRadius = 0.3F;
    support->bakedAgentHeight = 2.0F;
    addQuad(*support, 0, 0, 4, 2);
    addQuad(*support, 2, 2, 4, 6);
    Path path;
    path.points = {{{1, 1, 0}}, {{3, 1, 0}}, {{3, 5, 0}}};
    path.topology.push_back({0, 2, support});
    MovementControllerSettings settings;
    settings.lookAheadDistance = 6;
    settings.motionPlan.fitting.maximumSamples = 2;
    const auto plan = MotionPlan::buildGround(path, 0.3F, 1.8F, settings.motionPlan);
    MovementController controller({}, settings);
    if (!require(plan.status() == MotionPlanStatus::fittingFailed && plan.constraint()
                     && !plan.trajectory() && controller.setMotionPlan(plan),
                 "sample exhaustion must preserve a supported discrete fallback"))
        return false;
    MovementState state;
    state.position = {1, 1, 0};
    const auto command = controller.update(state, 0.05F);
    bool ok = require(command.valid
                          && plan.constraint()->permitsSegment(
                              state.position, command.target, plan.clearanceRadius()),
                      "discrete look-ahead must not cut outside an L-shaped corridor");
    MovementController approachingEdge({}, settings);
    ok &= require(approachingEdge.setMotionPlan(plan), "edge overshoot plan");
    static_cast<void>(approachingEdge.update(state, 0.05F));
    MovementState edgeState;
    edgeState.position = {3.99F, 1, 0};
    edgeState.velocity = {3, 0, 0};
    const auto edgeCommand = approachingEdge.update(edgeState, 0.05F);
    ok &= require(!edgeCommand.valid
                      || plan.constraint()->permitsSegment(
                          edgeState.position,
                          edgeState.position + edgeCommand.desiredVelocity * 0.05F,
                          plan.clearanceRadius()),
                  "a visible target cannot certify an accelerated step outside support");
    state.position = {1, 1, 1};
    ok &= require(!controller.update(state, 0.05F).valid,
                  "discrete fallback must reject observed positions on a different floor");
    for (const Vec3 position : {Vec3{1.5F, 1, 0}, Vec3{2.5F, 1, 0}, Vec3{3, 3, 0}}) {
        state.position = position;
        const auto next = controller.update(state, 0.05F);
        ok &= require(
            next.valid
                && plan.constraint()->permitsSegment(position, next.target, plan.clearanceRadius()),
            "fallback targets must stay visible while progressing around the corner");
    }
    NavigationPathFollower bounded({0.2F, 6, 1, 1, 1});
    state.position = {1, 1, 0};
    ok &= require(
        bounded.setPath(path)
            && !bounded
                    .follow(state.position, {}, 0.05F, plan.constraint(), plan.clearanceRadius(), 0)
                    .valid,
        "an exhausted shortcut repair budget must fail without unchecked steering");
    auto insetSettings = settings.motionPlan;
    insetSettings.fitting.agentRadius = 0.1F;
    const auto inset = MotionPlan::buildGround(path, 0.3F, 1.8F, insetSettings);
    MovementController insetController({}, settings);
    state.position = {0.05F, 1, 0};
    ok &= require(inset.status() == MotionPlanStatus::fittingFailed
                      && insetController.setMotionPlan(inset)
                      && !insetController.update(state, 0.05F).valid,
                  "fallback support must honor the requested extra Ground inset");
    const auto* source = controller.path().points.data();
    const auto incompatible = MotionPlan::buildGround(path, 0.4F, 1.8F);
    ok &= require(incompatible.status() == MotionPlanStatus::incompatibleBody
                      && !controller.setMotionPlan(incompatible)
                      && controller.path().points.data() == source,
                  "a known incompatible body must not silently execute as an uncertified fallback");
    path.topology.front().lastPathPoint = path.points.size();
    const auto corrupt = MotionPlan::buildGround(path, 0.3F, 1.8F);
    ok &= require(corrupt.status() == MotionPlanStatus::invalidCorridor
                      && !controller.setMotionPlan(corrupt)
                      && controller.path().points.data() == source,
                  "a known malformed corridor must not replace the executable plan");
    return ok;
}

void captureComfort(std::ostream* output,
                    float scale,
                    bool reverse,
                    bool corner,
                    bool boundary,
                    const NavigationCorridorSnapshot& mesh,
                    const NavigationTrajectory& curve,
                    double milliseconds) {
    if (!output)
        return;
    *output << "{\"corner\":" << (corner ? "true" : "false")
            << ",\"boundary\":" << (boundary ? "true" : "false") << ",\"scale\":" << scale
            << ",\"reverse\":" << (reverse ? "true" : "false") << ",\"build_ms\":" << milliseconds
            << ",\"length\":" << curve.length() << ",\"triangles\":[";
    for (std::size_t triangle = 0; triangle < mesh.triangles.size(); ++triangle) {
        if (triangle)
            *output << ',';
        *output << '[';
        for (std::size_t vertex = 0; vertex < 3; ++vertex) {
            if (vertex)
                *output << ',';
            evidencePoint(*output, mesh.vertices[mesh.triangles[triangle][vertex]]);
        }
        *output << ']';
    }
    *output << "],\"samples\":[";
    for (int sample = 0; sample <= 256; ++sample) {
        if (sample)
            *output << ',';
        evidencePoint(*output, curve.sampleNormalized(static_cast<float>(sample) / 256)->position);
    }
    *output << "]}\n";
}

bool lateralComfortRoom(std::ostream* evidence) {
    bool ok = true;
    for (const float scale : {0.1F, 1.F, 10.F}) {
        auto support = corridor();
        addQuad(*support, 0, 0, 6 * scale, 4 * scale);
        GroundTrajectoryConstraint constraint(support, .05F * scale, 2);
        ok &= require(
            std::abs(constraint.preferredRoom({3 * scale, 2 * scale, 0}, 0, 3 * scale) - 2 * scale)
                < 1.e-5F * scale,
            "Ground soft lateral room must not be capped by vertical support tolerance");
        ok &= require(std::abs(constraint.preferredRoom({3 * scale, .2F * scale, 0}, 0, 3 * scale)
                               - .2F * scale)
                          < 1.e-5F * scale,
                      "Ground soft room must measure the actual outer boundary");
        ok &= require(constraint.preferredRoom({3 * scale, 2 * scale, scale}, 0, scale) == 0,
                      "off-support points cannot claim lateral room");
        ok &=
            require(constraint.preferredRoom({3 * scale, 2 * scale, 0}, 0, scale) == scale
                        && constraint.preferredRoom({3 * scale, 2 * scale, 0}, 0, -scale) == 0
                        && constraint.preferredRoom({3 * scale, 2 * scale, 0}, -scale, scale) == 0
                        && constraint.preferredRoom(
                               {3 * scale, 2 * scale, 0}, 0, std::numeric_limits<float>::infinity())
                               == 0,
                    "lateral preferences must respect horizons and invalid inputs");
        ok &= require(!constraint.permitsSegment(
                          {3 * scale, 2 * scale, 0}, {3 * scale, 2 * scale, 0}, .1F * scale),
                      "lateral preference must not relax the hard vertical certificate");
        auto bend = corridor();
        addQuad(*bend, 0, 0, 2 * scale, 2 * scale);
        addQuad(*bend, 2 * scale, 0, 4 * scale, 2 * scale);
        addQuad(*bend, 2 * scale, 2 * scale, 4 * scale, 6 * scale);
        GroundTrajectoryConstraint turn(bend, .05F * scale, 6);
        for (const bool corner : {false, true}) {
            const TrajectoryConstraint& active = corner ? turn : constraint;
            for (const bool reverse : {false, true}) {
                Path path;
                path.points = {{{scale, .2F * scale, 0}}, {{5 * scale, .2F * scale, 0}}};
                if (corner)
                    path.points = {{Vec3{1, 1, 0} * scale},
                                   {Vec3{2.01F, 1.99F, 0} * scale},
                                   {Vec3{3, 5, 0} * scale}};
                if (reverse)
                    std::reverse(path.points.begin(), path.points.end());
                NavigationTrajectorySettings fitting;
                fitting.maximumCurveDeviation = .01F * scale;
                fitting.maximumChordLength = .1F * scale;
                SmoothingSettings smoothing;
                smoothing.mode = SmoothingMode::comfort;
                smoothing.maximumKnotOffset = 1.5F * scale;
                smoothing.preferredClearance = scale;
                smoothing.clearanceWeight = 20;
                const auto started = std::chrono::steady_clock::now();
                const auto curve = NavigationTrajectory::build(path, active, fitting, smoothing);
                const double milliseconds = std::chrono::duration<double, std::milli>(
                                                std::chrono::steady_clock::now() - started)
                                                .count();
                ok &= require(
                    curve
                        && (corner
                            || curve.trajectory->sampleNormalized(.5F)->position.y > .5F * scale),
                    "comfort must leave the wall when lateral space is available");
                if (curve) {
                    captureComfort(evidence,
                                   scale,
                                   reverse,
                                   corner,
                                   false,
                                   *(corner ? bend : support),
                                   *curve.trajectory,
                                   milliseconds);
                    float cornerDistance = std::numeric_limits<float>::max();
                    for (int sample = 0; sample <= 256; ++sample) {
                        const auto point =
                            curve.trajectory->sampleNormalized(static_cast<float>(sample) / 256)
                                ->position;
                        cornerDistance =
                            std::min(cornerDistance, distance(point, Vec3{2, 2, 0} * scale));
                        ok &= require(active.contains(point),
                                      "centered Ground curve must stay supported");
                    }
                    ok &= require(!corner || cornerDistance > .25F * scale,
                                  "comfort must give an inside corner lateral room");
                    ok &= require(distance(curve.trajectory->sampleNormalized(0)->position,
                                           path.points.front().position)
                                          < 1.e-5F * scale
                                      && distance(curve.trajectory->sampleNormalized(1)->position,
                                                  path.points.back().position)
                                             < 1.e-5F * scale,
                                  "comfort must preserve authored endpoints");
                }
            }
        }
    }
    return ok;
}

bool boundaryComfort(std::ostream* evidence) {
    bool ok = true;
    for (const float scale : {.1F, 1.F, 10.F}) {
        auto support = corridor();
        addQuad(*support, 0, 0, 6 * scale, 4 * scale);
        GroundTrajectoryConstraint constraint(support, .05F * scale, 2);
        for (const bool reverse : {false, true}) {
            Path path;
            path.points = {{Vec3{1, 0, 0} * scale}, {Vec3{5, 0, 0} * scale}};
            if (reverse)
                std::reverse(path.points.begin(), path.points.end());
            NavigationTrajectorySettings fitting;
            fitting.maximumCurveDeviation = .01F * scale;
            fitting.maximumChordLength = .1F * scale;
            SmoothingSettings smoothing;
            smoothing.mode = SmoothingMode::comfort;
            smoothing.maximumKnotOffset = 1.5F * scale;
            smoothing.preferredClearance = scale;
            smoothing.clearanceWeight = 20;
            const auto started = std::chrono::steady_clock::now();
            const auto curve = NavigationTrajectory::build(path, constraint, fitting, smoothing);
            const double milliseconds = std::chrono::duration<double, std::milli>(
                                            std::chrono::steady_clock::now() - started)
                                            .count();
            if (!require(static_cast<bool>(curve),
                         "boundary comfort must retain a certified route"))
                return false;
            ok &= require(curve.trajectory->sampleNormalized(.5F)->position.y > .5F * scale,
                          "a boundary endpoint must not freeze the complete comfort curve");
            captureComfort(
                evidence, scale, reverse, false, true, *support, *curve.trajectory, milliseconds);
            ok &= require(
                curve.trajectory->sourcePath().points.size() == path.points.size()
                    && distance(curve.trajectory->sampleNormalized(0)->position,
                                path.points.front().position)
                           < 1.e-5F * scale
                    && distance(curve.trajectory->sampleNormalized(1)->position,
                                path.points.back().position)
                           < 1.e-5F * scale,
                "private boundary runs must preserve source knots and exact endpoint positions");
            auto inset = fitting;
            inset.agentRadius = .01F * scale;
            ok &= require(!NavigationTrajectory::build(path, constraint, inset, smoothing),
                          "boundary runs must never waive body clearance at an endpoint");
            Vec3 previousTangent = curve.trajectory->sampleNormalized(0)->tangent;
            for (int i = 0; i <= 2048; ++i) {
                const auto sample =
                    curve.trajectory->sampleNormalized(static_cast<float>(i) / 2048);
                ok &= require(constraint.contains(sample->position),
                              "boundary curve must remain supported");
                ok &= require(dot(previousTangent, sample->tangent) > .99F,
                              "leaving a boundary must preserve continuous tangent direction");
                previousTangent = sample->tangent;
            }
        }
    }
    return ok;
}



bool capturedLinearProgress() {
    const auto path = test::capturedGroundLinearPath();
    NavigationAgentSettings owner;
    owner.body.radius = 0;
    owner.body.height = 2;
    owner.tracking.motionPlan.smoothing.mode = SmoothingMode::linear;
    const auto plan = MotionPlan::buildGround(path, 0, 2, owner.tracking.motionPlan);
    if (!require(plan.status() == MotionPlanStatus::discrete && plan.constraint(),
                 "captured linear corridor must retain its complete support"))
        return false;
    for (std::size_t i = 1; i < path.points.size(); ++i)
        if (!require(plan.constraint()->permitsSegment(path.points[i - 1].position,
                                                       path.points[i].position, plan.clearanceRadius()),
                     "every captured source chord must be supported before testing tracking"))
            return false;
    MovementController controller(owner.profile(), owner.tracking);
    if (!require(controller.setMotionPlan(plan), "captured linear plan admission"))
        return false;
    MovementState state;
    state.position = path.points.front().position;
    constexpr float dt = .03125F;
    constexpr std::size_t maximumFrames = 16384;
    for (std::size_t frame = 0; frame < maximumFrames; ++frame) {
        const auto command = controller.update(state, dt);
        if (!require(command.valid, "captured linear movement remains certified"))
            return false;
        if (command.reachedPathEnd) {
            std::cout << "captured_linear_steps=" << frame << '\n';
            return true;
        }
        const auto next = state.position + command.desiredVelocity * dt;
        if (!require(plan.constraint()->permitsSegment(state.position, next, plan.clearanceRadius()),
                     "linear progress must never waive retained swept support"))
            return false;
        state.position = next;
        state.velocity = command.desiredVelocity;
        state.acceleration = command.desiredAcceleration;
        state.forward = command.desiredForward;
        state.up = command.desiredUp;
    }
    return require(false, "supported linear route must arrive within its retained fixture budget");
}

bool adjacentSnapshotConnectors() {
    bool ok = true;
    std::size_t variants{};
    for (const float scale : {0.125F, 1.0F, 16.0F})
        for (const bool rotated : {false, true})
            for (const bool reverse : {false, true})
                for (const bool linear : {false, true}) {
                    const auto map = [&](Vec3 point) {
                        point = point * scale;
                        return rotated ? Vec3{-point.y - 32, point.x - 16, point.z + 4}
                                       : point;
                    };
                    const auto surface = [&](bool left, bool gap) {
                        auto data = corridor();
                        data->source = left ? 1 : 2;
                        data->bakedAgentRadius = .3F * scale;
                        data->bakedAgentHeight = 2 * scale;
                        addQuad(*data, left ? 0 : (gap ? 4.05F : 3.75F), 0,
                                left ? (gap ? 3.95F : 4.25F) : 8, 4);
                        for (auto& vertex : data->vertices)
                            vertex = map(vertex);
                        return data;
                    };
                    const auto path = [&](bool gap) {
                        Path value;
                        value.points = {{{1, 2, 0}}, {{3.9F, 2, 0}},
                                        {{4.1F, 2, 0}}, {{7, 2, 0}}};
                        for (auto& point : value.points)
                            point.position = map(point.position);
                        if (reverse)
                            std::reverse(value.points.begin(), value.points.end());
                        value.topology = {{0, 1, surface(!reverse, gap)},
                                          {2, 3, surface(reverse, gap)}};
                        return value;
                    };
                    MotionPlanSettings settings;
                    settings.smoothing.mode = linear ? SmoothingMode::linear
                                                     : SmoothingMode::cubicHermite;
                    settings.fitting.maximumCurveDeviation = .01F * scale;
                    settings.fitting.maximumChordLength = .25F * scale;
                    const auto source = path(false);
                    const auto direct = MotionPlan::buildGround(source, .3F * scale,
                                                                1.8F * scale, settings);
                    const auto accepted = linear ? MotionPlanStatus::discrete
                                                 : MotionPlanStatus::certifiedGround;
                    ok &= require(direct.status() == accepted && direct.constraint()
                                      && direct.constraint()->permitsSegment(
                                          source.points[1].position, source.points[2].position,
                                          settings.fitting.agentRadius),
                                  "adjacent point indices require a certified union connector");
                    MultiDomainPathResult route;
                    route.query = {PathStatus::success, source, {}};
                    route.segments = {{1, navigation_domains::ground, 0, 3}};
                    const auto composed = MotionPlan::buildRoute(route, .3F * scale,
                                                                 1.8F * scale, settings);
                    ok &= require(composed.status() == accepted && composed.segmentCount() == 1
                                      && composed.path().points.size() == source.points.size()
                                      && composed.path().points[1].position == source.points[1].position
                                      && composed.path().points[2].position == source.points[2].position,
                                  "composition must retain both connector endpoints in one plan");
                    route.query.path = path(true);
                    const auto missing = MotionPlan::buildGround(route.query.path, .3F * scale,
                                                                 1.8F * scale, settings);
                    ok &= require(missing.status() == MotionPlanStatus::invalidCorridor
                                      && MotionPlan::buildRoute(route, .3F * scale,
                                                                1.8F * scale, settings).segmentCount() == 0,
                                  "a real gap must never fall back to independent leaves");
                    route.query.path = source;
                    route.query.path.topology[1].firstPathPoint = 3;
                    ok &= require(MotionPlan::buildGround(route.query.path, .3F * scale,
                                                          1.8F * scale, settings).status()
                                      == MotionPlanStatus::invalidCorridor,
                                  "an uncovered intermediate waypoint remains invalid");
                    ok &= require(MotionPlan::buildGround(source, .4F * scale, 1.8F * scale,
                                                          settings).status()
                                      == MotionPlanStatus::incompatibleBody,
                                  "a connector certificate never enlarges the baked body");
                    auto exhausted = settings;
                    exhausted.maximumCorridorTriangles = 3;
                    ok &= require(MotionPlan::buildRoute(
                                      MultiDomainPathResult{{PathStatus::success, source, {}},
                                                            {{1, navigation_domains::ground, 0, 3}},
                                                            {}, 0},
                                      .3F * scale, 1.8F * scale, exhausted).segmentCount() == 0,
                                  "union quota refusal must not publish disconnected leaves");
                    ++variants;
                }
    std::cout << "adjacent_snapshot_variants=" << variants << '\n';
    return ok;
}

bool independentViewEdgeIncidence() {
    struct Facet {
        std::size_t view;
        std::array<Vec3, 3> vertices;
    };
    // Exact native detail fans captured from independent selected Recast snapshots.
    const std::vector<std::vector<Facet>> fans{{{5,
                                                 {Vec3{5058.146F, 5058.11133F, -1.05478024F},
                                                  Vec3{5059.70605F, 5058.05176F, -0.654779911F},
                                                  Vec3{5058.76318F, 5061.35156F, -2.65478015F}}},
                                                {5,
                                                 {Vec3{5058.146F, 5058.11133F, -1.05478024F},
                                                  Vec3{5060.30566F, 5055.65137F, 0.745220184F},
                                                  Vec3{5059.70605F, 5058.05176F, -0.654779911F}}},
                                                {4,
                                                 {Vec3{5058.146F, 5058.11133F, -1.05478024F},
                                                  Vec3{5060.30615F, 5055.65137F, 0.745220184F},
                                                  Vec3{5059.70605F, 5058.05176F, -0.654779911F}}}},
                                               {{3,
                                                 {Vec3{5061.02588F, 5008.37158F, -0.454780102F},
                                                  Vec3{5062.10596F, 5007.05176F, -0.0547800064F},
                                                  Vec3{5062.10596F, 5008.25146F, -0.0547800064F}}},
                                                {2,
                                                 {Vec3{5061.05566F, 5005.85156F, 0.545219898F},
                                                  Vec3{5062.10596F, 5007.05176F, -0.0547800064F},
                                                  Vec3{5062.10596F, 5008.25146F, -0.0547800064F}}}},
                                               {{4,
                                                 {Vec3{5021.30566F, 5066.75146F, 2.14522028F},
                                                  Vec3{5024.60596F, 5068.85156F, 0.14522028F},
                                                  Vec3{5021.30566F, 5067.65137F, 1.34522009F}}},
                                                {3,
                                                 {Vec3{5021.30566F, 5067.65137F, 1.34522009F},
                                                  Vec3{5025.20557F, 5067.35156F, 0.145219803F},
                                                  Vec3{5024.60596F, 5068.85156F, 0.14522028F}}},
                                                {4,
                                                 {Vec3{5021.30566F, 5067.65137F, 1.34522009F},
                                                  Vec3{5024.60596F, 5068.85156F, 0.14522028F},
                                                  Vec3{5022.20605F, 5068.45166F, 0.945219994F}}}}};
    bool ok = true;
    std::size_t variants{};
    for (const auto& fan : fans)
        for (const float scale : {.5F, 1.0F, 2.0F})
            for (int turn = 0; turn < 4; ++turn)
                for (const bool reverse : {false, true})
                    for (const bool local : {false, true}) {
                        const auto transform = [&](Vec3 p) {
                            if (local)
                                p -= Vec3{5000, 5000, 0};
                            for (int i = 0; i < turn; ++i)
                                p = {-p.y, p.x, p.z};
                            return p * scale;
                        };
                        std::map<std::size_t, std::shared_ptr<NavigationCorridorSnapshot>>
                            snapshots;
                        auto collapsed = corridor();
                        const auto append = [&](NavigationCorridorSnapshot& data,
                                                const Facet& facet) {
                            const auto firstVertex = data.vertices.size();
                            const auto firstTriangle = data.triangles.size();
                            for (const auto p : facet.vertices)
                                data.vertices.push_back(transform(p));
                            data.triangles.push_back(
                                {firstVertex, firstVertex + 1, firstVertex + 2});
                            data.cells.push_back({data.cells.size() + 1,
                                                  firstVertex,
                                                  3,
                                                  3,
                                                  firstTriangle,
                                                  1,
                                                  false});
                        };
                        for (const auto& facet : fan) {
                            auto& snapshot = snapshots[facet.view];
                            if (!snapshot) {
                                snapshot = corridor();
                                snapshot->source = facet.view + 1;
                            }
                            append(*snapshot, facet);
                            append(*collapsed, facet);
                        }
                        std::vector<NavigationCorridorView> views;
                        for (const auto& [id, snapshot] : snapshots) {
                            static_cast<void>(id);
                            views.emplace_back(snapshot);
                            ok &= require(
                                GroundTrajectoryConstraint(snapshot, .1F * scale, fan.size())
                                    .valid(),
                                "each native selected view is independently manifold");
                        }
                        if (reverse)
                            std::reverse(views.begin(), views.end());
                        GroundTrajectoryConstraint joined(views, .1F * scale, fan.size());
                        ok &= require(
                            joined.valid(),
                            "independent selected views must retain their own edge incidence");
                        for (const auto& facet : fan) {
                            const auto a = transform(facet.vertices[0]);
                            const auto b = transform(facet.vertices[1]);
                            const auto c = transform(facet.vertices[2]);
                            const auto first = a * .5F + b * .25F + c * .25F;
                            const auto last = a * .25F + b * .5F + c * .25F;
                            ok &= require(joined.permitsSegment(first, last, 0),
                                          "independent union must preserve each selected face's "
                                          "supported interior");
                        }
                        ok &= require(
                            !GroundTrajectoryConstraint(collapsed, .1F * scale, fan.size()).valid(),
                            "a non-manifold input view must remain refused, even when unions are "
                            "supported");
                        auto masked = views;
                        masked.emplace_back(collapsed);
                        ok &= require(
                            !GroundTrajectoryConstraint(masked, .1F * scale, 2 * fan.size()).valid(),
                            "valid overlapping views must never hide a malformed selected input");
                        ok &= require(
                            !GroundTrajectoryConstraint(views, .1F * scale, fan.size() - 1).valid(),
                            "all input faces still consume the shared triangle quota");
                        ++variants;
                    }
    std::cout << "independent_view_incidence_variants=" << variants << '\n';
    return ok;
}

bool multiSnapshotUnion() {
    auto left = corridor();
    auto right = corridor();
    right->source = 2;
    addQuad(*left, 0, 0, 4, 4);
    addQuad(*right, 4, 0, 8, 4);
    std::vector<NavigationCorridorView> views{{left}, {right}};
    GroundTrajectoryConstraint joined(views, 0.1F, 4);
    bool ok = require(joined.valid() && joined.permitsSegment({1, 1, 0}, {7, 1, 0}, 0.02F),
                      "a shared exact edge must permit a chord across selected snapshots");
    ok &= require(std::abs(joined.preferredRoom({4, 2, 0}, .02F, 4) - 1.98F) < 1.e-5F,
                  "soft room must ignore an internal tile seam and subtract extra body clearance");
    ok &= require(!GroundTrajectoryConstraint(views, 0.1F, 3).valid(),
                  "the triangle budget must bound the complete union, not each snapshot");
    auto repeated = std::make_shared<NavigationCorridorSnapshot>(*left);
    auto overlap = corridor();
    overlap->source = 2;
    addQuad(*overlap, 3, 0, 8, 4);
    views = {{left}, {overlap}};
    GroundTrajectoryConstraint bands(views, 0.1F, 4);
    ok &= require(bands.valid() && bands.permitsSegment({1, 2, 0}, {7, 2, 0}, 0.02F)
                      && !bands.permitsSegment({1, 0.01F, 0}, {7, 0.01F, 0}, 0.02F),
                  "overlapping tile bands must remove internal walls but retain outer clearance");
    auto narrow = corridor();
    addQuad(*narrow, 3, 1, 8, 3);
    for (const bool reverse : {false, true}) {
        views = reverse ? std::vector<NavigationCorridorView>{{narrow}, {left}}
                        : std::vector<NavigationCorridorView>{{left}, {narrow}};
        GroundTrajectoryConstraint partial(views, 0.1F, 4);
        ok &= require(partial.valid() && partial.permitsSegment({1, 2, 0}, {7, 2, 0}, 0.02F)
                          && !partial.permitsSegment({3.9F, 1.01F, 0}, {4.1F, 1.01F, 0}, 0.02F)
                          && !partial.permitsSegment({3.9F, 2.99F, 0}, {4.1F, 2.99F, 0}, 0.02F),
                      "partial overlap must remove only covered edge intervals, in either order");
    }
    auto lower = corridor();
    auto upper = corridor();
    lower->source = 2;
    upper->source = 3;
    addQuad(*lower, 4, 0, 8, 2);
    addQuad(*upper, 4, 2, 8, 4);
    views = {{left}, {lower}, {upper}};
    GroundTrajectoryConstraint tee(views, 0.1F, 6);
    ok &= require(tee.valid() && tee.permitsSegment({1, 1, 0}, {7, 1, 0}, 0.02F)
                      && tee.permitsSegment({1, 3, 0}, {7, 3, 0}, 0.02F),
                  "positive-length T-junction edges from different snapshots must be connected");
    auto corner = corridor();
    addQuad(*corner, 4, 4, 8, 8);
    views = {{left}, {corner}};
    ok &=
        require(!GroundTrajectoryConstraint(views, 0.1F, 4).permitsSegment({1, 1, 0}, {7, 7, 0}, 0),
                "corner-only contact is not a traversable cross-snapshot aperture");
    views = {{left}, {right}};
    repeated->source = 3;
    // Cyclic vertex order is the same triangle, not a distinct wall.
    repeated->triangles = {{1, 2, 0}, {2, 3, 0}};
    views.push_back({repeated});
    GroundTrajectoryConstraint overlapping(views, 0.1F, 6);
    ok &= require(overlapping.valid() && overlapping.permitsSegment({1, 1, 0}, {7, 1, 0}, 0.02F)
                      && !GroundTrajectoryConstraint(views, 0.1F, 4).valid(),
                  "overlap between snapshots must deduplicate without bypassing the input budget");
    auto malformed = corridor();
    addQuad(*malformed, 0, 0, 4, 4);
    addQuad(*malformed, 0, 0, 4, 4);
    views = {{malformed}, {right}};
    ok &= require(!GroundTrajectoryConstraint(views, 0.1F, 6).valid(),
                  "a malformed source must not be repaired by cross-snapshot deduplication");
    auto gap = corridor();
    addQuad(*gap, 4.001F, 0, 8, 4);
    views = {{left}, {gap}};
    ok &=
        require(!GroundTrajectoryConstraint(views, 0.1F, 4).permitsSegment({1, 1, 0}, {7, 1, 0}, 0),
                "a sub-sample gap between snapshots must never be bridged by an epsilon");
    auto floor = corridor();
    addQuad(*floor, 4, 0, 8, 4, 0.05F, 0.05F);
    views = {{left}, {floor}};
    ok &= require(
        !GroundTrajectoryConstraint(views, 0.1F, 4).permitsSegment({1, 1, 0}, {7, 1, 0.05F}, 0),
        "overlapping height bands must not connect different floors");
    auto coarse = std::make_shared<NavigationCorridorSnapshot>(*left);
    coarse->bakedVerticalResolution = 0.5F;
    views = {{coarse}, {right}};
    ok &= require(!GroundTrajectoryConstraint(views, 0.1F, 4).contains({7, 1, 0.2F}),
                  "a coarse source must not enlarge the raster tolerance of a precise source");
    views.clear();
    for (int index = 0; index < 10; ++index) {
        auto patch = corridor();
        addQuad(*patch, 0, static_cast<float>(index * 6), 4, static_cast<float>(index * 6 + 4));
        views.push_back({std::move(patch)});
    }
    ok &= require(!GroundTrajectoryConstraint(views, 0.1F, 20).valid()
                      && GroundTrajectoryConstraint(views, 0.1F, 200).valid(),
                  "pathological candidate-pair work must stop at the preprocessing budget");
    return ok;
}

bool sameSourcePoints(const Path& left, const Path& right) {
    const auto fields = [](const PathPoint& point) {
        return std::tie(point.position,
                        point.volume,
                        point.voxel,
                        point.direction,
                        point.facingDirection,
                        point.clearance,
                        point.curvature,
                        point.recommendedSpeed,
                        point.referenceFrame);
    };
    return std::ranges::equal(left.points, right.points, {}, fields, fields);
}

bool certifiedSamples(const MotionPlan& plan, const Path& source, bool requireTurn) {
    if (!require(plan.trajectory() && plan.constraint(), "certified plan needs curve and oracle"))
        return false;
    bool ok = require(sameSourcePoints(plan.path(), source), "fitting must preserve source points");
    const auto& curve = *plan.trajectory();
    auto previous = curve.sampleNormalized(0);
    if (!require(previous && previous->position == source.points.front().position,
                 "curve must preserve the exact start"))
        return false;
    float maximumCurvature{};
    float minimumTangentDot = 1;
    for (int index = 1; index <= 2000; ++index) {
        const auto sample = curve.sampleNormalized(static_cast<float>(index) / 2000);
        if (!require(sample && sample->valid(), "curve samples must be finite and regular"))
            return false;
        ok &= require(
            plan.constraint()->contains(sample->position)
                && plan.constraint()->permitsSegment(previous->position, sample->position, 0),
            "sampled turn and its chords must stay inside the selected corridor");
        maximumCurvature = std::max(maximumCurvature, sample->curvature);
        minimumTangentDot = std::min(minimumTangentDot, dot(previous->tangent, sample->tangent));
        ok &= require(
            dot(sample->tangent, source.points.back().position - source.points.front().position)
                > 0,
            "the turn must not introduce a loop or reverse progress");
        previous = sample;
    }
    ok &= require(previous->position == source.points.back().position,
                  "curve must preserve the exact destination");
    ok &= require(minimumTangentDot > 0.98F, "ordinary spans must not break tangent continuity");
    ok &= require(!requireTurn || maximumCurvature > 0.001F,
                  "the regression must exercise a curved turn");
    std::cout << "turn samples=2001 max_curvature=" << maximumCurvature
              << " min_tangent_dot=" << minimumTangentDot << '\n';
    return ok;
}

bool convexBoundaryTurn() {
    auto support = corridor();
    support->bakedAgentRadius = 0.2F;
    support->bakedAgentHeight = 1.8F;
    addQuad(*support, 0, 0, 2, 2);
    Path source;
    source.points = {{{1, 0.25F, 0}}, {{0, 0, 0}}, {{0.25F, 1, 0}}};
    source.topology.push_back({0, 2, support});
    const auto plan = MotionPlan::buildGround(source, 0.2F, 1.8F);
    bool ok = require(plan.status() == MotionPlanStatus::certifiedGround,
                      "convex boundary must try the supported side of the bisector");
    if (plan.trajectory())
        ok &= certifiedSamples(plan, source, false);
    MotionPlanSettings impossible;
    impossible.fitting.agentRadius = 0.3F;
    const auto refused = MotionPlan::buildGround(source, 0.2F, 1.8F, impossible);
    ok &= require(refused.status() == MotionPlanStatus::fittingFailed && !refused.trajectory()
                      && refused.fittingStatus()
                             == NavigationTrajectoryBuildStatus::noCollisionFreeCurve
                      && sameSourcePoints(refused.path(), source),
                  "an impossible endpoint inset must keep an explicit unmodified fallback");
    return ok;
}

#if defined(RGN_HAS_GROUND)
bool previewGroundTurn(float halfWidth, Vec3 translation, bool mirror, bool reverse) {
    // halfWidth=2, untranslated/unmirrored/forward is the exact Minecraft preview fixture.
    const auto transform = [&](Vec3 p) {
        if (mirror)
            p.x = -p.x;
        return p + translation;
    };
    TriangleSoup floor;
    const auto quad = [&](float x0, float y0, float x1, float y1) {
        Vec3 a = transform({x0, y0, 0});
        Vec3 b = transform({x1, y0, 0});
        Vec3 c = transform({x1, y1, 0});
        Vec3 d = transform({x0, y1, 0});
        floor.add(mirror ? Triangle{a, d, c} : Triangle{a, c, d});
        floor.add(mirror ? Triangle{a, c, b} : Triangle{a, b, c});
    };
    quad(-4, -halfWidth, halfWidth, halfWidth);
    quad(-halfWidth, halfWidth, halfWidth, 8);
    GroundBuildSettings settings;
    settings.cellSize = 0.25F;
    settings.cellHeight = 0.1F;
    settings.agentHeight = 1.8F;
    settings.agentRadius = 0.2F;
    settings.maximumClimb = 0.25F;
    settings.maximumJumpRise = 1.25F;
    settings.maximumJumpDistance = 3;
    settings.maximumFallDistance = 2;
    settings.minimumRegionSize = 0;
    settings.mergedRegionSize = 0;
    settings.maximumGeneratedLinks = 0;
    GroundNavigationProvider provider;
    const Vec3 lower = transform({mirror ? halfWidth : -4, -halfWidth, -1});
    const Vec3 upper = transform({mirror ? -4 : halfWidth, 8, 3});
    if (!require(static_cast<bool>(provider.build(floor, {lower, upper}, settings)),
                 "preview L must build"))
        return false;
    Vec3 start = transform({-3, 0, 0});
    Vec3 goal = transform({0, 7, 0});
    if (reverse)
        std::swap(start, goal);
    const auto query = provider.findPath(start, goal);
    if (!require(query && query.path.topology.size() == 1 && query.path.discontinuities.empty(),
                 "preview L must find one continuous selected corridor with no links"))
        return false;
    const auto plan =
        MotionPlan::buildGround(query.path, settings.agentRadius, settings.agentHeight);
    if (!require(plan.status() == MotionPlanStatus::certifiedGround && plan.trajectory(),
                 "preview L must certify its realizable continuous turn")) {
        std::cerr << "halfWidth=" << halfWidth << " mirror=" << mirror << " reverse=" << reverse
                  << " translation=" << translation.x << ',' << translation.y << ','
                  << translation.z << " fitting=" << static_cast<int>(*plan.fittingStatus())
                  << '\n';
        return false;
    }
    bool ok = certifiedSamples(plan, query.path, true);
    MotionPlanSettings limited;
    limited.fitting.maximumSamples = 2;
    const auto exhausted =
        MotionPlan::buildGround(query.path, settings.agentRadius, settings.agentHeight, limited);
    ok &= require(exhausted.status() == MotionPlanStatus::fittingFailed && !exhausted.trajectory()
                      && exhausted.fittingStatus()
                             == NavigationTrajectoryBuildStatus::sampleBudgetExceeded
                      && sameSourcePoints(exhausted.path(), query.path)
                      && exhausted.path().topology.front().geometry.snapshot
                             == query.path.topology.front().geometry.snapshot,
                  "exhausted fitting must retain the exact discrete route and corridor");
    return ok;
}

class PrematureSuccess final : public INavigationActionHandler {
public:
    bool begin(const NavigationActionContext&) noexcept override {
        return true;
    }
    NavigationActionStatus update(const NavigationActionContext&, float) noexcept override {
        return NavigationActionStatus::succeeded;
    }
    void cancel(const NavigationActionContext&) noexcept override {}
};

bool validatesLanding(bool misplaced) {
    auto left = std::make_shared<GroundNavigationProvider>();
    auto right = std::make_shared<GroundNavigationProvider>();
    TriangleSoup geometry(
        {{{-12, -6, 0}, {16, 6, 0}, {-12, 6, 0}}, {{-12, -6, 0}, {16, -6, 0}, {16, 6, 0}}});
    // Each platform exceeds the production minimum-region filter; the gap remains unwalkable.
    if (!left->build(geometry, {{-12, -6, -1}, {0, 6, 2}})
        || !right->build(geometry, {{4, -6, -1}, {16, 6, 2}}))
        return false;
    NavigationService service;
    const auto from = service.registerProvider(left);
    const auto to = service.registerProvider(right);
    if (!from || !to)
        return false;
    const auto action = NavAction::fromName("test.premature-landing");
    NavDomainTransition transition;
    transition.fromProvider = *from;
    transition.toProvider = *to;
    transition.entry = {-1, 0, 0};
    transition.exit = {5, 0, 0};
    transition.action = action;
    if (!service.addTransition(transition)
        || !service.registerActionHandler(action,
                                          {[] { return std::make_unique<PrematureSuccess>(); }, 1}))
        return false;
    NavigationAgentProfile profile;
    profile.actions = {action};
    const auto agent = service.registerAgent(profile);
    if (!agent || !service.navigate(*agent, {-3, 0, 0}, {7, 0, 0}))
        return false;
    MovementState observed;
    observed.position = transition.entry;
    const auto started = service.update(*agent, observed, 0.1F);
    if (started.state != NavigationServiceState::executingTransition) {
        std::cerr << "landing fixture did not start action: " << static_cast<int>(started.state)
                  << " " << started.message << '\n';
        return false;
    }
    if (!misplaced)
        observed.position = transition.exit;
    const auto result = service.update(*agent, observed, 0.1F);
    if (!misplaced)
        return result.state == NavigationServiceState::followingPath
               && service.update(*agent, observed, 0.1F).movement.valid;
    return result.state == NavigationServiceState::failed
           && result.message == "action succeeded outside the destination certified support";
}
#endif
} // namespace

int main(int argc, char** argv) {
    if (argc > 3)
        return EXIT_FAILURE;
    std::ofstream evidence;
    if (argc >= 2) {
        evidence.open(argv[1]);
        if (!evidence)
            return EXIT_FAILURE;
        evidence << std::setprecision(std::numeric_limits<float>::max_digits10);
    }
    using namespace rgn;
    bool ok = true;
    std::ofstream roomEvidence;
    if (argc == 3) {
        roomEvidence.open(argv[2]);
        if (!roomEvidence)
            return EXIT_FAILURE;
        roomEvidence << std::setprecision(std::numeric_limits<float>::max_digits10);
    }
    ok &= lateralComfortRoom(argc == 3 ? &roomEvidence : nullptr);
    ok &= argc != 3 || static_cast<bool>(roomEvidence);
    ok &= boundaryComfort(argc == 3 ? &roomEvidence : nullptr);
    ok &= multiSnapshotUnion();
    ok &= independentViewEdgeIncidence();
    ok &= adjacentSnapshotConnectors();
    ok &= capturedLinearProgress();
    {
        // Captured from the seventh leg of a native editor loop. Both endpoints are
        // inside the corridor; opposite evaluations of its shared edge must agree.
        auto captured = corridor();
        constexpr float z = .2000000328F;
        captured->vertices = {{-15.10000038F, 7.400001049F, z},
                              {-.09999936819F, 15.20000076F, z},
                              {-15.10000038F, -.09999936819F, z},
                              {15.20000076F, 7.400001049F, z},
                              {15.20000076F, -.09999936819F, z},
                              {-.09999936819F, -15.10000038F, z}};
        captured->triangles = {{0, 1, 2}, {1, 3, 2}, {3, 4, 2}, {4, 5, 2}};
        captured->cells = {{1, 0, 6, 6, 0, 4, false}};
        const Vec3 from{-3.811447144F, 2.704636574F, z};
        const Vec3 to{-3.811915636F, 2.687976599F, z};
        for (const bool reversed : {false, true}) {
            if (reversed)
                std::reverse(captured->triangles.begin(), captured->triangles.end());
            GroundTrajectoryConstraint constraint(captured, .1F, 128);
            ok &=
                require(constraint.valid() && constraint.contains(from) && constraint.contains(to),
                        "captured corridor and both crossing endpoints must be valid");
            ok &= require(constraint.permitsSegment(from, to, 0)
                              && constraint.permitsSegment(to, from, 0),
                          "a captured shared-edge crossing must remain covered in both directions");
        }
    }
    ok &= loopCompletion(argc >= 2 ? &evidence : nullptr);
    ok &= argc < 2 || static_cast<bool>(evidence);
    ok &= fallbackSteering();
    ok &= convexBoundaryTurn();
    auto surface = corridor();
    surface->bakedAgentRadius = 0.3F;
    surface->bakedAgentHeight = 2.0F;
    addQuad(*surface, 0, 0, 4, 4);
    addQuad(*surface, 4, 0, 8, 4);
    GroundTrajectoryConstraint ground(surface, 0.1F, 4);
    ok &= require(ground.valid(), "adjacent selected cells must form a valid sheet");
    ok &= require(ground.permitsSegment({1, 1, 0}, {7, 3, 0}, 0.025F),
                  "triangle and polygon tessellation edges must not act as walls");
    ok &= require(ground.contains({0, 2, 0}) && ground.permitsSegment({0, 2, 0}, {0, 2, 0}, 0)
                      && ground.permitsSegment({0, 2, 0}, {2, 2, 0}, 0)
                      && ground.permitsSegment({2, 2, 0}, {0, 2, 0}, 0)
                      && !ground.permitsSegment({0, 2, 0}, {-0.01F, 2, 0}, 0)
                      && !ground.permitsSegment({0, 2, 0}, {2, 2, 0}, 0.01F),
                  "zero-inset boundary landings may stay or move inward, never outside or with "
                  "an unsupported positive tube");
    ok &= require(!ground.permitsSegment({1, 0.01F, 0}, {7, 0.01F, 0}, 0.025F),
                  "an entire tube, not just its center, must remain inside the corridor");
    ok &= require(!ground.contains({2, 2, 1}) && !ground.permitsSegment({2, 2, 0}, {6, 2, 1}, 0),
                  "XY overlap must not admit a path above the actual surface");
    ok &= require(!GroundTrajectoryConstraint(surface, 0.1F, 3).valid(),
                  "preprocessing must enforce the caller's triangle budget");
    ok &= require(!ground.permitsSegment({1, 1, 0}, {2, 1, 0}, -1)
                      && !ground.contains({std::numeric_limits<float>::quiet_NaN(), 1, 0}),
                  "invalid geometric inputs must fail closed");

    Path path;
    path.points = {{{1, 1, 0}}, {{3, 3, 0}}, {{5, 1, 0}}, {{7, 3, 0}}};
    path.topology.push_back({0, 3, surface});
    const auto plan = MotionPlan::buildGround(path, 0.3F, 1.8F);
    ok &= require(plan.status() == MotionPlanStatus::certifiedGround && plan.trajectory()
                      && plan.path().topology.front().geometry.snapshot == surface,
                  "MotionPlan must retain a certified curve and its actual shared source corridor");
    MovementControllerSettings arrivalSettings;
    arrivalSettings.waypointTolerance = 0.5F;
    MovementController arrivalController({}, arrivalSettings);
    MovementState arrivalState;
    arrivalState.position = {7, 3, 0.4F};
    ok &= require(arrivalController.setMotionPlan(plan)
                      && !arrivalController.update(arrivalState, 0.05F).valid,
                  "arrival tolerance must not bypass observed support on a certified curve");
    // Exercise support at arrival after consuming the curve in order. Initial
    // endpoint proximity alone is not evidence that its prefix was traversed.
    if (plan.trajectory()) {
        for (std::size_t index = 0; index < 200; ++index) {
            const auto sample =
                plan.trajectory()->sampleNormalized(static_cast<float>(index) / 200);
            if (!sample)
                return EXIT_FAILURE;
            arrivalState.position = sample->position;
            ok &= require(arrivalController.update(arrivalState, 0.05F).valid,
                          "supported observations must progress along the certified curve");
        }
    }
    arrivalState.position = {7, 3, 0.4F};
    ok &= require(!arrivalController.update(arrivalState, 0.05F).valid,
                  "reaching the final arc must not bypass arrival support validation");
    arrivalState.position = path.points.back().position;
    const auto supportedArrival = arrivalController.update(arrivalState, 0.05F);
    ok &= require(supportedArrival.valid && supportedArrival.reachedPathEnd,
                  "supported arrival must still complete a certified curve");
    const auto tooLarge = MotionPlan::buildGround(path, 0.4F, 1.8F);
    ok &= require(plan.fittingStatus() == NavigationTrajectoryBuildStatus::success
                      && plan.constraintStamp() == ground.stamp(),
                  "diagnostics must expose the actual successful fitter and full constraint stamp");
    ok &= require(!tooLarge.fittingStatus() && !tooLarge.constraintStamp()
                      && !MotionPlan{}.fittingStatus() && !MotionPlan{}.constraintStamp(),
                  "unattempted fitting must not masquerade as an invalid path or a certificate");
    MotionPlanSettings limited;
    limited.fitting.maximumSamples = 2;
    const auto exhausted = MotionPlan::buildGround(path, 0.3F, 1.8F, limited);
    ok &= require(exhausted.status() == MotionPlanStatus::fittingFailed
                      && exhausted.fittingStatus()
                             == NavigationTrajectoryBuildStatus::sampleBudgetExceeded
                      && exhausted.constraintStamp() == ground.stamp() && exhausted.constraint()
                      && !exhausted.trajectory() && exhausted.constraint()->contains({1, 1, 0}),
                  "failed fitting must retain support for landing checks, but must not claim a "
                  "certified curve");
    auto unsupported = path;
    for (auto& point : unsupported.points)
        point.position.z += 1.0F;
    const auto refused = MotionPlan::buildGround(unsupported, 0.3F, 1.8F);
    ok &= require(refused.status() == MotionPlanStatus::fittingFailed
                      && refused.fittingStatus() == NavigationTrajectoryBuildStatus::invalidPath,
                  "unsupported input points must be distinguished from sampling budget exhaustion");
    ok &= require(tooLarge.status() == MotionPlanStatus::incompatibleBody && !tooLarge.trajectory()
                      && tooLarge.path().points.size() == path.points.size(),
                  "body mismatch must preserve its source for diagnosis, not execution");
    auto fitted = NavigationTrajectory::build(path, ground);
    ok &= require(static_cast<bool>(fitted),
                  "the actual Ground oracle must support the common fitter");
    if (fitted) {
        GroundTrajectoryConstraint tighter(surface, 0.01F, 4);
        ok &= require(!fitted.trajectory->validFor(tighter),
                      "tightening a surface envelope must invalidate the previous certificate");
        for (int i = 0; i <= 2'000; ++i) {
            const auto sample =
                fitted.trajectory->sampleNormalized(static_cast<float>(i) / 2'000.0F);
            ok &= require(sample && ground.contains(sample->position),
                          "published Ground samples must remain surface-supported");
        }
        auto replacement = std::make_shared<NavigationCorridorSnapshot>(*surface);
        replacement->source = 2;
        GroundTrajectoryConstraint rebuilt(replacement, 0.1F, 4);
        ok &= require(!fitted.trajectory->validFor(rebuilt),
                      "build identity must invalidate an old certificate");
    }
    surface.reset();
    ok &= require(ground.contains({2, 2, 0}), "a certificate must own its topology independently");

    auto thin = corridor();
    addQuad(*thin, 0, 0, 4, 0.03F);
    thin->bakedAgentRadius = 0.3F;
    thin->bakedAgentHeight = 2.0F;
    Path narrowRoute;
    narrowRoute.points = {{{0.5F, 0.015F, 0}}, {{3.5F, 0.015F, 0}}};
    narrowRoute.topology.push_back({0, 1, thin});
    const auto narrowPlan = MotionPlan::buildGround(narrowRoute, 0.3F, 1.8F);
    ok &= require(narrowPlan.status() == MotionPlanStatus::certifiedGround,
                  "a straight center route must fit a thin already-eroded Ground corridor");
    MotionPlanSettings extraInset;
    extraInset.fitting.agentRadius = 0.02F;
    ok &= require(MotionPlan::buildGround(narrowRoute, 0.3F, 1.8F, extraInset).status()
                      == MotionPlanStatus::fittingFailed,
                  "the actual curve bound must not discard an explicit Ground inset");

    auto hole = corridor();
    addQuad(*hole, 0, 0, 2, 6);
    addQuad(*hole, 4, 0, 6, 6);
    addQuad(*hole, 2, 0, 4, 2);
    addQuad(*hole, 2, 4, 4, 6);
    hole->bakedAgentRadius = 0.3F;
    hole->bakedAgentHeight = 2.0F;
    GroundTrajectoryConstraint holed(hole, 0.1F, 8);
    ok &= require(std::abs(holed.preferredRoom({1.8F, 3, 0}, 0, 4) - .2F) < 1.e-5F,
                  "soft room must include hole boundaries");
    Path crossesHole;
    crossesHole.points = {{{1, 3, 0}}, {{5, 3, 0}}};
    crossesHole.topology.push_back({0, 1, hole});
    const auto obstructed = MotionPlan::buildGround(crossesHole, 0.3F, 1.8F);
    ok &=
        require(obstructed.fittingStatus() == NavigationTrajectoryBuildStatus::noCollisionFreeCurve,
                "supported endpoints with an obstructed chord must report constraint rejection");
    ok &= require(holed.valid() && !holed.permitsSegment({1, 3, 0}, {5, 3, 0}, 0),
                  "valid endpoints must not hide a hole between them");
    auto crack = corridor();
    addQuad(*crack, 0, 0, 2, 4);
    addQuad(*crack, 2.00001F, 0, 4, 4);
    GroundTrajectoryConstraint cracked(crack, 0.1F, 4);
    ok &= require(!cracked.permitsSegment({1, 2, 0}, {3, 2, 0}, 0),
                  "even a sub-sample-width gap must never be closed by an epsilon");

    auto ramp = corridor();
    addQuad(*ramp, 0, 0, 4, 4, 0, 2);
    GroundTrajectoryConstraint sloped(ramp, 0.1F, 2);
    ok &= require(sloped.permitsSegment({1, 2, 0.5F}, {3, 2, 1.5F}, 0.025F),
                  "continuous slopes must certify without flattening their height");
    ok &= require(!sloped.permitsSegment({1, 2, 0.58F}, {3, 2, 1.58F}, 0.025F),
                  "slope-scaled tube height error must be accounted for");
    ok &= require(std::abs(sloped.preferredRoom({2, 2, 1}, 0, 4) - 2) < 1.e-5F,
                  "slope room must use horizontal clearance independently of its support band");
    auto steps = corridor();
    addQuad(*steps, 0, 0, 2, 4);
    addQuad(*steps, 2, 0, 4, 4, 1, 1);
    GroundTrajectoryConstraint stepped(steps, 0.1F, 4);
    ok &= require(!stepped.permitsSegment({1, 2, 0}, {3, 2, 1}, 0.025F),
                  "a step must not be silently turned into a smooth ramp");
    auto floors = corridor();
    addQuad(*floors, 0, 0, 4, 4);
    addQuad(*floors, 0, 0, 4, 4, 3, 3);
    GroundTrajectoryConstraint stacked(floors, 0.1F, 4);
    ok &= require(!stacked.permitsSegment({1, 1, 0}, {3, 3, 3}, 0.025F),
                  "stacked floors must never become connected by XY overlap");

    auto closeFloors = corridor();
    addQuad(*closeFloors, 0, 0, 4, 4);
    addQuad(*closeFloors, 0, 0, 4, 4, 0.15F, 0.15F);
    GroundTrajectoryConstraint overlappingBands(closeFloors, 0.1F, 4);
    ok &= require(!overlappingBands.permitsSegment({1, 1, 0}, {3, 3, 0.15F}, 0),
                  "overlapping height tolerances must not replace real surface adjacency");

    auto transition = corridor();
    addQuad(*transition, 0, 0, 4, 4);
    transition->vertices.insert(transition->vertices.end(), {{1, 1, 0}, {3, 3, 2}});
    transition->cells.push_back({2, 4, 2, 2, 2, 0, true});
    ok &= require(!GroundTrajectoryConstraint(transition, 0.1F, 4).valid(),
                  "off-mesh actions must be split before fitting");
    Path jump = path;
    jump.topology.front().geometry.snapshot = transition;
    ok &= require(MotionPlan::buildGround(jump, 0.3F, 1.8F).status()
                      == MotionPlanStatus::requiresActionSplit,
                  "MotionPlan must never disguise an off-mesh action as a curve");
    auto duplicate = corridor();
    addQuad(*duplicate, 0, 0, 4, 4);
    addQuad(*duplicate, 0, 0, 4, 4);
    ok &= require(!GroundTrajectoryConstraint(duplicate, 0.1F, 4).valid(),
                  "duplicate/non-manifold faces cannot erase boundary walls");
#if defined(RGN_HAS_GROUND)
    ok &= require(validatesLanding(true),
                  "a host success callback must not resume Ground movement at the wrong landing");
    ok &= require(validatesLanding(false),
                  "a host success callback at the supported landing must resume Ground movement");
    for (const float halfWidth : {2.0F, 0.75F})
        for (const Vec3 translation : {Vec3{}, Vec3{64, -32, 4}})
            for (const bool mirror : {false, true})
                for (const bool reverse : {false, true})
                    ok &= previewGroundTurn(halfWidth, translation, mirror, reverse);
    TriangleSoup floor({
        {{-4, -4, 0}, {4, 4, 0}, {-4, 4, 0}},
        {{-4, -4, 0}, {4, -4, 0}, {4, 4, 0}},
    });
    GroundNavigationProvider provider;
    const auto built = provider.build(floor, {{-4, -4, -1}, {4, 4, 2}});
    ok &= require(static_cast<bool>(built), "real Ground fixture must build");
    const auto query = provider.findPath({-3, -3, 0}, {3, 3, 0});
    ok &= require(query && query.path.topology.size() == 1,
                  "actual Ground queries must supply their selected topology");
    if (query && query.path.topology.size() == 1) {
        GroundTrajectoryConstraint actual(query.path.topology.front().geometry.snapshot, 0.1F, 128);
        ok &= require(actual.contains({-3, -3, 0}) && !actual.contains({-3, -3, 1}),
                      "the recorded raster band must admit physical feet, not arbitrary heights");
        auto curve = NavigationTrajectory::build(query.path, actual);
        ok &= require(
            actual.valid() && curve,
            "certification must work against captured kernel detail, not only synthetic quads");
    }
#endif
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
