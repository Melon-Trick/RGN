#include <rgn/motion/following/tracking_intent.h>
#include <rgn/motion/following/trajectory_tracking.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/navigation.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool suffixDistances() {
    using namespace rgn;
    bool ok = true;
    Path route;
    route.points.resize(10'000);
    for (std::size_t index = 0; index < route.points.size(); ++index)
        route.points[index].position = {
            static_cast<float>(index) * 0.125F, static_cast<float>(index % 7) * 0.25F, 0};
    NavigationPathFollower follower({0, 0, 1, 1, 1});
    ok &= require(follower.setSharedPath(std::make_shared<const Path>(route)),
                  "long mixed-length routes must prepare successfully");
    for (std::size_t index = 0; index < route.points.size(); index += 31) {
        const auto position = route.points[index].position;
        static_cast<void>(follower.follow(position, {}, 0.1F));
        double expected =
            static_cast<double>(distance(position, route.points[follower.cursor()].position));
        for (std::size_t next = follower.cursor() + 1; next < route.points.size(); ++next)
            expected += static_cast<double>(
                distance(route.points[next - 1].position, route.points[next].position));
        const auto actual = follower.remainingDistance(position);
        ok &= require(std::abs(static_cast<double>(actual) - expected)
                          <= std::max(0.001, expected * 0.00001),
                      "incremental suffix length must agree with independent recomputation");
    }

    // Cancellation-sensitive sum: after two huge edges a plain double subtraction loses the
    // one-unit tail. Repeated points must not disturb either the length or cursor progression.
    Path scaled;
    scaled.points = {
        {{0, 0, 0}}, {{1.0e16F, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}}, {{0, 0.5F, 0}}, {{0, 1, 0}}};
    ok &= require(follower.setPath(std::move(scaled)), "finite mixed-scale route must be accepted");
    static_cast<void>(follower.follow({}, {}, 0.1F));
    static_cast<void>(follower.follow({1.0e16F, 0, 0}, {}, 0.1F));
    static_cast<void>(follower.follow({}, {}, 0.1F));
    ok &= require(follower.remainingDistance({}) == 1.0F,
                  "small unconsumed tail must survive cancellation of huge consumed edges");
    const auto savedCursor = follower.cursor();
    const auto savedRemaining = follower.remainingDistance({});
    Path overflow;
    overflow.points = {{{-std::numeric_limits<float>::max(), 0, 0}},
                       {{std::numeric_limits<float>::max(), 0, 0}}};
    ok &= require(!follower.setPath(std::move(overflow)) && follower.cursor() == savedCursor
                      && follower.remainingDistance({}) == savedRemaining,
                  "unrepresentable segment length must reject replacement transactionally");
    follower.clear();
    ok &= require(follower.remainingDistance({}) == 0, "clear must reset suffix state");
    Path singleton;
    singleton.points = {{{2, 3, 4}}};
    ok &= require(follower.setPath(std::move(singleton))
                      && follower.follow({2, 3, 4}, {}, 0.1F).reachedPathEnd,
                  "one-point paths have a zero-length suffix");
    return ok;
}

class CornerRail final : public rgn::TrajectoryConstraint {
public:
    mutable std::size_t checks{};
    rgn::TrajectoryConstraintStamp stamp() const override {
        return {};
    }
    bool contains(rgn::Vec3 p) const override {
        return p.finite() && p.z == 0
               && ((p.y == 0 && p.x >= 0 && p.x <= 1) || (p.x == 1 && p.y >= 0 && p.y <= 1));
    }
    bool permitsSegment(rgn::Vec3 a, rgn::Vec3 b, float radius) const override {
        ++checks;
        return radius == 0 && contains(a) && contains(b)
               && ((a.y == 0 && b.y == 0) || (a.x == 1 && b.x == 1));
    }
};

bool sameMotion(const rgn::NavigationDesiredMotion& a, const rgn::NavigationDesiredMotion& b) {
    return a.velocity == b.velocity && a.direction == b.direction
           && a.facingDirection == b.facingDirection && a.acceleration == b.acceleration
           && a.target == b.target && a.speed == b.speed && a.speedLimit == b.speedLimit
           && a.remainingDistance == b.remainingDistance && a.pathPointIndex == b.pathPointIndex
           && a.reachedPathEnd == b.reachedPathEnd && a.hasFacingDirection == b.hasFacingDirection
           && a.valid == b.valid;
}
struct TrackingPreparationCase {
    bool shared;
    bool constrained;
    float reach;
    float slowdown;
    float speed;
    float position;
    std::size_t refinements;
};
bool preparedIntentCase(const TrackingPreparationCase& fixture) {
    using namespace rgn;
    Path path;
    path.points = {{{0, 0, 0}}, {{1, 0, 0}}, {{1, 1, 0}}};
    const NavigationPathFollowerSettings settings{
        .025F, fixture.reach, fixture.speed, 8, fixture.slowdown};
    NavigationPathFollower legacy(settings), prepared(settings);
    const auto source = std::make_shared<const Path>(path);
    if (fixture.shared ? (!legacy.setSharedPath(source) || !prepared.setSharedPath(source))
                       : (!legacy.setPath(path) || !prepared.setPath(path)))
        return false;
    CornerRail first, second;
    const auto* publicSupport = fixture.constrained ? &first : nullptr;
    const auto* preparedSupport = fixture.constrained ? &second : nullptr;
    constexpr float dt = 1.F / 32;
    static_cast<void>(legacy.follow({}, {}, dt, publicSupport, 0, fixture.refinements, true));
    static_cast<void>(motion_detail::PathTrackingProducer::follow(
        prepared, {}, {}, dt, preparedSupport, 0, fixture.refinements, true));
    const Vec3 position{fixture.position, 0, 0}, velocity{.125F, 0, 0};
    const auto old =
        legacy.follow(position, velocity, dt, publicSupport, 0, fixture.refinements, true);
    const auto intent = motion_detail::PathTrackingProducer::follow(
        prepared, position, velocity, dt, preparedSupport, 0, fixture.refinements, true);
    const bool finiteCap =
        fixture.constrained && intent.motion.valid && !intent.motion.reachedPathEnd;
    const auto cap = intent.approachSpeedLimit();
    bool ok =
        require(sameMotion(old, intent.motion) && legacy.cursor() == prepared.cursor()
                    && legacy.remainingDistance(position) == prepared.remainingDistance(position)
                    && first.checks == second.checks,
                "prepared tracking retains the public geometry, cursor and oracle count");
    ok &= require(finiteCap ? (cap >= 0 && (std::isinf(cap) || cap <= intent.motion.speedLimit))
                            : (std::isinf(cap) && cap > 0),
                  "only the owning constrained producer materializes an additional cap");
    const auto invalid = motion_detail::PathTrackingProducer::follow(
        prepared, position, velocity, 0, preparedSupport, 0, fixture.refinements, true);
    ok &= require(!invalid.motion.valid && std::isinf(invalid.approachSpeedLimit())
                      && invalid.approachSpeedLimit() > 0,
                  "a refused preparation cannot return a stale approach bound");
    return ok;
}
bool preparedIntentVariants(bool shared, bool constrained, unsigned& count) {
    for (float reach : {.125F, .5F, 2.F})
        for (float slowdown : {.25F, 2.F})
            for (float speed : {.125F, 2.F})
                for (float position : {0.F, .5F, .875F, 1.F})
                    for (std::size_t refinements : {0U, 24U}) {
                        if (!preparedIntentCase({shared,
                                                 constrained,
                                                 reach,
                                                 slowdown,
                                                 speed,
                                                 position,
                                                 refinements}))
                            return false;
                        ++count;
                    }
    return true;
}
bool preparedIntentContracts() {
    unsigned count{};
    for (bool shared : {false, true})
        for (bool constrained : {false, true})
            if (!preparedIntentVariants(shared, constrained, count))
                return false;
    std::cout << "prepared_tracking_intent_variants=" << count << '\n';
    return true;
}

class TrackingSpace final : public rgn::TrajectoryConstraint {
public:
    bool allowed{true};
    rgn::TrajectoryConstraintStamp stamp() const override {
        return {rgn::navigation_domains::volume, 81, 0};
    }
    bool contains(rgn::Vec3 point) const override {
        return allowed && point.finite();
    }
    bool permitsSegment(rgn::Vec3 a, rgn::Vec3 b, float radius) const override {
        return contains(a) && contains(b) && radius >= 0;
    }
};

bool straightApproachCase(unsigned subdivisions,
                          float scale,
                          bool reverse,
                          bool rotated,
                          bool shared,
                          std::size_t refinements) {
    using namespace rgn;
    const auto pose = [=](float x) {
        return (rotated ? Vec3{0, x * scale, 0} : Vec3{x * scale, 0, 0}) + Vec3{64, -32, 8};
    };
    Path path;
    for (unsigned i = 0; i <= subdivisions; ++i)
        path.points.push_back(
            {pose(6.F * static_cast<float>(i) / static_cast<float>(subdivisions))});
    if (reverse)
        std::reverse(path.points.begin(), path.points.end());
    NavigationPathFollowerSettings settings{
        .025F * scale, .25F * scale, 2 * scale, 8 * scale, 2 * scale};
    NavigationPathFollower follower(settings);
    auto source = std::make_shared<const Path>(path);
    if (!(shared ? follower.setSharedPath(source) : follower.setPath(path)))
        return false;
    TrackingSpace support;
    static_cast<void>(motion_detail::PathTrackingProducer::follow(
        follower, path.points.front().position, {}, 1.F / 32, &support, 0, refinements, true));
    const auto position = pose(reverse ? 4.F : 2.F);
    const auto intent = motion_detail::PathTrackingProducer::follow(
        follower, position, {}, 1.F / 32, &support, 0, refinements, true);
    const float limit = intent.approachSpeedLimit();
    return require(intent.motion.valid && limit >= settings.maximumSpeed,
                   "a clear moving preview must not throttle a straight route's cruise speed");
}

bool straightApproachVariants(unsigned subdivisions, float scale, unsigned& count) {
    for (bool reverse : {false, true})
        for (bool rotated : {false, true})
            for (bool shared : {false, true})
                for (std::size_t refinements : {0U, 1U, 24U}) {
                    if (!straightApproachCase(
                            subdivisions, scale, reverse, rotated, shared, refinements))
                        return false;
                    ++count;
                }
    return true;
}

bool straightApproachContracts() {
    unsigned count{};
    for (unsigned subdivisions : {1U, 48U, 384U})
        for (float scale : {.5F, 1.F, 4.F})
            if (!straightApproachVariants(subdivisions, scale, count))
                return false;
    std::cout << "anchored_approach_variants=" << count << '\n';
    return true;
}

bool fixedApproachFrontiers() {
    using namespace rgn;
    for (bool returning : {false, true}) {
        Path path;
        path.points = {{{0, 0, 0}}, {{2, 0, 0}}, {{2, 2, 0}}};
        if (returning)
            path.points.push_back({{0, 2, 0}});
        NavigationPathFollower follower({.025F, 8, 2, 8, 4});
        if (!follower.setPath(path))
            return false;
        TrackingSpace support;
        static_cast<void>(motion_detail::PathTrackingProducer::follow(
            follower, {}, {}, 1.F / 32, &support, 0, 24, true));
        const auto intent = motion_detail::PathTrackingProducer::follow(
            follower, {.5F, 2, 0}, {}, 1.F / 32, &support, 0, 24, true);
        if (!require(
                intent.motion.valid && intent.motion.target == Vec3{2, 2, 0} && intent.approach
                    && intent.approach->distance == 1.5F && intent.approach->slowdownDistance == 4,
                "endpoint and ordered-fold frontiers retain their actual chord approach bound"))
            return false;
    }
    return true;
}

bool curvePreparationCase(const rgn::NavigationTrajectory& curve,
                          bool finalDestination,
                          bool anticipate,
                          bool constrained,
                          bool exhausted,
                          rgn::Vec3 position) {
    using namespace rgn;
    using namespace motion_detail;
    TrackingSpace support;
    const TrajectoryTrackingDynamics dynamics{2, 8, 12};
    const TrajectoryTrackingSettings settings{.025F, .5F, 2, .125F, 24, true};
    float cursor = exhausted ? curve.length() * 2 : 0;
    const auto result = TrajectoryTrackingProducer::follow(curve,
                                                           constrained ? &support : nullptr,
                                                           cursor,
                                                           dynamics,
                                                           settings,
                                                           finalDestination,
                                                           position,
                                                           {},
                                                           1.F / 32,
                                                           anticipate);
    bool ok = require(result.motion.valid && result.motion.target.finite()
                          && result.motion.velocity.finite() && cursor >= 0
                          && cursor <= curve.length() && (!exhausted || cursor == curve.length()),
                      "curve preparation owns ordered geometry and bounds retargeted progress");
    ok &= require(!result.approach && std::isinf(result.approachSpeedLimit()),
                  "curve preparation supplies no extra discrete approach rule");
    ok &= require(finalDestination || !result.terminal,
                  "an intermediate curve boundary cannot authorize final-state control");
    ok &= require(!finalDestination || !result.motion.reachedPathEnd || result.terminal.has_value(),
                  "an ordered final region carries its terminal position");
    support.allowed = false;
    const float previous = cursor;
    const auto refused = TrajectoryTrackingProducer::follow(curve,
                                                            &support,
                                                            cursor,
                                                            dynamics,
                                                            settings,
                                                            finalDestination,
                                                            position,
                                                            {},
                                                            1.F / 32,
                                                            anticipate);
    ok &= require(!refused.motion.valid && !refused.approach && !refused.terminal
                      && cursor == previous,
                  "unsupported curve origin refuses without consuming progress or stale metadata");
    return ok;
}

bool curvePreparationVariants(const rgn::NavigationTrajectory& curve, unsigned& count) {
    for (bool finalDestination : {false, true})
        for (bool anticipate : {false, true})
            for (bool constrained : {false, true})
                for (bool exhausted : {false, true})
                    for (rgn::Vec3 position : {rgn::Vec3{},
                                               rgn::Vec3{1, 0, 0},
                                               rgn::Vec3{1.5F, .5F, 0},
                                               rgn::Vec3{2, 1, 0}}) {
                        if (!curvePreparationCase(curve,
                                                  finalDestination,
                                                  anticipate,
                                                  constrained,
                                                  exhausted,
                                                  position))
                            return false;
                        ++count;
                    }
    return true;
}

bool curvePreparationContracts() {
    using namespace rgn;
    Path path;
    path.points = {{{0, 0, 0}}, {{1, 0, 0}}, {{2, 1, 0}}};
    unsigned count{};
    for (auto mode : {SmoothingMode::cubicHermite,
                      SmoothingMode::centripetalCatmullRom,
                      SmoothingMode::naturalCubicSpline}) {
        MotionPlanSettings settings;
        settings.smoothing.mode = mode;
        auto support = std::make_shared<TrackingSpace>();
        const auto plan = MotionPlan::buildConstrained(path, support, .125F, settings);
        if (!require(plan.trajectory() != nullptr,
                     "curve producer fixture requires a fitted curve"))
            return false;
        if (!curvePreparationVariants(*plan.trajectory(), count))
            return false;
    }
    std::cout << "prepared_curve_tracking_variants=" << count << '\n';
    return true;
}

bool retainedCorner() {
    using namespace rgn;
    Path path;
    path.points = {{{0, 0, 0}}, {{1, 0, 0}}, {{1, 1, 0}}};
    NavigationPathFollower follower({.25F, 2, 1, 8, 1});
    CornerRail support;
    if (!follower.setPath(path))
        return false;
    static_cast<void>(follower.follow({}, {}, 1.F / 60, &support));
    const auto motion = follower.follow({.8F, 0, 0}, {1, 0, 0}, 1.F / 60, &support);
    bool ok = require(motion.valid && follower.cursor() == 1 && motion.target.y == 0,
                      "a nearby corner cannot be consumed before the next leg is visible");
    path.points = {{{1, 0, 0}}, {{.5F, .5F, 0}}};
    ok &=
        require(follower.setPath(path) && !follower.follow({1, 0, 0}, {}, 1.F / 60, &support).valid,
                "an unusable outgoing corner must refuse motion, not wait forever at itself");
    return ok;
}
bool terminalProducerContracts() {
    using namespace rgn;
    NavigationPathFollowerSettings settings;
    settings.lookAheadDistance = 2;
    NavigationPathFollower follower(settings);
    Path path;
    path.points = {{{0, 0, 0}}, {{10, 0, 0}}, {{20, 0, 0}}};
    if (!follower.setPath(path))
        return false;
    TrackingSpace support;
    const auto prepare = [&](Vec3 position, bool finalDestination) {
        return motion_detail::PathTrackingProducer::follow(
            follower, position, {}, 1.F / 60, &support, 0, 8, finalDestination);
    };
    bool ok = require(!prepare({}, true).terminal,
                      "a moving look-ahead cannot request a physical terminal response");
    ok &= require(!prepare({19, 0, 0}, false).terminal,
                  "an intermediate span endpoint retains its own action/provider contract");
    const auto endpoint = prepare({19, 0, 0}, true);
    ok &= require(endpoint.terminal == Vec3{20, 0, 0},
                  "an ordered visible final endpoint carries the actual goal position");
    support.allowed = false;
    ok &= require(!prepare({19, 0, 0}, true).terminal,
                  "a refused origin cannot retain a previous terminal permission");
    support.allowed = true;
    path.points = {{{0, 0, 0}}, {{2, 0, 0}}, {{2, 2, 0}}, {{0, 0, 0}}};
    ok &= require(follower.setPath(path) && !prepare({}, true).terminal,
                  "endpoint proximity cannot authorize skipping a returning ordered prefix");
    std::cout << "terminal_producer_contracts=5\n";
    return ok;
}
bool finalRegionConsumesOnlyTerminalSuffix() {
    using namespace rgn;
    bool ok = true;
    for (float scale : {.5F, 1.F, 4.F}) {
        NavigationPathFollowerSettings settings;
        settings.waypointTolerance = .05F * scale;
        settings.lookAheadDistance = .25F * scale;
        settings.arrivalTolerance = 2.F * scale;
        NavigationPathFollower follower(settings);
        Path path;
        path.points = {{{0, 0, 0}}, {{scale, 0, 0}}, {{2 * scale, 0, 0}}, {{3 * scale, 0, 0}}};
        const Vec3 position{1.5F * scale, 0, 0};
        ok &= require(follower.setPath(path), "final-region discrete route");
        static_cast<void>(follower.follow({}, {}, .1F));
        const auto arrived = follower.follow(position, {}, .1F);
        ok &= require(arrived.valid && arrived.reachedPathEnd && follower.cursor() == 3
                          && follower.remainingDistance(position) == 1.5F * scale,
                      "final radius consumes a short ordered tail before its last waypoint");
        ok &= require(follower.setPath(path), "intermediate discrete route");
        static_cast<void>(follower.follow({}, {}, .1F, nullptr, 0, 0, false));
        ok &= require(!follower.follow(position, {}, .1F, nullptr, 0, 0, false).reachedPathEnd,
                      "intermediate action endpoints retain the waypoint contract");
        path.points = {{{0, 0, 0}}, {{10 * scale, 0, 0}}, {{0, 0, 0}}};
        ok &= require(follower.setPath(path) && !follower.follow({}, {}, .1F).reachedPathEnd,
                      "endpoint proximity cannot consume a long returning prefix");
    }
    return ok;
}
class RejoinRegion final : public rgn::TrajectoryConstraint {
public:
    float top{};
    mutable std::size_t checks{};
    rgn::TrajectoryConstraintStamp stamp() const override {
        return {};
    }
    bool contains(rgn::Vec3 point) const override {
        return point.finite() && (point.x <= 0 || point.y >= top);
    }
    bool permitsSegment(rgn::Vec3 a, rgn::Vec3 b, float radius) const override {
        ++checks;
        if (radius != 0 || !contains(a) || !contains(b))
            return false;
        if ((a.x <= 0 && b.x <= 0) || (a.y >= top && b.y >= top))
            return true;
        const float fraction = -a.x / (b.x - a.x);
        return a.y + (b.y - a.y) * fraction >= top;
    }
};
bool displacedRouteRejoin() {
    using namespace rgn;
    bool ok = true;
    for (float scale : {.01F, 1.F, 100.F})
        for (const std::size_t budget : {0U, 1U, 2U, 8U, 32U}) {
            RejoinRegion support;
            support.top = scale;
            NavigationPathFollowerSettings settings;
            settings.lookAheadDistance = 2 * scale;
            settings.waypointTolerance = .01F * scale;
            Path path;
            path.points = {{{-1.5F * scale, 0, 0}},
                           {{-.5F * scale, 1.5F * scale, 0}},
                           {{scale, 1.5F * scale, 0}},
                           {{3 * scale, 1.5F * scale, 0}}};
            NavigationPathFollower follower(settings);
            ok &= require(follower.setPath(path), "route rejoin fixture");
            static_cast<void>(follower.follow(path.points[0].position, {}, .1F, &support));
            static_cast<void>(follower.follow(path.points[1].position, {}, .1F, &support));
            const auto prefix = follower.cursor();
            support.checks = 0;
            const auto recovered = follower.follow({0, 0, 0}, {}, .1F, &support, 0, budget);
            ok &= require(
                budget == 0 ? !recovered.valid
                            : recovered.valid
                                  && distance(recovered.target, {0, 1.5F * scale, 0})
                                         <= 8 * std::numeric_limits<float>::epsilon() * scale
                                  && follower.cursor() == prefix && !recovered.reachedPathEnd,
                "avoidance displacement reconnects to its leg without rewinding or extra queries");
            ok &= require(
                support.checks <= budget + 2,
                "rejoin shares the existing visibility query allowance plus the initial pose");
            const auto onward = follower.follow({0, 1.5F * scale, 0}, {}, .1F, &support);
            ok &= require(onward.valid && onward.target.x > 0 && follower.cursor() == prefix,
                          "rejoined tracker resumes its unconsumed prefix");
            for (float allowance : {0.F, .5F * scale}) {
                auto limited = settings;
                limited.lookAheadDistance = allowance;
                limited.waypointTolerance = std::min(limited.waypointTolerance, allowance);
                NavigationPathFollower bounded(limited);
                ok &= require(bounded.setPath(path), "bounded route rejoin fixture");
                static_cast<void>(bounded.follow(path.points[0].position, {}, .1F, &support));
                static_cast<void>(bounded.follow(path.points[1].position, {}, .1F, &support));
                ok &= require(!bounded.follow({}, {}, .1F, &support, 0, budget).valid,
                              "rejoin cannot exceed the user's look-ahead allowance");
            }
            for (bool volume : {false, true}) {
                auto incompatible = path;
                if (volume)
                    incompatible.points[1].volume = 7;
                else
                    incompatible.points[1].referenceFrame = 7;
                ok &= require(follower.setPath(incompatible), "rejoin transition fixture");
                static_cast<void>(follower.follow(path.points[0].position, {}, .1F, &support));
                static_cast<void>(follower.follow(path.points[1].position, {}, .1F, &support));
                ok &=
                    require(!follower.follow({}, {}, .1F, &support, 0, budget).valid,
                            "rejoin never crosses a consumed volume or reference-frame transition");
            }
        }
    return ok;
}
bool rejoinSpendsLookAhead() {
    using namespace rgn;
    bool ok = true;
    for (const Vec3 along : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        for (float scale : {.01F, 1.F, 100.F})
            for (const std::size_t budget : {0U, 1U, 8U}) {
                const Vec3 side{along.z, along.x, along.y};
                RejoinRegion support;
                support.top = -100 * scale;
                NavigationPathFollowerSettings settings;
                settings.waypointTolerance = .01F * scale;
                settings.lookAheadDistance = 2 * scale;
                Path path;
                for (float coordinate : {-3.F, 0.F, 3.F, 6.F})
                    path.points.push_back({along * (coordinate * scale)});
                NavigationPathFollower follower(settings);
                ok &= require(follower.setPath(path), "bounded connector fixture");
                static_cast<void>(follower.follow(path.points[0].position, {}, .1F, &support));
                static_cast<void>(follower.follow(path.points[1].position, {}, .1F, &support));
                const auto cursor = follower.cursor();
                const auto position = (along + side) * scale;
                support.checks = 0;
                const auto motion = follower.follow(position, {}, .1F, &support, 0, budget);
                const float roundoff = 8 * std::numeric_limits<float>::epsilon() * scale;
                ok &= require(motion.valid && !motion.reachedPathEnd
                                  && distance(motion.target, along * (2 * scale)) <= roundoff
                                  && follower.cursor() == cursor,
                              "the connector spends its length before ordered route look-ahead");
                ok &= require(distance(position, motion.target)
                                      <= settings.lookAheadDistance + roundoff
                                  && support.checks <= budget + 2,
                              "rejoining expands neither the user's reach nor query allowance");
            }
    return ok;
}
bool semanticBoundaryRefusals() {
    using namespace rgn;
    bool ok = true;
    std::size_t variants{};
    for (float scale : {.5F, 1.F, 4.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (bool translated : {false, true})
                for (bool shared : {false, true}) {
                    const auto pose = [=](Vec3 point) {
                        for (unsigned i = 0; i < turn; ++i)
                            point = {-point.y, point.x, point.z};
                        return point * scale + (translated ? Vec3{64, -32, 8} : Vec3{});
                    };
                    Path path;
                    path.points = {{pose({})}, {pose({2, 0, 0})}};
                    auto source = std::make_shared<const Path>(path);
                    NavigationPathFollower follower;
                    if (!(shared ? follower.setSharedPath(source) : follower.setPath(path)))
                        return false;
                    static_cast<void>(follower.follow(path.points.front().position, {}, .1F));
                    const auto cursor = follower.cursor();
                    const auto remaining = follower.remainingDistance(path.points.front().position);
                    for (unsigned marker = 0; marker < 4; ++marker) {
                        auto rejected = path;
                        if (marker == 0 || marker == 2)
                            rejected.discontinuities.push_back({17, 2, 0, 1});
                        if (marker == 1 || marker == 2)
                            rejected.portalTraversals.push_back(
                                {{1, 2, path.points[0].position, path.points[1].position}, 0});
                        if (marker == 3)
                            rejected.discontinuities.push_back({});
                        ok &= require(
                            !follower.setPath(rejected)
                                && !follower.setSharedPath(std::make_shared<const Path>(rejected))
                                && follower.cursor() == cursor
                                && follower.remainingDistance(path.points.front().position)
                                       == remaining
                                && follower.path().discontinuities.empty()
                                && follower.path().portalTraversals.empty()
                                && (!shared || &follower.path() == source.get()),
                            "raw following rejects semantic boundaries without replacing its "
                            "source or cursor");
                        ++variants;
                    }
                }
    std::cout << "semantic_boundary_variants=" << variants << '\n';
    return ok;
}
bool orderedCrossingCase(float scale, unsigned turn, bool translated, bool returning) {
    using namespace rgn;
    const auto pose = [=](Vec3 point) {
        for (unsigned i = 0; i < turn; ++i)
            point = {-point.y, point.x, point.z};
        return point * scale + (translated ? Vec3{64, -32, 8} : Vec3{});
    };
    Path path;
    path.points = returning
                      ? std::vector<PathPoint>{{{-2, 0, 0}},
                                               {{2, 0, 0}},
                                               {{2, .25F, 0}},
                                               {{-2, .25F, 0}},
                                               {{-2, 2, 0}}}
                      : std::vector<PathPoint>{
                            {{-2, -2, 0}}, {{2, 2, 0}}, {{-2, 2, 0}}, {{2, -2, 0}}, {{4, -2, 0}}};
    for (auto& point : path.points)
        point.position = pose(point.position);
    NavigationPathFollowerSettings settings;
    settings.waypointTolerance = .015625F * scale;
    settings.lookAheadDistance = .0625F * scale;
    NavigationPathFollower owned(settings), shared(settings);
    if (!owned.setPath(path) || !shared.setSharedPath(std::make_shared<const Path>(path)))
        return false;
    std::size_t cursor{};
    bool ok = true;
    for (std::size_t leg = 1; leg < path.points.size(); ++leg)
        for (unsigned part = 0; part <= 16; ++part) {
            const auto position = lerp(path.points[leg - 1].position,
                                       path.points[leg].position,
                                       static_cast<float>(part) / 16);
            for (unsigned repeat = 0; repeat < 2; ++repeat) {
                const auto a = owned.follow(position, {}, .05F);
                const auto b = shared.follow(position, {}, .05F);
                const bool last = leg + 1 == path.points.size() && part == 16;
                ok &= require(
                    a.valid && b.valid && owned.cursor() >= cursor && owned.cursor() <= leg + 1
                        && owned.cursor() == shared.cursor() && a.target == b.target
                        && a.remainingDistance == b.remainingDistance && a.reachedPathEnd == last
                        && b.reachedPathEnd == last,
                    "crossings and nearby returning legs preserve ordered independent cursors");
                cursor = owned.cursor();
            }
        }
    return ok;
}
bool orderedCrossings() {
    bool ok = true;
    for (float scale : {.5F, 1.F, 4.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (bool translated : {false, true})
                for (bool returning : {false, true})
                    ok &= orderedCrossingCase(scale, turn, translated, returning);
    std::cout << "ordered_crossing_pairs=48\n";
    return ok;
}
} // namespace

int main() {
    using namespace rgn;
    bool ok = true;
    ok &= suffixDistances();
    ok &= retainedCorner();
    ok &= preparedIntentContracts();
    ok &= curvePreparationContracts();
    ok &= terminalProducerContracts();
    ok &= straightApproachContracts();
    ok &= fixedApproachFrontiers();
    ok &= finalRegionConsumesOnlyTerminalSuffix();
    ok &= displacedRouteRejoin();
    ok &= rejoinSpendsLookAhead();
    ok &= semanticBoundaryRefusals();
    ok &= orderedCrossings();
    Path path;
    path.points = {
        {{0.0F, 0.0F, 0.0F}}, {{2.0F, 0.0F, 0.0F}}, {{2.0F, 2.0F, 0.0F}}, {{4.0F, 2.0F, 0.0F}}};

    NavigationPathFollower follower({0.2F, 1.0F, 3.0F, 4.0F, 2.0F});
    ok &= require(follower.setPath(path), "finite paths must be accepted");
    const auto initial = follower.follow({0.0F, 0.0F, 0.0F}, {}, 0.1F);
    ok &= require(initial.valid && !initial.reachedPathEnd && initial.velocity.x > 0.0F
                      && initial.velocity.length() <= 0.401F && initial.direction.x > 0.99F
                      && initial.speed > 0.0F && initial.acceleration.length() <= 4.001F
                      && initial.remainingDistance > 0.0F
                      && distance(initial.target, {1.0F, 0.0F, 0.0F}) < 0.001F,
                  "path following must accelerate toward the next waypoint within budget");
    ok &= require(follower.cursor() == 1, "path following must consume a reached first waypoint");

    const auto corner = follower.follow({1.95F, 0.0F, 0.0F}, {2.0F, 0.0F, 0.0F}, 0.25F);
    ok &= require(corner.valid && corner.pathPointIndex >= 2 && corner.velocity.finite(),
                  "look-ahead must steer continuously through path corners");
    const auto ending = follower.follow({3.5F, 2.0F, 0.0F}, {2.0F, 0.0F, 0.0F}, 0.1F);
    ok &= require(ending.valid && ending.velocity.length() < 2.0F,
                  "path following must decelerate near the endpoint");
    const auto arrived = follower.follow({4.0F, 2.0F, 0.0F}, {}, 0.1F);
    ok &= require(arrived.valid && arrived.reachedPathEnd && arrived.velocity == Vec3{},
                  "path following must stop deterministically at the endpoint");

    Path invalid = path;
    invalid.points[1].position.x = std::numeric_limits<float>::quiet_NaN();
    ok &= require(!follower.setPath(std::move(invalid)),
                  "non-finite paths must be rejected without replacing the active path");
    ok &= require(!follower.follow({}, {}, 0.0F).valid,
                  "non-positive frame durations must be rejected");

    Path speedLimited;
    speedLimited.points = {{{0.0F, 0.0F, 0.0F}}, {{2.0F, 0.0F, 0.0F}}};
    speedLimited.points[1].recommendedSpeed = 0.5F;
    NavigationPathFollower trajectoryFollower({0.2F, 1.0F, 3.0F, 4.0F, 2.0F});
    ok &= require(trajectoryFollower.setPath(speedLimited)
                      && trajectoryFollower.follow({}, {}, 1.0F).speed <= 0.501F,
                  "the follower must honor curvature/clearance trajectory speed limits");

    follower.clear();
    auto shared = std::make_shared<const Path>(path);
    std::weak_ptr<const Path> lifetime = shared;
    ok &= require(follower.setSharedPath(shared) && &follower.path() == shared.get()
                      && follower.path().points.data() == shared->points.data(),
                  "shared following must retain the source buffers without copying them");
    const auto sharedInitial = follower.follow({}, {}, 0.1F);
    ok &= require(sharedInitial.valid && sharedInitial.target == initial.target
                      && sharedInitial.velocity == initial.velocity
                      && sharedInitial.remainingDistance == initial.remainingDistance
                      && sharedInitial.pathPointIndex == initial.pathPointIndex,
                  "shared and value-owned paths must produce identical follow commands");
    NavigationPathFollower independent({0.2F, 1.0F, 3.0F, 4.0F, 2.0F});
    ok &= require(independent.setSharedPath(shared), "followers may share immutable source data");
    static_cast<void>(follower.follow({1.95F, 0, 0}, {}, 0.25F));
    const auto savedCursor = follower.cursor();
    auto invalidShared = std::make_shared<Path>(path);
    invalidShared->points[1].recommendedSpeed = -1;
    ok &= require(!follower.setSharedPath(nullptr) && !follower.setSharedPath(invalidShared)
                      && follower.cursor() == savedCursor && &follower.path() == shared.get()
                      && independent.cursor() == 0,
                  "invalid shared replacement must preserve source/cursor and other trackers");
    shared.reset();
    follower.clear();
    ok &= require(!lifetime.expired() && independent.follow({}, {}, 0.1F).valid,
                  "one tracker may outlive the source facade and the other tracker");
    independent.clear();
    ok &= require(lifetime.expired(), "last tracker must release its shared path owner");
    ok &= require(!follower.hasPath() && !follower.follow({}, {}, 0.1F).valid,
                  "cleared followers must remain inert");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
