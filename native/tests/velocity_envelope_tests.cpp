#include <beyond_the_stars/motion/constraints/float_lattice.h>
#include <beyond_the_stars/motion/constraints/velocity_projection.h>
#include <beyond_the_stars/motion/control/velocity_envelope.h>

#include <array>
#include <cmath>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

#include "beyond_the_stars/motion/agent/agent_profile.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"

using namespace beyond_the_stars;
namespace {
double magnitude(Vec3 value) {
    return std::hypot(double(value.x), double(value.y), double(value.z));
}
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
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
        unsigned visits = 0;
        const auto reject = [&](Vec3) {
            ++visits;
            return false;
        };
        const auto infinity = std::numeric_limits<float>::infinity();
        const auto largest = std::numeric_limits<float>::max();
        for (float x :
             {infinity, -infinity, largest, -largest, std::numeric_limits<float>::quiet_NaN()})
            require(!motion_detail::visitMetricFloatLattice({x, 0, 0}, 4, reject),
                    "non-finite metric neighborhoods are rejected");
        require(!motion_detail::visitMetricFloatLattice({}, -1, reject)
                    && !motion_detail::visitMetricFloatLattice(
                        {}, std::numeric_limits<int>::max(), reject)
                    && visits == 0,
                "invalid lattice inputs never invoke the certificate");
        require(!motion_detail::visitMetricFloatLattice({1, 1, 1}, 4, reject) && visits == 729,
                "metric repair has a fixed candidate bound");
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
