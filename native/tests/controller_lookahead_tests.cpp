#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {
using namespace rgn;

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
double magnitude(Vec3 value) {
    return std::hypot(double(value.x), double(value.y), double(value.z));
}
struct Frame {
    float scale;
    bool vertical;

    Vec3 world(Vec3 value) const {
        if (vertical)
            value = {-value.z, value.x, -value.y};
        return (value + Vec3{16, -8, 4}) * scale;
    }
    Vec3 local(Vec3 value) const {
        value = value / scale - Vec3{16, -8, 4};
        return vertical ? Vec3{value.y, -value.z, -value.x} : value;
    }
};

using Interval = std::pair<double, double>;
std::optional<Interval> clipAxis(double from, double to, double low, double high, Interval span) {
    if (low > high)
        return std::nullopt;
    const double delta = to - from;
    if (delta == 0)
        return from >= low && from <= high ? std::optional{span} : std::nullopt;
    const double first = (low - from) / delta;
    const double last = (high - from) / delta;
    span.first = std::max(span.first, std::min(first, last));
    span.second = std::min(span.second, std::max(first, last));
    return span.first <= span.second ? std::optional{span} : std::nullopt;
}
std::optional<Interval> clipBox(Vec3 from, Vec3 to, const Aabb& box, double radius) {
    auto span = clipAxis(double(from.x),
                         double(to.x),
                         double(box.min.x) + radius,
                         double(box.max.x) - radius,
                         {0, 1});
    if (span)
        span = clipAxis(double(from.y),
                        double(to.y),
                        double(box.min.y) + radius,
                        double(box.max.y) - radius,
                        *span);
    if (span)
        span = clipAxis(double(from.z),
                        double(to.z),
                        double(box.min.z) + radius,
                        double(box.max.z) - radius,
                        *span);
    return span;
}
void insertInterval(std::array<Interval, 3>& intervals, std::size_t& count, Interval value) {
    auto index = count;
    while (index > 0 && value < intervals[index - 1]) {
        intervals[index] = intervals[index - 1];
        --index;
    }
    intervals[index] = value;
    ++count;
}

// Independent fixture oracle: clip the entire swept chord against eroded prisms,
// then require gap-free interval coverage. Endpoint-only checks would accept the
// diagonal shortcuts deliberately rejected by oracleGuards(). No sampled sweep.
class BentCorridor final : public TrajectoryConstraint {
public:
    explicit BentCorridor(Frame frame) : frame_(frame) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 91, 0};
    }
    bool contains(Vec3 point) const override {
        return permitsSegment(point, point, 0);
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        if (!from.finite() || !to.finite() || !std::isfinite(radius) || radius < 0)
            return false;
        constexpr std::array boxes{Aabb{{-.75F, -.75F, -.75F}, {4.75F, .75F, .75F}},
                                   Aabb{{3.25F, -.75F, -.75F}, {4.75F, 4.75F, .75F}},
                                   Aabb{{3.25F, 3.25F, -.75F}, {8.75F, 4.75F, .75F}}};
        std::array<Interval, boxes.size()> intervals{};
        std::size_t count{};
        for (const auto& box : boxes)
            if (const auto span = clipBox(frame_.local(from),
                                          frame_.local(to),
                                          box,
                                          double(radius) / double(frame_.scale)))
                insertInterval(intervals, count, *span);
        double covered{};
        for (std::size_t i = 0; i < count; ++i) {
            if (intervals[i].first > covered)
                return false;
            covered = std::max(covered, intervals[i].second);
            if (covered >= 1)
                return true;
        }
        return false;
    }

private:
    Frame frame_;
};
void oracleGuards(const Frame& frame) {
    const BentCorridor support(frame);
    const float radius = .125F * frame.scale;
    require(support.permitsSegment(frame.world({0, 0, 0}), frame.world({4, 0, 0}), radius),
            "oracle accepts a complete supported chord");
    require(support.contains(frame.world({0, 0, 0})) && support.contains(frame.world({8, 4, 0}))
                && !support.permitsSegment(frame.world({0, 0, 0}), frame.world({8, 4, 0}), radius),
            "endpoint membership never certifies a shortcut across the missing interior");
    require(
        support.contains(frame.world({0, .7F, 0}))
            && !support.permitsSegment(frame.world({0, .7F, 0}), frame.world({1, .7F, 0}), radius),
        "swept support accounts for the complete positive body radius");
}
struct Fixture {
    SmoothingMode mode;
    Frame frame;
    float reach;
    float speed;
    float dt;
    bool reversed;
};
NavigationAgentProfile profileFor(const Fixture& fixture) {
    NavigationAgentProfile profile;
    profile.radius = .125F * fixture.frame.scale;
    profile.height = .25F * fixture.frame.scale;
    profile.maximumSpeed = fixture.speed * fixture.frame.scale;
    profile.maximumAcceleration = 8 * fixture.frame.scale;
    profile.maximumDeceleration = 12 * fixture.frame.scale;
    profile.maximumJerk = 64 * fixture.frame.scale;
    return profile;
}
MovementControllerSettings settingsFor(const Fixture& fixture) {
    MovementControllerSettings settings;
    settings.waypointTolerance = .025F * fixture.frame.scale;
    settings.arrivalTolerance = 0;
    settings.lookAheadDistance = fixture.reach * fixture.frame.scale;
    settings.slowdownDistance *= fixture.frame.scale;
    settings.progress.minimumProgressDistance *= fixture.frame.scale;
    settings.motionPlan.fitting.maximumChordLength = .25F * fixture.frame.scale;
    settings.motionPlan.fitting.maximumCurveDeviation = .005F * fixture.frame.scale;
    settings.motionPlan.smoothing.mode = fixture.mode;
    return settings;
}
void certify(const MovementState& state,
             const MovementCommand& command,
             const NavigationAgentProfile& profile,
             float dt) {
    require(command.valid, "every observed frame needs a certified command; no retry on refusal");
    const auto acceleration = (command.desiredVelocity - state.velocity) / dt;
    const auto jerk = (acceleration - state.acceleration) / dt;
    require(command.desiredAcceleration == acceleration && command.desiredJerk == jerk,
            "exported derivatives equal the actual binary32 velocity differences");
    require(magnitude(command.desiredVelocity) <= double(profile.maximumSpeed)
                && magnitude(acceleration)
                       <= double(std::min(profile.maximumAcceleration, profile.maximumDeceleration))
                && magnitude(jerk) <= double(profile.maximumJerk),
            "independent physical oracle never adds an epsilon to user limits");
}
struct StopCycle {
    unsigned completed{};
    unsigned held{};

    void observe(MovementController& controller,
                 const MovementState& state,
                 const MovementCommand& command) {
        if (!controller.isBraking())
            return;
        require(!command.reachedPathEnd, "an explicit braking/holding request is never arrival");
        if (state.velocity == Vec3{} && state.acceleration == Vec3{}) {
            if (++held == 8) {
                ++completed;
                held = 0;
                controller.braking(false);
            }
        } else {
            require(held == 0, "a resting body stays at rest until the caller resumes");
        }
    }
};
void journey(const Fixture& fixture) {
    auto support = std::make_shared<BentCorridor>(fixture.frame);
    Path path;
    for (Vec3 point : {Vec3{0, 0, 0}, Vec3{4, 0, 0}, Vec3{4, 4, 0}, Vec3{8, 4, 0}})
        path.points.push_back({fixture.frame.world(point)});
    if (fixture.reversed)
        std::reverse(path.points.begin(), path.points.end());
    const auto profile = profileFor(fixture);
    const auto settings = settingsFor(fixture);
    const auto plan =
        MotionPlan::buildConstrained(path, support, profile.radius, settings.motionPlan);
    MovementController controller(profile, settings);
    require(plan.constraint() && controller.setMotionPlan(plan),
            "retained corridor plan is admitted");
    require(fixture.mode == SmoothingMode::linear || plan.trajectory(),
            "the selected curve must be fitted; no hidden discrete fallback");
    const auto* retained = controller.motionPlan();
    const auto* curve = controller.trajectory();
    MovementState state;
    state.position = path.points.front().position;
    StopCycle stops;
    float travelled{};
    // Bound the fixture by the same 512 seconds as the original 16384 x 1/32
    // reproduction; the finer cadence gets proportionate steps, not more time.
    const auto maximumSteps = static_cast<std::size_t>(512 / fixture.dt);
    for (std::size_t step = 0; step < maximumSteps; ++step) {
        const float nextStop = (stops.completed == 0 ? 2.F : 6.F) * fixture.frame.scale;
        if (!controller.isBraking() && stops.completed < 2 && travelled >= nextStop)
            controller.braking(true);
        const auto command = controller.update(state, fixture.dt);
        certify(state, command, profile, fixture.dt);
        const auto before = state.position;
        motion_detail::applyCommand(state, command, fixture.dt);
        require(support->permitsSegment(before, state.position, plan.clearanceRadius()),
                "every applied chord stays inside the radius-eroded retained corridor");
        require(controller.motionPlan() == retained && controller.trajectory() == curve,
                "braking and resuming retain the admitted source/curve owner");
        travelled += distance(before, state.position);
        stops.observe(controller, state, command);
        // reachedPathEnd reports geometric intent; physical terminal braking may
        // still need more observations. Require both before declaring success.
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{}) {
            require(
                stops.completed == 2
                    && distance(state.position, path.points.back().position)
                           <= settings.waypointTolerance,
                "arrival follows both stop/resume cycles and reaches the true endpoint at rest");
            return;
        }
    }
    require(false, "the finite physical journey must finish within its retained duration bound");
}
// A supported observation can already be outside the physically viable set.
// Exact rational fixtures let an independent bound prove that ALL admissible
// next velocities hit the wall, rather than only rejecting one steering choice.
void unavoidableContactCase(SmoothingMode mode, Frame frame, bool reversed, float dt, bool brake) {
    const Fixture fixture{mode, frame, .25F, 2, dt, reversed};
    auto support = std::make_shared<BentCorridor>(frame);
    Path path;
    for (Vec3 point : {Vec3{0, 0, 0}, Vec3{4, 0, 0}, Vec3{4, 4, 0}, Vec3{8, 4, 0}})
        path.points.push_back({frame.world(point)});
    if (reversed)
        std::reverse(path.points.begin(), path.points.end());
    const auto profile = profileFor(fixture);
    const auto settings = settingsFor(fixture);
    const auto plan =
        MotionPlan::buildConstrained(path, support, profile.radius, settings.motionPlan);
    MovementController controller(profile, settings);
    require(controller.setMotionPlan(plan) && (mode == SmoothingMode::linear || plan.trajectory()),
            "the refusal fixture retains the selected source, with no discrete fallback");
    const float sign = reversed ? -1.F : 1.F;
    const auto local = reversed ? Vec3{3.1875F, -.609375F, 0} : Vec3{4.875F, 4.609375F, 0};
    const auto vector = [&](Vec3 value) { return frame.world(value) - frame.world({}); };
    MovementState state;
    state.position = frame.world(local);
    state.velocity = vector({sign * .75F, sign * 1.5F, 0});
    state.acceleration = vector({sign * .125F, sign, 0});
    require(support->permitsSegment(state.position, state.position, plan.clearanceRadius()),
            "the observed complete body is initially supported");
    // Project the jerk ball onto the outward wall normal. Even its most
    // optimistic component gives v_next >= v + a*h - J*h^2. This necessary
    // bound does not depend on the controller's solver. The connector is
    // farther away than V*h, ruling out lateral escape into another prism.
    const auto normal = vector({0, sign, 0}) / frame.scale;
    const double minimumOutwardVelocity = double(dot(state.velocity, normal))
                                          + double(dot(state.acceleration, normal)) * double(dt)
                                          - double(profile.maximumJerk) * double(dt) * double(dt);
    const double radius = double(plan.clearanceRadius()) / double(frame.scale);
    const double wallGap = (reversed ? double(local.y) + .75 : 4.75 - double(local.y)) - radius;
    const double connectorGap =
        reversed ? 3.25 + radius - double(local.x) : double(local.x) - (4.75 - radius);
    require(minimumOutwardVelocity * double(dt) > wallGap * double(frame.scale)
                && double(profile.maximumSpeed) * double(dt) < connectorGap * double(frame.scale),
            "every derivative-admissible next endpoint crosses the eroded wall");
    controller.braking(brake);
    const auto refused = controller.update(state, dt);
    require(!refused.valid,
            "inevitable next contact must refuse; supported position alone cannot certify motion");
}
void unavoidableContactContracts(SmoothingMode mode) {
    std::size_t count{};
    for (float scale : {.25F, 1.F, 4.F})
        for (bool vertical : {false, true})
            for (bool reversed : {false, true})
                for (float dt : {1.F / 32, 1.F / 64})
                    for (bool brake : {false, true}) {
                        unavoidableContactCase(mode, {scale, vertical}, reversed, dt, brake);
                        ++count;
                    }
    std::cout << "unavoidable_contact_refusals=" << count << " categories=5\n";
}

void trackingVariants(SmoothingMode mode, Frame frame, bool reversed, std::size_t& count) {
    for (float reach : {.25F, 8.F})
        for (float speed : {.125F, 2.F})
            for (float dt : {1.F / 32, 1.F / 64}) {
                try {
                    journey({mode, frame, reach, speed, dt, reversed});
                } catch (...) {
                    std::cerr << "Look-ahead: mode=" << static_cast<unsigned>(mode)
                              << " scale=" << frame.scale << " vertical=" << frame.vertical
                              << " reversed=" << reversed << " reach=" << reach
                              << " speed=" << speed << " dt=" << dt << '\n';
                    throw;
                }
                ++count;
            }
}

class ApproachCorridor final : public TrajectoryConstraint {
public:
    ApproachCorridor(Frame frame, unsigned shape) : frame_(frame), shape_(shape) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 123, 0};
    }
    bool contains(Vec3 point) const override {
        return permitsSegment(point, point, 0);
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        const float half = shape_ == 1 ? .125F : .375F;
        const auto boxes =
            shape_ == 0 ? std::array{Aabb{{-1, -1, -1}, {7, 1, 1}}, Aabb{{-1, -1, -1}, {7, 1, 1}}}
                        : std::array{Aabb{{-half, -half, -half}, {3 + half, half, half}},
                                     Aabb{{3 - half, -half, -half}, {3 + half, 3 + half, half}}};
        std::array<Interval, 3> intervals{};
        std::size_t count{};
        for (const auto& box : boxes)
            if (const auto span = clipBox(frame_.local(from),
                                          frame_.local(to),
                                          box,
                                          double(radius) / double(frame_.scale)))
                insertInterval(intervals, count, *span);
        double covered{};
        for (std::size_t i = 0; i < count; ++i) {
            if (intervals[i].first > covered)
                return false;
            covered = std::max(covered, intervals[i].second);
            if (covered >= 1)
                return true;
        }
        return false;
    }

private:
    Frame frame_;
    unsigned shape_;
};

Path approachPath(const Fixture& fixture, unsigned shape, unsigned subdivisions) {
    Path path;
    const auto add = [&](Vec3 a, Vec3 b) {
        for (unsigned i = 0; i < subdivisions; ++i)
            path.points.push_back({fixture.frame.world(
                a + (b - a) * (static_cast<float>(i) / static_cast<float>(subdivisions)))});
    };
    if (shape == 0) {
        add({0, 0, 0}, {6, 0, 0});
        path.points.push_back({fixture.frame.world({6, 0, 0})});
    } else {
        add({0, 0, 0}, {3, 0, 0});
        add({3, 0, 0}, {3, 3, 0});
        path.points.push_back({fixture.frame.world({3, 3, 0})});
    }
    if (fixture.reversed)
        std::reverse(path.points.begin(), path.points.end());
    return path;
}

void approachJourney(const Fixture& fixture,
                     unsigned shape,
                     unsigned subdivisions,
                     bool prediction) {
    const auto path = approachPath(fixture, shape, subdivisions);
    auto support = std::make_shared<ApproachCorridor>(fixture.frame, shape);
    const auto profile = profileFor(fixture);
    auto settings = settingsFor(fixture);
    if (!prediction)
        settings.maximumPredictionSteps = 0;
    const auto plan =
        MotionPlan::buildConstrained(path, support, profile.radius, settings.motionPlan);
    MovementController controller(profile, settings);
    require(controller.setMotionPlan(plan),
            "anchored approach admits its retained discrete source");
    MovementState state;
    state.position = path.points.front().position;
    float travelled{};
    bool cruiseObserved{};
    for (unsigned i = 0; i < 4096; ++i) {
        const auto command = controller.update(state, fixture.dt);
        certify(state, command, profile, fixture.dt);
        const auto before = state.position;
        motion_detail::applyCommand(state, command, fixture.dt);
        require(support->permitsSegment(before, state.position, plan.clearanceRadius()),
                "anchored approach keeps every actual swept body supported");
        travelled += distance(before, state.position);
        if (shape == 0 && travelled > 2 * fixture.frame.scale
            && travelled < 4 * fixture.frame.scale) {
            require(state.velocity.length() == profile.maximumSpeed,
                    "clear straight cruise is independent of preview and subdivision density");
            cruiseObserved = true;
        }
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{}) {
            require((shape != 0 || cruiseObserved)
                        && distance(state.position, path.points.back().position)
                               <= settings.waypointTolerance,
                    "anchored arrival reaches its actual endpoint at rest");
            return;
        }
    }
    require(false, "anchored journey must finish, with no retry after a refused physical step");
}

void checkedApproach(const Fixture& fixture,
                     unsigned shape,
                     unsigned subdivisions,
                     bool prediction) {
    try {
        approachJourney(fixture, shape, subdivisions, prediction);
    } catch (...) {
        std::cerr << "Approach: shape=" << shape << " points=" << subdivisions
                  << " scale=" << fixture.frame.scale << " vertical=" << fixture.frame.vertical
                  << " reversed=" << fixture.reversed << " reach=" << fixture.reach
                  << " dt=" << fixture.dt << " prediction=" << prediction << '\n';
        throw;
    }
}

void approachVariants(Frame frame, float dt, std::size_t& count) {
    for (unsigned shape : {0U, 1U, 2U})
        for (unsigned subdivisions : {1U, 32U, 128U})
            for (bool reversed : {false, true})
                for (bool prediction : {false, true})
                    for (float reach : {.125F, .25F}) {
                        checkedApproach({SmoothingMode::linear, frame, reach, 2, dt, reversed},
                                        shape,
                                        subdivisions,
                                        prediction);
                        ++count;
                    }
}

void anchoredApproachContracts() {
    std::size_t count{};
    for (float scale : {.5F, 2.F})
        for (bool vertical : {false, true})
            for (float dt : {1.F / 32, 1.F / 64})
                approachVariants({scale, vertical}, dt, count);
    std::cout << "anchored_approach_journeys=" << count << '\n';
}
void variants(SmoothingMode mode, std::size_t& count) {
    for (float scale : {.25F, 1.F, 4.F})
        for (bool vertical : {false, true})
            for (bool reversed : {false, true})
                trackingVariants(mode, {scale, vertical}, reversed, count);
}
SmoothingMode selectedMode(std::string_view name) {
    constexpr std::array modes{std::pair{"linear", SmoothingMode::linear},
                               std::pair{"hermite", SmoothingMode::cubicHermite},
                               std::pair{"catmull", SmoothingMode::centripetalCatmullRom},
                               std::pair{"natural", SmoothingMode::naturalCubicSpline}};
    for (const auto& [key, mode] : modes)
        if (name == key)
            return mode;
    throw std::runtime_error("unknown look-ahead fixture family");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc <= 2, "one optional fixture family is expected");
        const auto mode = selectedMode(argc == 2 ? argv[1] : "linear");
        for (float scale : {.25F, 1.F, 4.F})
            for (bool vertical : {false, true})
                oracleGuards({scale, vertical});
        std::size_t count{};
        variants(mode, count);
        unavoidableContactContracts(mode);
        if (mode == SmoothingMode::linear)
            anchoredApproachContracts();
        std::cout << "physical_lookahead_journeys=" << count << " stop_resume_cycles=" << count * 2
                  << " oracle_guard_frames=6 mode=" << static_cast<unsigned>(mode) << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
