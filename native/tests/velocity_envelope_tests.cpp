#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/constraints/velocity_projection.h>
#include <rgn/motion/control/velocity_envelope.h>

#include <algorithm>
#include <array>
#include <cmath>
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
    require(!motion_detail::visitKinematicVelocityLattice<4>({}, {}, {}, 1, 1, 1, 1, 0, reject)
                && !motion_detail::visitKinematicVelocityLattice<4>({}, {}, {}, 1, 1, 1, -1, 1, reject)
                && !motion_detail::visitKinematicVelocityLattice<4>({}, {infinity, 0, 0}, {},
                                                                  1, 1, 1, 1, 1, reject)
                && visits == 0,
            "invalid physical inputs never invoke the certificate");
    require(!motion_detail::visitKinematicVelocityLattice<4>({}, {}, {}, 1, 1, 1, 1, 1, reject)
                && visits == 729,
            "coupled construction keeps the previous 729-candidate maximum");
    visits = 0;
    for (float x : {std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()}) {
        require(!motion_detail::visitKinematicVelocityLattice<4>(
                    {x, 0, 0}, {}, {}, 1, 1, 1, 1, 1, reject) && visits <= 729,
                "extreme finite preferences remain bounded without non-finite candidates");
        visits = 0;
    }
    const bool accepted = motion_detail::visitKinematicVelocityLattice<4>(
        {}, {}, {}, 1, 1, 1, 1, 1, [&](Vec3) { ++visits; return true; });
    require(accepted && visits == 1,
            "the first certificate success terminates the borrowed visit");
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
        projectionContracts();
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
