#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/control/kinematic_position.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>

#include "beyond_the_stars/motion/agent/agent_profile.h"
#include "beyond_the_stars/motion/avoidance/avoidance_motion_algorithm.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
using namespace beyond_the_stars;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
double norm(Vec3 v) {
    return std::hypot(static_cast<double>(v.x), static_cast<double>(v.y), static_cast<double>(v.z));
}
class Support final : public TrajectoryConstraint {
public:
    bool allowed{true};
    std::uint64_t revision{};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 37, revision};
    }
    bool contains(Vec3 point) const override {
        return point.finite() && allowed;
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return a.finite() && b.finite() && radius >= 0 && allowed;
    }
};
NavigationAgentProfile profile() {
    NavigationAgentProfile p;
    p.radius = .3F;
    p.height = .6F;
    p.maximumSpeed = 3;
    p.maximumAcceleration = 8;
    p.maximumDeceleration = 12;
    p.maximumJerk = 64;
    return p;
}
void check(const MovementState& before,
           const MovementState& after,
           const NavigationAgentProfile& p,
           float dt) {
    const auto actual = after.velocity;
    const auto acceleration = (actual - before.velocity) / dt;
    const auto jerk = (acceleration - before.acceleration) / dt;
    require(after.acceleration == acceleration
                && permitsKinematicPosition(before.position, actual, dt, after.position),
            "physical state and separately bounded world-coordinate integration");
    require(norm(actual) <= static_cast<double>(p.maximumSpeed)
                && norm(acceleration) <= static_cast<double>(
                       std::min(p.maximumAcceleration, p.maximumDeceleration))
                && norm(jerk) <= static_cast<double>(p.maximumJerk),
            "actual per-step physical envelope");
}
void retainedObservation(float origin) {
    AvoidanceSettings settings;
    settings.timeStep = 1.F / 60.F;
    LocalAvoidanceSystem system(settings);
    auto p = profile();
    MovementState state;
    state.position = {origin, .12345F, .103725F};
    auto id = *system.addAgent(state.position);
    auto support = std::make_shared<Support>();
    AvoidanceMotionSettings policy;
    policy.strategy(AvoidanceMotionAlgorithm::reciprocalBraking)
        .support(support, p.radius)
        .offset({.1137F, 0, .5177F});
    require(system.observeMotion(id, p, state, policy), "bind observed state");
    require(system.setPreferredVelocity(id, {3, 0, 0}), "preferred velocity");
    for (unsigned i = 0; i < 120; ++i) {
        require(system.step(), "standalone shared observation advances");
        const auto next = *system.motionState(id);
        check(state, next, p, settings.timeStep);
        state = next;
    }
    require(system.position(id) == std::optional{state.position + policy.centerOffset},
            "centre derives from authoritative anchor");
    const auto before = *system.position(id);
    ++support->revision;
    require(!system.step() && system.lastStep().status == AvoidanceStepStatus::terrainRejected,
            "stale retained support refuses");
    require(system.position(id) == std::optional{before}, "refused support leaves position atomic");
    p.moveOnlyInFacingDirection = true;
    require(!system.observeMotion(id, p, state, policy)
                && system.lastStep().status == AvoidanceStepStatus::unsupportedCapability,
            "forward-only locomotion not implicitly certified");
}
void atomicRefusal() {
    AvoidanceSettings settings;
    settings.timeStep = .02F;
    LocalAvoidanceSystem system(settings);
    auto p = profile();
    std::array<AgentId, 2> ids;
    std::array<MovementState, 2> states;
    states[0].position = {-2, 0, 0};
    states[1].position = {2, 0, 0};
    auto blocked = std::make_shared<Support>();
    blocked->allowed = false;
    for (std::size_t i = 0; i < 2; ++i) {
        ids[i] = *system.addAgent(states[i].position);
        AvoidanceMotionSettings policy;
        policy.strategy(AvoidanceMotionAlgorithm::reciprocalBraking);
        if (i)
            policy.support(blocked, .3F);
        require(system.observeMotion(ids[i], p, states[i], policy), "bind atomic pair");
        require(system.setPreferredVelocity(ids[i], {0, 1, 0}), "preferred pair");
    }
    require(!system.step() && system.lastStep().status == AvoidanceStepStatus::terrainRejected,
            "one support rejects complete tick");
    for (std::size_t i = 0; i < 2; ++i)
        require(system.position(ids[i]) == std::optional{states[i].position}
                    && system.motionState(ids[i])->velocity == Vec3{},
                "atomic state preservation");
}
void stationaryEncounter(AvoidanceMotionAlgorithm algorithm,
                         Vec3 normal,
                         Vec3 heading,
                         bool reverseOrder) {
    AvoidanceSettings settings;
    settings.timeStep = 1.F / 60.F;
    LocalAvoidanceSystem system(settings);
    const auto p = profile();
    std::array<MovementState, 2> states;
    states[0].position = heading * -3;
    std::array<AgentId, 2> ids;
    for (std::size_t order = 0; order < states.size(); ++order) {
        const auto i = reverseOrder ? states.size() - 1 - order : order;
        AvoidanceAgentSettings agent;
        agent.maximumSpeed = i == 0 ? p.maximumSpeed : 0;
        agent.radius = p.radius;
        agent.velocityPlaneNormal = normal;
        ids[i] = *system.addAgent(states[i].position, agent);
        require(system.observeMotion(
                    ids[i], p, states[i], AvoidanceMotionSettings{}.strategy(algorithm)),
                "stationary participant observation");
    }
    require(system.setPreferredVelocity(ids[0], heading * 3), "approaching preference");
    double separation = 3;
    for (unsigned frame = 0; frame < 240; ++frame) {
        require(system.step(), "immobile participant must not be assigned avoidance motion");
        const auto previous = states[0].position;
        for (std::size_t i = 0; i < states.size(); ++i) {
            const auto next = *system.motionState(ids[i]);
            check(states[i], next, p, settings.timeStep);
            states[i] = next;
        }
        require(states[1].position == Vec3{} && states[1].velocity == Vec3{}
                    && states[1].acceleration == Vec3{},
                "immobile body stays at rest");
        const auto delta = states[0].position - previous;
        const auto phase = delta.lengthSquared() > 0
                               ? std::clamp(-dot(previous, delta) / delta.lengthSquared(), 0.F, 1.F)
                               : 0.F;
        separation = std::min(separation, norm(previous + delta * phase));
        require(separation >= 2 * static_cast<double>(p.radius),
                "approaching body retains swept separation");
    }
    const auto progress = dot(states[0].position, heading);
    require(progress > -2.8F, "mobile participant makes bounded progress");
    if (algorithm == AvoidanceMotionAlgorithm::orca)
        require(progress > 3, "ORCA passes the stationary body instead of creeping");
    else
        require(progress < -p.radius, "reciprocal braking stays ahead of the stationary body");
    std::cout << "stationary encounter algorithm=" << static_cast<unsigned>(algorithm)
              << " reversed=" << reverseOrder << " planar=" << (normal != Vec3{})
              << " progress=" << progress + 3 << " separation=" << separation << '\n';
}
void stationaryParticipant() {
    for (const auto algorithm :
         {AvoidanceMotionAlgorithm::orca, AvoidanceMotionAlgorithm::reciprocalBraking})
        for (const bool reverseOrder : {false, true}) {
            stationaryEncounter(algorithm, {0, 0, 1}, {1, 0, 0}, reverseOrder);
            stationaryEncounter(algorithm, {}, {0, 0, 1}, reverseOrder);
        }
}
void crossing() {
    AvoidanceSettings settings;
    settings.timeStep = 1.F / 60.F;
    settings.neighbourDistance = 1;
    settings.maximumNeighbours = 8;
    LocalAvoidanceSystem system(settings);
    auto p = profile();
    std::array<MovementState, 2> states;
    states[0].position = {-6, 0, 0};
    states[1].position = {.523F, -5.978F, 0};
    const std::array<Vec3, 2> directions{{{3, 0, 0}, {-.261467F, 2.98858F, 0}}};
    std::array<AgentId, 2> ids;
    for (std::size_t i = 0; i < 2; ++i) {
        ids[i] = *system.addAgent(states[i].position);
        require(system.observeMotion(ids[i],
                                     p,
                                     states[i],
                                     AvoidanceMotionSettings{}.strategy(
                                         AvoidanceMotionAlgorithm::reciprocalBraking)),
                "crossing observation");
        require(system.setPreferredVelocity(ids[i], directions[i]), "crossing preference");
    }
    double separation = 100;
    for (unsigned frame = 0; frame < 480; ++frame) {
        require(system.step(), "95 degree physical crossing tick");
        auto old = states;
        for (std::size_t i = 0; i < 2; ++i) {
            states[i] = *system.motionState(ids[i]);
            check(old[i], states[i], p, settings.timeStep);
        }
        const auto from = old[0].position - old[1].position;
        const auto delta =
            (states[0].position - old[0].position) - (states[1].position - old[1].position);
        const auto phase = delta.lengthSquared() > 0
                               ? std::clamp(-dot(from, delta) / delta.lengthSquared(), 0.F, 1.F)
                               : 0.F;
        separation = std::min(separation, norm(from + delta * phase));
        require(separation >= .6, "swept crossing separation");
    }
    require(states[0].position.x > 1 && states[1].position.y > 1,
            "crossing progressed through encounter");
    std::cout << "crossing separation=" << separation << '\n';
}
void symmetricPhysicalCrossing() {
    AvoidanceSettings settings;
    settings.timeStep = 1.F / 60.F;
    LocalAvoidanceSystem system(settings);
    const auto limits = profile();
    std::array<MovementState, 2> states;
    states[0].position = {-12, -1, 0};
    states[1].position = {12, -1, 0};
    const std::array<Vec3, 2> headings{{{3, .25F, 0}, {-3, .25F, 0}}};
    std::array<AgentId, 2> ids;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        AvoidanceAgentSettings agent;
        agent.radius = limits.radius;
        agent.maximumSpeed = limits.maximumSpeed;
        agent.velocityPlaneNormal = {0, 0, 1};
        ids[i] = *system.addAgent(states[i].position, agent);
        require(system.observeMotion(ids[i], limits, states[i]), "symmetric initial observation");
        require(system.setPreferredVelocity(ids[i], headings[i]), "symmetric desired heading");
    }
    double separation = 100;
    for (unsigned frame = 0; frame < 600; ++frame) {
        const auto previous = states;
        require(system.step(), "symmetric approach preserves a feasible next physical step");
        for (std::size_t i = 0; i < ids.size(); ++i) {
            states[i] = *system.motionState(ids[i]);
            check(previous[i], states[i], limits, settings.timeStep);
        }
        const auto from = previous[0].position - previous[1].position;
        const auto delta = (states[0].position - previous[0].position)
                           - (states[1].position - previous[1].position);
        const auto phase = delta.lengthSquared() > 0
                               ? std::clamp(-dot(from, delta) / delta.lengthSquared(), 0.F, 1.F)
                               : 0.F;
        separation = std::min(separation, norm(from + delta * phase));
        require(separation >= 2. * static_cast<double>(limits.radius),
                "symmetric swept bodies intersect");
    }
    require(states[0].position.x > 2 && states[1].position.x < -2,
            "symmetric physical agents must pass instead of creeping indefinitely");
    std::cout << "symmetric physical crossing separation=" << separation << '\n';
}
void tangentRoundoff() {
    // Retained from the actual Volume swarm return at 9.1 seconds. Nominal ORCA
    // tangency passed its planes but failed the more conservative swept-body audit.
    struct Row {
        Vec3 position, velocity, acceleration, preferred;
    };
    const std::array<Row, 9> rows{{{{-2.65893984F, 1.77654421F, 19.235117F},
                                    {-2.26033282F, -1.578161F, -1.17981529F},
                                    {-0.0014734267F, -0.00240325904F, -0.00304698921F},
                                    {-2.25712538F, -1.58066034F, -1.18612695F}},
                                   {{-4.92616367F, 3.08970404F, 18.1735001F},
                                    {-2.44800973F, -1.30932879F, -1.1320976F},
                                    {-0.0029468534F, -0.00482797576F, -0.00469922973F},
                                    {-2.4439714F, -1.31536198F, -1.1387825F}},
                                   {{-6.26658106F, 4.12530422F, 18.6697216F},
                                    {-2.88810444F, -0.536408305F, -0.600655675F},
                                    {0.160975441F, -0.389589041F, -0.403990716F},
                                    {-2.88711143F, -0.543273747F, -0.607799053F}},
                                   {{-6.44129086F, 2.23009515F, 19.2949886F},
                                    {-2.98423266F, -0.107901528F, -0.277956575F},
                                    {0.0169801712F, -0.0960360393F, -0.142643452F},
                                    {-2.98174763F, -0.105361998F, -0.297478437F}},
                                   {{-5.85413885F, 2.28355289F, 19.1830463F},
                                    {-2.98526645F, 0.283168525F, -0.0556706898F},
                                    {-8.58306812e-05F, 9.29832386e-05F, -0.000259503722F},
                                    {-2.98599672F, 0.283841759F, -0.0568921603F}},
                                   {{-5.76610136F, -2.02544522F, 15.672452F},
                                    {-2.50027704F, 1.60578668F, 0.398289859F},
                                    {0.342292756F, 0.493912667F, 0.14023304F},
                                    {-2.50182629F, 1.60685921F, 0.398557276F}},
                                   {{5.17847061F, 3.18044543F, 16.3993034F},
                                    {2.51077652F, -1.39941752F, -0.851908624F},
                                    {0.00344753242F, -0.00617265655F, -0.00399470329F},
                                    {2.5068233F, -1.40731502F, -0.857484639F}},
                                   {{6.38039017F, 3.93978F, 16.1136112F},
                                    {2.90252876F, -0.68663162F, -0.299739003F},
                                    {0.00719547225F, -0.00740289642F, -0.00329732872F},
                                    {2.90173721F, -0.697828412F, -0.304887235F}},
                                   {{6.05914831F, -2.88577986F, 12.893466F},
                                    {2.66332674F, 1.10766494F, 0.818292201F},
                                    {0.0051069255F, 0.00489234878F, 0.00364780403F},
                                    {2.66105175F, 1.11406767F, 0.823186219F}}}};
    AvoidanceSettings settings;
    settings.timeStep = 1.F / 60.F;
    LocalAvoidanceSystem system(settings);
    const auto p = profile();
    const Vec3 offset{0, 0, .3F};
    std::array<AgentId, 9> ids;
    std::array<MovementState, 9> observed;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto& row = rows[i];
        auto& state = observed[i];
        state.position = row.position;
        state.velocity = row.velocity;
        state.acceleration = row.acceleration;
        AvoidanceAgentSettings agent;
        agent.radius = p.radius;
        agent.maximumSpeed = p.maximumSpeed;
        ids[i] = *system.addAgent(state.position + offset, agent);
        require(system.observeMotion(ids[i], p, state, AvoidanceMotionSettings{}.offset(offset)),
                "roundoff observation");
        require(system.setPreferredVelocity(ids[i], row.preferred), "roundoff preferred velocity");
    }
    require(system.step(),
            "ORCA tangent construction must include the swept-audit roundoff reserve");
    for (std::size_t i = 0; i < ids.size(); ++i) {
        const auto next = *system.motionState(ids[i]);
        check(observed[i], next, p, settings.timeStep);
        for (std::size_t j = 0; j < i; ++j) {
            const auto other = *system.motionState(ids[j]);
            const auto from = observed[i].position - observed[j].position;
            const auto delta =
                (next.position - observed[i].position) - (other.position - observed[j].position);
            const auto phase = delta.lengthSquared() > 0
                                   ? std::clamp(-dot(from, delta) / delta.lengthSquared(), 0.F, 1.F)
                                   : 0.F;
            require(norm(from + delta * phase) >= 2 * static_cast<double>(p.radius),
                    "published ORCA segments preserve body separation");
        }
    }
}
} // namespace
int main() {
    try {
        for (float origin : {100.F, 5000.F, -5000.F})
            retainedObservation(origin);
        atomicRefusal();
        stationaryParticipant();
        crossing();
        tangentRoundoff();
        symmetricPhysicalCrossing();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
