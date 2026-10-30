#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/constraints/velocity_projection.h>
#include <rgn/motion/control/arrival/terminal_response.h>
#include <rgn/motion/control/velocity_envelope.h>
#include <rgn/motion/following/tracking_intent.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

#include "rgn/motion/agent/agent_profile.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/navigation/foundation/navigation_types.h"

using namespace rgn;
namespace {
double magnitude(Vec3 value) {
    return std::hypot(double(value.x), double(value.y), double(value.z));
}
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void trackingPreferenceCase(float scale, bool turned, Vec3 origin) {
    const auto direction = [turned](Vec3 p) { return turned ? Vec3{-p.y, p.x, p.z} : p; };
    motion_detail::TrackingIntent intent;
    intent.motion.valid = true;
    intent.motion.direction = direction({0, 1, 0});
    intent.motion.speed = .75F * scale;
    intent.motion.speedLimit = 2 * scale;
    intent.motion.remainingDistance = 8 * scale;
    intent.motion.target = origin + direction({3, 4, 0}) * scale;
    const auto preview = intent.preference(origin, .1F, 2 * scale, false);
    const auto physical = intent.preference(origin, .1F, 2 * scale, true);
    require(preview.direction == intent.motion.direction && preview.speed == intent.motion.speed,
            "unretained execution preserves the producer's filtered preview");
    require(distance(physical.direction, direction({.6F, .8F, 0})) < 1.e-6F
                && physical.speed == 2 * scale,
            "retained execution prepares geometric heading and route speed");
    require(intent.motion.direction == direction({0, 1, 0}) && intent.motion.speed == .75F * scale,
            "preference preparation cannot rewrite source motion");
    intent.approach = motion_detail::TrackingApproach{.25F * scale, 2 * scale};
    require(std::abs(intent.preference(origin, .1F, 2 * scale, true).speed - .5F * scale)
                < 1.e-6F * scale,
            "producer approach cap survives physical preference preparation");
    intent.approach.reset();
    intent.motion.target = origin + direction({.02F, 0, 0}) * scale;
    const auto limited = intent.preference(origin, .1F, 2 * scale, true);
    require(limited.speed == distance(origin, intent.motion.target) / .1F,
            "the actual target chord caps one step without a copied distance setting");
    intent.motion.reachedPathEnd = true;
    require(intent.preference(origin, .1F, 2 * scale, true).speed == 0
                && intent.preference(origin, .1F, 2 * scale, true).direction
                       == intent.motion.direction,
            "terminal preference requests rest while preserving endpoint metadata");
}
void trackingPreferenceContracts() {
    for (const float scale : {.5F, 1.F, 2.F})
        for (const bool turn : {false, true})
            for (const Vec3 origin : {Vec3{}, Vec3{32, -16, 4}})
                trackingPreferenceCase(scale, turn, origin);
    std::cout << "tracking_preference_frames=12 categories=5\n";
}
// Independent reachability-Gramian oracle, rather than the production closed
// form. The three rows impose terminal acceleration, velocity and position on
// the semi-implicit discrete integrator; solve the 3x3 system in long double.
long double gramianFirstJerk(unsigned count,
                             long double h,
                             long double displacement,
                             long double velocity,
                             long double acceleration) {
    using Row = std::array<long double, 3>;
    const auto column = [h](long double m) -> Row {
        return {h, m * h * h, m * (m + 1) * h * h * h / 2};
    };
    std::array<std::array<long double, 4>, 3> system{};
    for (unsigned k = 1; k <= count; ++k) {
        const auto g = column(static_cast<long double>(k));
        for (std::size_t i = 0; i < 3; ++i)
            for (std::size_t j = 0; j < 3; ++j)
                system[i][j] += g[i] * g[j];
    }
    const auto n = static_cast<long double>(count);
    system[0][3] = -acceleration;
    system[1][3] = -velocity - n * h * acceleration;
    system[2][3] = displacement - n * h * velocity - n * (n + 1) * h * h * acceleration / 2;
    for (std::size_t i = 0; i < 3; ++i) {
        const auto pivot = system[i][i];
        require(pivot != 0, "three controls make the discrete integrator reachable");
        for (std::size_t j = i; j < 4; ++j)
            system[i][j] /= pivot;
        for (std::size_t row = 0; row < 3; ++row)
            if (row != i) {
                const auto factor = system[row][i];
                for (std::size_t j = i; j < 4; ++j)
                    system[row][j] -= factor * system[i][j];
            }
    }
    const auto first = column(n);
    return first[0] * system[0][3] + first[1] * system[1][3] + first[2] * system[2][3];
}
void terminalResponseContracts() {
    using namespace motion_detail;
    unsigned count{};
    for (unsigned n : {3U, 4U, 7U, 32U, 127U})
        for (float step : {1.F / 64, 1.F / 60, 1.F / 32, 1.F / 16})
            for (float origin : {0.F, 5000.F, -5000.F}) {
                MovementState state;
                state.position = {origin, origin, origin};
                state.velocity = {.25F, -.125F, .0625F};
                state.acceleration = {-.125F, .25F, -.5F};
                const auto goal = state.position + Vec3{.5F, -.25F, .125F};
                const auto actual =
                    terminal_response_detail::firstJerk(state, goal, double(n), double(step));
                const std::array velocities{state.velocity.x, state.velocity.y, state.velocity.z};
                const std::array accelerations{
                    state.acceleration.x, state.acceleration.y, state.acceleration.z};
                const std::array displacements{.5F, -.25F, .125F};
                const std::array outputs{actual.x, actual.y, actual.z};
                for (std::size_t axis = 0; axis < outputs.size(); ++axis) {
                    const auto expected =
                        gramianFirstJerk(n,
                                         static_cast<long double>(step),
                                         static_cast<long double>(displacements[axis]),
                                         static_cast<long double>(velocities[axis]),
                                         static_cast<long double>(accelerations[axis]));
                    const auto error = std::abs(static_cast<long double>(outputs[axis]) - expected);
                    // Oracle arithmetic tolerance only, never a physical-limit margin.
                    require(
                        error
                            <= 8.L * static_cast<long double>(std::numeric_limits<float>::epsilon())
                                   * std::max(1.L, std::abs(expected)),
                        "closed form matches independent discrete reachability solution");
                    ++count;
                }
            }
    const TerminalResponseLimits limits{8, 16, 32};
    const MovementState rest;
    require(TerminalResponse::propose(rest, {}, limits, 1.F / 32) == Vec3{},
            "a rest state at its endpoint stays exactly at rest");
    require(!TerminalResponse::propose(rest, {}, limits, 0)
                && !TerminalResponse::propose(rest, {}, {0, 16, 32}, 1.F / 32)
                && !TerminalResponse::propose(rest, {}, {8, 0, 32}, 1.F / 32)
                && !TerminalResponse::propose(rest, {}, {8, 16, 0}, 1.F / 32)
                && !TerminalResponse::propose(
                    rest, {std::numeric_limits<float>::infinity(), 0, 0}, limits, 1.F / 32),
            "invalid or immobile limits never invent a terminal response");
    std::cout << "terminal_gramian_comparisons=" << count << '\n';
}
struct TangentContinuationCase {
    float space;
    float rate;
    unsigned plane;
    float sign;
    bool coast;

    Vec3 frame(Vec3 value, float factor) const {
        for (unsigned axis = 0; axis < plane; ++axis)
            value = {value.z, value.x, value.y};
        return value * (factor * sign);
    }
};
void restNadirContinuation(const TangentContinuationCase& fixture) {
    MovementState state;
    state.velocity = fixture.frame({-0x1.71788cp-1F, -0x1.57127p-1F, 0}, fixture.space);
    state.acceleration =
        fixture.frame({-0x1.a1accp-1F, -0x1.83c7p-1F, 0}, fixture.space * fixture.rate);
    NavigationAgentProfile profile;
    profile.maximumSpeed = fixture.space;
    profile.maximumAcceleration = 4 * fixture.space * fixture.rate;
    profile.maximumDeceleration = profile.maximumAcceleration;
    profile.maximumJerk = 20 * fixture.space * fixture.rate * fixture.rate;
    const float step = (1.F / 32) / fixture.rate;
    // Independent representable witness for the captured thin speed/jerk lens.
    // Its next acceleration can reach zero in one more jerk-bounded tick, so a
    // constant-velocity continuation remains within speed without further growth.
    const auto witness = fixture.frame({-0x1.7732p-1F, -0x1.5c62b2p-1F, 0}, fixture.space);
    const auto acceleration = (witness - state.velocity) / step;
    const auto jerk = (acceleration - state.acceleration) / step;
    require(magnitude(witness) <= double(profile.maximumSpeed)
                && magnitude(acceleration) <= double(profile.maximumAcceleration)
                && magnitude(jerk) <= double(profile.maximumJerk)
                && magnitude(acceleration) <= double(profile.maximumJerk) * double(step),
            "the thin-lens regression must retain its independent feasible float witness");
    for (unsigned frame = 0; frame < 64; ++frame) {
        MovementCommand command;
        command.desiredVelocity =
            frame == 0 && fixture.coast
                ? fixture.frame({-0x1.6adf06p-1F, -0x1.50f148p-1F, 0}, fixture.space)
                : Vec3{};
        require(motion_detail::enforceVelocityEnvelope(profile, state, step, command),
                "the rest-side jerk sphere must not hide a feasible representable continuation");
        const auto actualAcceleration = (command.desiredVelocity - state.velocity) / step;
        const auto actualJerk = (actualAcceleration - state.acceleration) / step;
        require(magnitude(command.desiredVelocity) <= double(profile.maximumSpeed)
                    && magnitude(actualAcceleration) <= double(profile.maximumAcceleration)
                    && magnitude(actualJerk) <= double(profile.maximumJerk)
                    && command.desiredAcceleration == actualAcceleration
                    && command.desiredJerk == actualJerk,
                "rescued continuation must export its actual derivatives under unchanged limits");
        state.velocity = command.desiredVelocity;
        state.acceleration = actualAcceleration;
    }
}
void restNadirContinuations() {
    unsigned count{};
    for (float space : {.5F, 1.F, 2.F})
        for (float rate : {.5F, 1.F, 2.F})
            for (unsigned plane = 0; plane < 3; ++plane)
                for (float sign : {-1.F, 1.F})
                    for (bool coast : {false, true}) {
                        restNadirContinuation({space, rate, plane, sign, coast});
                        ++count;
                    }
    std::cout << "rest_nadir_continuations=" << count << " steps_each=64\n";
}
void tangentContinuation(const TangentContinuationCase& fixture, MovementState state) {
    // Captured after two valid low-speed commands in a retained bent corridor.
    // The ideal decay rounds to an unchanged velocity; releasing its acceleration
    // would exceed jerk. This does not prove that another continuation is absent.
    state.velocity = fixture.frame(state.velocity, fixture.space);
    state.acceleration = fixture.frame(state.acceleration, fixture.space * fixture.rate);
    NavigationAgentProfile profile;
    profile.maximumSpeed = .125F * fixture.space;
    profile.maximumAcceleration = 8 * fixture.space * fixture.rate;
    profile.maximumDeceleration = 12 * fixture.space * fixture.rate;
    profile.maximumJerk = 64 * fixture.space * fixture.rate * fixture.rate;
    const float step = (1.F / 32) / fixture.rate;
    for (unsigned frame = 0; frame < 256; ++frame) {
        MovementCommand command;
        command.desiredVelocity = frame == 0 && fixture.coast ? state.velocity : Vec3{};
        if (!motion_detail::enforceVelocityEnvelope(profile, state, step, command)) {
            std::cerr << "Tangent continuation: space=" << fixture.space << " rate=" << fixture.rate
                      << " plane=" << fixture.plane << " sign=" << fixture.sign
                      << " coast=" << fixture.coast << " frame=" << frame << '\n';
            require(false, "a rounded-away ideal decay must not hide another feasible velocity");
        }
        const auto acceleration = (command.desiredVelocity - state.velocity) / step;
        const auto jerk = (acceleration - state.acceleration) / step;
        require(magnitude(command.desiredVelocity) <= double(profile.maximumSpeed)
                    && magnitude(acceleration) <= double(
                           std::min(profile.maximumAcceleration, profile.maximumDeceleration))
                    && magnitude(jerk) <= double(profile.maximumJerk),
                "the actual velocity and derivatives obey every original bound without epsilon");
        require(command.desiredAcceleration == acceleration && command.desiredJerk == jerk,
                "continuation exports its actual rounded derivatives");
        state.velocity = command.desiredVelocity;
        state.acceleration = acceleration;
        if (state.velocity == Vec3{} && state.acceleration == Vec3{})
            return;
    }
    require(false, "the bounded continuation reaches exact rest");
}
void tangentFrameVariants(MovementState state, float space, float rate, unsigned& count) {
    for (unsigned plane = 0; plane < 3; ++plane)
        for (float sign : {-1.F, 1.F})
            for (bool coast : {false, true}) {
                tangentContinuation({space, rate, plane, sign, coast}, state);
                ++count;
            }
}
void tangentContinuations() {
    const std::array captures{
        MovementState{.velocity = {.12498756498098373F, -.0017626374028623104F, 0},
                      .acceleration = {1.9998099803924561F, -.027571745216846466F, 0}},
        MovementState{.velocity = Vec3{0, -.031237825751304626F, -.00087217445252463222F} * 4,
                      .acceleration = Vec3{0, -.49980250000953674F, -.014052733778953552F} * 4}};
    unsigned count{};
    for (const auto& capture : captures)
        for (float space : {.0625F, 1.F, 16.F})
            for (float rate : {.5F, 1.F, 2.F})
                tangentFrameVariants(capture, space, rate, count);
    std::cout << "tangent_continuation_variants=" << count << '\n';
}
void projectionContracts() {
    using namespace motion_detail;
    const std::array opposed{VelocityHalfSpace{{1, 0, 0}, 1}, VelocityHalfSpace{{-1, 0, 0}, 1}};
    VelocityProjectionSettings bounded;
    bounded.algorithm = VelocityProjectionAlgorithm::alternatingPairs;
    const auto fixed = projectVelocity({}, {}, opposed, bounded);
    require(fixed.status == VelocityProjectionStatus::exhausted && fixed.iterations < 4,
            "an unchanged full deterministic sweep preserves work for another candidate");
    const std::array balls{VelocityBall{{}, 2}};
    const std::array planes{VelocityHalfSpace{{2, 0, 0}, 2}};
    for (const auto algorithm :
         {VelocityProjectionAlgorithm::dykstra, VelocityProjectionAlgorithm::alternatingPairs}) {
        VelocityProjectionSettings settings;
        settings.algorithm = algorithm;
        const auto projected = projectVelocity({-3, 0, 0}, balls, planes, settings);
        require(projected.status == VelocityProjectionStatus::success && projected.velocity.x >= 1
                    && magnitude(projected.velocity) <= 2
                    && projected.iterations <= settings.maximumIterations,
                "each registered projection certifies the same geometric constraints");
        const auto identity = projectVelocity({1.5F, 0, 0}, balls, planes, settings);
        require(identity.status == VelocityProjectionStatus::success
                    && identity.velocity == Vec3{1.5F, 0, 0},
                "admitted preferred velocity is preserved by every strategy");
        settings.maximumIterations = 0;
        require(projectVelocity({}, balls, planes, settings).status
                    == VelocityProjectionStatus::invalidInput,
                "shared validation refuses a zero work budget before dispatch");
    }
    VelocityProjectionSettings unknown;
    // Deliberately exercise rejection of an unknown key at the dispatch boundary.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
    unknown.algorithm = static_cast<VelocityProjectionAlgorithm>(999);
    require(projectVelocity({1.5F, 0, 0}, balls, planes, unknown).status
                == VelocityProjectionStatus::invalidInput,
            "unknown algorithm cannot silently accept an already feasible velocity");
}
void latticeContracts() {
    unsigned visits{};
    const auto reject = [&](Vec3 candidate) {
        require(candidate.finite(), "the bounded constructor emits finite candidates only");
        ++visits;
        return false;
    };
    const auto infinity = std::numeric_limits<float>::infinity();
    for (float x : {infinity, -infinity, std::numeric_limits<float>::quiet_NaN()})
        require(!motion_detail::visitKinematicVelocityLattice<4>(
                    {x, 0, 0}, {}, {}, 1, 1, 1, 1, 1, reject),
                "non-finite origins never invoke the certificate");
    require(
        !motion_detail::visitKinematicVelocityLattice<4>({}, {}, {}, 1, 1, 1, 1, 0, reject)
            && !motion_detail::visitKinematicVelocityLattice<4>({}, {}, {}, 1, 1, 1, -1, 1, reject)
            && !motion_detail::visitKinematicVelocityLattice<4>(
                {}, {infinity, 0, 0}, {}, 1, 1, 1, 1, 1, reject)
            && visits == 0,
        "invalid physical inputs never invoke the certificate");
    require(!motion_detail::visitKinematicVelocityLattice<4>({}, {}, {}, 1, 1, 1, 1, 1, reject)
                && visits == 729,
            "coupled construction keeps the previous 729-candidate maximum");
    visits = 0;
    for (float x : {std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()}) {
        require(!motion_detail::visitKinematicVelocityLattice<4>(
                    {x, 0, 0}, {}, {}, 1, 1, 1, 1, 1, reject)
                    && visits <= 729,
                "extreme finite preferences remain bounded without non-finite candidates");
        visits = 0;
    }
    const bool accepted =
        motion_detail::visitKinematicVelocityLattice<4>({}, {}, {}, 1, 1, 1, 1, 1, [&](Vec3) {
            ++visits;
            return true;
        });
    require(accepted && visits == 1, "the first certificate success terminates the borrowed visit");
    std::cout << "conditional_lattice_maximum_candidates=729\n";
}
void replay(MovementState observed) {
    NavigationAgentProfile profile;
    profile.maximumSpeed = 3;
    profile.maximumAcceleration = 8;
    profile.maximumDeceleration = 12;
    profile.maximumJerk = 64;
    constexpr float step = 1.F / 60.F;
    const std::array<Vec3, 7> goals{Vec3{3, 0, 0},
                                    Vec3{0, 3, 0},
                                    Vec3{0, 0, 3},
                                    Vec3{-3, 0, 0},
                                    Vec3{0, -3, 0},
                                    Vec3{0, 0, -3},
                                    Vec3{}};
    for (const auto goal : goals) {
        MovementCommand command;
        command.desiredVelocity = goal;
        require(motion_detail::enforceVelocityEnvelope(profile, observed, step, command),
                "direction changes retain a certified continuation from Recast boundary state");
    }
    const auto requested = observed.velocity * 1.2F;
    for (unsigned frame = 0; frame < 128; ++frame) {
        MovementCommand command;
        command.desiredVelocity = frame < 64 ? requested : Vec3{};
        require(motion_detail::enforceVelocityEnvelope(profile, observed, step, command),
                "external Recast state has a representable physical continuation");
        // Independently certify the actual exported command, without reusing the envelope oracle.
        const auto acceleration = (command.desiredVelocity - observed.velocity) / step;
        const auto jerk = (acceleration - observed.acceleration) / step;
        require(magnitude(command.desiredVelocity) <= 3 && magnitude(acceleration) <= 8
                    && magnitude(jerk) <= 64,
                "physical limits hold without an epsilon allowance");
        require(command.desiredAcceleration == acceleration && command.desiredJerk == jerk,
                "exported derivatives describe the actual velocity step");
        observed.position += command.desiredVelocity * step;
        observed.velocity = command.desiredVelocity;
        observed.acceleration = acceleration;
    }
}
} // namespace
int main() {
    try {
        trackingPreferenceContracts();
        terminalResponseContracts();
        projectionContracts();
        restNadirContinuations();
        tangentContinuations();
        latticeContracts();
        // Native Recast reverse-route observations at speed/jerk sphere tangency.
        MovementState first;
        first.velocity = {-.20536868274211884F, 2.9890716075897217F, -.15250170230865479F};
        first.acceleration = {-.022622643038630486F, .36571022868156433F, -1.0022368431091309F};
        replay(first);
        MovementState second;
        second.velocity = {.17778265476226807F, -2.6036529541015625F, 1.4796290397644043F};
        second.acceleration = {.12194662541151047F, -.98051542043685913F, -.4053783118724823F};
        replay(second);
        // Edited Slalom and moving-world continuation: coupled components have very different ULPs.
        MovementState slalom;
        slalom.velocity = {-.392727315F, 2.95826173F, 0};
        slalom.acceleration = {1.31671774F, 1.82444561F, 0};
        replay(slalom);
        MovementState continuation;
        continuation.velocity = {2.99987555F, -.0271101296F, 0};
        continuation.acceleration = {.251040459F, -1.03719997F, 0};
        replay(continuation);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
