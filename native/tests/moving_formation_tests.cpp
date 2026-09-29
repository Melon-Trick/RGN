#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>

#include "beyond_the_stars/motion/trajectory/navigation_trajectory.h"
#include "beyond_the_stars/motion/trajectory/smoothing_mode.h"
#include "beyond_the_stars/motion/trajectory/smoothing_settings.h"

using namespace beyond_the_stars;
namespace {
void require(bool condition, const char* reason) {
    if (!condition)
        throw std::runtime_error(reason);
}

/// Analytic synthetic support: open rooms connected by a straight bottleneck. Intersections with
/// both corridor planes are inspected; checking only endpoints would accept the wrong result.
class Passage final : public TrajectoryConstraint {
public:
    mutable std::uint64_t revision{};
    float halfWidth{.65F};
    bool open{};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 42, revision};
    }
    bool contains(Vec3 point) const override {
        return permitsSegment(point, point, 0);
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        if (!from.finite() || !to.finite() || radius < 0)
            return false;
        const auto inside = [&](Vec3 point) {
            const bool narrow = !open && point.x >= 9 - radius && point.x <= 15 + radius;
            return std::abs(point.y) + radius <= (narrow ? halfWidth : 8.F)
                   && std::abs(point.z) + radius <= 4;
        };
        if (!inside(from) || !inside(to))
            return false;
        for (const auto x : {9 - radius, 15 + radius}) {
            if (to.x == from.x)
                continue;
            const float phase = (x - from.x) / (to.x - from.x);
            if (phase > 0 && phase < 1 && !inside(from + (to - from) * phase))
                return false;
        }
        return true;
    }
};

std::vector<NavigationMovingFormationAgent> members(const std::shared_ptr<Passage>& terrain,
                                                    bool reverse = false) {
    std::vector<NavigationMovingFormationAgent> agents(2);
    for (std::size_t i = 0; i < agents.size(); ++i) {
        auto& agent = agents[i];
        agent.id = i + 1;
        agent.profile.domains = {navigation_domains::volume};
        agent.profile.radius = .2F;
        agent.profile.maximumSpeed = i == 0 ? 3.F : 1.5F;
        agent.profile.maximumAcceleration = i == 0 ? 6.F : 3.F;
        agent.profile.maximumDeceleration = 4;
        agent.profile.maximumJerk = 40;
        agent.observed.position = {reverse ? 30.F : 0.F, i == 0 ? -1.2F : 1.2F, 0};
        agent.terrain = terrain;
        agent.clearanceRadius = .2F;
        agent.reservationRadius = .2F;
    }
    return agents;
}
std::vector<NavigationTransform> frames(bool reverse = false) {
    std::vector<NavigationTransform> guide;
    for (int i = 0; i <= 6; ++i) {
        NavigationTransform frame;
        frame.translation.x = float(reverse ? 30 - i * 5 : i * 5);
        frame.forward = {reverse ? -1.F : 1.F, 0, 0};
        guide.push_back(frame);
    }
    return guide;
}
NavigationMovingFormationSettings settings() {
    return NavigationMovingFormationSettings{}
        .layout(
            NavigationFormationSettings{}.layout(NavigationFormationShape::line).separation(2.4F))
        .anticipation(6)
        .probe(6, .01F)
        .timing(NavigationMotionScheduleSettings{}.step(1.F / 30.F).steps(20000).hold(1));
}

void verifyMotion(const NavigationMovingFormationResult& result,
                  const std::vector<NavigationMovingFormationAgent>& agents,
                  float timeStep) {
    require(result.status == PathStatus::success && result.tracks.size() == agents.size(),
            "whole group physical schedule");
    const auto points = result.tracks.front().points.size();
    for (std::size_t member = 0; member < agents.size(); ++member) {
        const auto& track = result.tracks[member];
        const auto& agent = agents[member];
        require(track.points.size() == points && track.agent == agent.id,
                "stable synchronized member identities");
        Vec3 previousVelocity{}, previousAcceleration{};
        for (std::size_t point = 1; point + 1 < points; ++point) {
            const auto& from = track.points[point - 1];
            const auto& to = track.points[point];
            const auto velocity = (to.position - from.position) / timeStep;
            const auto acceleration = (velocity - previousVelocity) / timeStep;
            const auto jerk = (acceleration - previousAcceleration) / timeStep;
            const float accelerationLimit = dot(velocity - previousVelocity, previousVelocity) < 0
                                                ? agent.profile.maximumDeceleration
                                                : agent.profile.maximumAcceleration;
            require(velocity.length() <= agent.profile.maximumSpeed
                        && acceleration.length() <= accelerationLimit
                        && jerk.length() <= agent.profile.maximumJerk,
                    "observed movement obeys individual velocity acceleration braking jerk");
            require(
                agent.terrain->permitsSegment(from.position, to.position, agent.clearanceRadius),
                "every observed displacement stays inside retained terrain");
            require(to.seconds == result.tracks.front().points[point].seconds,
                    "all group samples use the same clock");
            previousVelocity = velocity;
            previousAcceleration = acceleration;
        }
        require(previousVelocity == Vec3{} && previousAcceleration == Vec3{},
                "goal hold begins at physical rest");
    }
}

void passageBothDirections() {
    for (const bool reverse : {false, true}) {
        const auto terrain = std::make_shared<Passage>();
        auto agents = members(terrain, reverse);
        // Preserve the input-order slot side in the reversed frame as well.
        if (reverse)
            for (auto& agent : agents)
                agent.observed.position.y = -agent.observed.position.y;
        const auto config = settings();
        const auto guide = frames(reverse);
        const auto result = buildMovingFormation(agents, guide, config);
        if (result.status != PathStatus::success)
            std::cerr << "formation failure status=" << unsigned(result.status)
                      << " reason=" << unsigned(result.failure) << " frame=" << result.failedFrame
                      << " member=" << result.failedAgent << " steps=" << result.steps << '\n';
        verifyMotion(result, agents, config.schedule.timeStep);
        bool narrow{}, expanded{};
        for (const auto& frame : result.frames) {
            narrow = narrow || frame.narrowed;
            expanded = expanded || (narrow && !frame.narrowed);
            if (frame.frame.translation.x == 10)
                require(frame.measuredWidth <= 1.31F && frame.measuredWidth >= 1.27F,
                        "width is measured from terrain and body clearance");
        }
        require(narrow && expanded, "formation contracts then expands after bottleneck");
        NavigationReservations table;
        require(table.advance(7, 0) == ReservationStatus::success, "reservation world");
        const auto reserved = reserveMovingFormation(table, 7, agents, guide, config);
        require(reserved.status == PathStatus::success && table.info().agents == agents.size(),
                "continuous group admission");
        for (const auto& track : reserved.tracks)
            for (std::size_t i = 1; i < track.points.size(); ++i)
                require(table.checkStep(
                                 7, track.agent, track.radius, track.points[i - 1], track.points[i])
                                .status
                            == ReservationStatus::success,
                        "actual executed trajectory remains in its reservation");
    }
}

void refusalsAreAtomic() {
    const auto terrain = std::make_shared<Passage>();
    auto agents = members(terrain);
    const auto guide = frames();
    auto config = settings();
    NavigationReservations table;
    require(table.advance(1, 0) == ReservationStatus::success, "atomic table");
    std::array<NavigationTimedPoint, 2> first{
        {{agents[0].observed.position, 0}, {agents[0].observed.position, 1000}}};
    std::array<NavigationTimedPoint, 2> second{
        {{agents[1].observed.position, 0}, {agents[1].observed.position, 1000}}};
    std::array<NavigationTimedPoint, 2> obstacle{{{{12, 0, 0}, 0}, {{12, 0, 0}, 1000}}};
    require(table.reserve(1, 1, .2F, first).status == ReservationStatus::success
                && table.reserve(1, 2, .2F, second).status == ReservationStatus::success
                && table.reserve(1, 99, .2F, obstacle).status == ReservationStatus::success,
            "retained members and occupied passage");
    const auto before = table.info();
    const auto result = reserveMovingFormation(table, 1, agents, guide, config);
    require(result.status == PathStatus::noPath
                && result.failure == NavigationMovingFormationFailure::reservation
                && result.admission.otherAgent == 99 && result.tracks.empty()
                && table.info().agents == before.agents && table.info().points == before.points
                && table.sample(1, 1, 100).position == first.front().position
                && table.sample(1, 2, 100).position == second.front().position,
            "occupied corridor refuses without changing any existing group reservation");
    config.behavior(NavigationMovingFormationMode::rigid);
    require(buildMovingFormation(agents, guide, config).status == PathStatus::noPath,
            "rigid formation cannot silently narrow");
    config = settings().checks(1);
    const auto bounded = buildMovingFormation(agents, guide, config);
    require(bounded.status == PathStatus::budgetExceeded && bounded.tracks.empty(),
            "shared work quota publishes no partial tracks");
    agents[1].profile.moveOnlyInFacingDirection = true;
    const auto unsupported = buildMovingFormation(agents, guide, settings());
    require(unsupported.failure == NavigationMovingFormationFailure::unsupportedCapability
                && unsupported.tracks.empty(),
            "unsupported member dynamics are explicit");
}
void collinearGuideRemainsContinuous() {
    const auto terrain = std::make_shared<Passage>();
    terrain->open = true;
    const auto agents = members(terrain);
    const auto guide = frames();
    const auto config = settings();
    const auto result = buildMovingFormation(agents, guide, config);
    verifyMotion(result, agents, config.schedule.timeStep);
    require(result.legs == 1, "collinear guide is one uninterrupted physical forecast");
    const auto& points = result.tracks.front().points;
    for (std::size_t point = 1; point + 1 < points.size(); ++point)
        if (points[point].position.x > 2 && points[point].position.x < 28)
            require(distance(points[point - 1].position, points[point].position) > .01F,
                    "intermediate guide points do not cause artificial stopping");
}
void curvedGuideKeepsRigidDistances() {
    const auto terrain = std::make_shared<Passage>();
    terrain->open = true;
    auto agents = members(terrain);
    auto config = settings();
    config.behavior(NavigationMovingFormationMode::rigid)
        .execution(NavigationMovingFormationExecution::continuous);
    std::array<NavigationTransform, 3> guide{};
    guide[1].translation = {5, 2, 0};
    guide[1].forward = Vec3{1, 1, 0}.normalized();
    guide[2].translation = {10, 0, 0};
    guide[2].forward = {0, 1, 0};
    NavigationReservations reservations;
    require(reservations.advance(9, 0) == ReservationStatus::success,
            "live group reservation clock");
    const auto result = reserveMovingFormation(reservations, 9, agents, guide, config);
    verifyMotion(result, agents, config.schedule.timeStep);
    require(result.legs == 1, "curved guide and rotating rigid frame remain one common forecast");
    const auto& points = result.tracks.front().points;
    for (std::size_t point = 0; point + 2 < points.size(); ++point) {
        if (point == points.size() / 2) {
            const auto original = agents.back().observed;
            agents.back().observed.position.y += .1F;
            const auto refused = stepMovingFormation(result, agents, point, &reservations, 9);
            require(
                refused.status == PathStatus::noPath && refused.next.empty()
                    && refused.commands.empty(),
                "one divergent member refuses the complete group before any state is published");
            agents.back().observed = original;
        }
        const auto tick = stepMovingFormation(result, agents, point, &reservations, 9);
        require(tick.status == PathStatus::success && tick.nextPoint == point + 1
                    && tick.next.size() == agents.size(),
                "common live tick admits the complete group");
        for (std::size_t member = 0; member < agents.size(); ++member) {
            require(tick.next[member].position == result.tracks[member].points[point + 1].position,
                    "live group execution exactly reproduces the physically certified forecast");
            agents[member].observed = tick.next[member];
        }
    }
    ++terrain->revision;
    const auto stale = stepMovingFormation(result, agents, points.size() - 2, &reservations, 9);
    require(stale.status == PathStatus::staleVolume && stale.next.empty(),
            "a changed world invalidates the complete live group");
    for (std::size_t point = 1; point + 1 < points.size(); ++point) {
        const auto a = points[point].position;
        const auto b = result.tracks[1].points[point].position;
        require(std::abs(distance(a, b) - 2.4F) < 1.e-4F,
                "rotation preserves full inter-member distance at every physical sample");
        const auto centre = (a + b) * .5F;
        if (centre.x > 3 && centre.x < 7)
            require(distance(points[point - 1].position, a) / config.schedule.timeStep > .03F,
                    "a free curved guide does not introduce a stop at its interior frame");
    }
}

void sharedMemoryAndCancellation() {
    const auto terrain = std::make_shared<Passage>();
    terrain->open = true;
    const auto agents = members(terrain);
    const auto guide = frames();
    const auto config = settings();
    QueryControl control;
    control.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
    const auto refused = buildMovingFormation(agents, guide, config, control);
    require(refused.status == PathStatus::budgetExceeded
                && refused.failure == NavigationMovingFormationFailure::interrupted
                && refused.tracks.empty() && control.memoryBudget->used() == 0,
            "memory refusal precedes group allocation and releases all storage");
    control.memoryBudget = std::make_shared<RetainedMemoryBudget>(8 * 1024 * 1024);
    {
        auto result = buildMovingFormation(agents, guide, config, control);
        verifyMotion(result, agents, config.schedule.timeStep);
        const auto retained = control.memoryBudget->used();
        require(retained > 0, "result retains shared memory admission after scratch is released");
        {
            result.restoration = {
                true, PathStatus::budgetExceeded, NavigationMovingFormationFailure::interrupted};
            auto copy = result;
            require(
                copy.restoration.attempted && copy.restoration.status == PathStatus::budgetExceeded
                    && copy.restoration.failure == NavigationMovingFormationFailure::interrupted,
                "independent copies preserve the optional restoration refusal");
            require(control.memoryBudget->used() > retained,
                    "independent result copies admit their own storage");
            NavigationMovingFormationResult moved;
            moved = std::move(copy);
            require(moved.status == PathStatus::success && moved.restoration.attempted
                        && moved.restoration.status == PathStatus::budgetExceeded
                        && moved.restoration.failure
                               == NavigationMovingFormationFailure::interrupted
                        && !moved.tracks.empty() && control.memoryBudget->used() > retained,
                    "move assignment preserves the payload ledger");
        }
        require(control.memoryBudget->used() == retained,
                "destroying independent copies releases exactly their own allocation");
    }
    require(control.memoryBudget->used() == 0, "result lifetime releases all admitted payload");
    control.cancellationFlag = std::make_shared<const std::atomic_bool>(true);
    const auto cancelled = buildMovingFormation(agents, guide, config, control);
    require(cancelled.status == PathStatus::cancelled
                && cancelled.failure == NavigationMovingFormationFailure::interrupted
                && control.memoryBudget->used() == 0,
            "cancelled work publishes no payload and retains no admitted memory");
}
void fittedGeometrySharesBudget() {
    Passage support;
    support.open = true;
    Path path;
    path.points = {{{0, 0, 0}}, {{1, 0, 0}}, {{2, 0, 0}}};
    NavigationTrajectorySettings fitting;
    fitting.maximumSamples = 1000000;
    SmoothingSettings smoothing;
    smoothing.mode = SmoothingMode::cubicHermite;
    auto budget = std::make_shared<RetainedMemoryBudget>(8192);
    {
        auto curve = NavigationTrajectory::build(path, support, fitting, smoothing, budget);
        require(bool(curve) && budget->used() > 0 && budget->used() < budget->maximum(),
                "small curve admits actual samples despite large maximumSamples");
    }
    require(budget->used() == 0, "curve source, samples and implementation release ledger");
    budget = std::make_shared<RetainedMemoryBudget>(1);
    bool refused = false;
    try {
        static_cast<void>(NavigationTrajectory::build(path, support, fitting, smoothing, budget));
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    require(refused && budget->used() == 0, "curve admission precedes retained allocation");
}

} // namespace

int main() {
    try {
        passageBothDirections();
        refusalsAreAtomic();
        collinearGuideRemainsContinuous();
        sharedMemoryAndCancellation();
        fittedGeometrySharesBudget();
        curvedGuideKeepsRigidDistances();
        std::cout << "Moving formation physical contracts passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
