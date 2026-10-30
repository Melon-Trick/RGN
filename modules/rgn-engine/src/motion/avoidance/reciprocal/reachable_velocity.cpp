#include <rgn/motion/avoidance/reciprocal/reachable_velocity.h>
#include <rgn/motion/constraints/float_lattice.h>
#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/constraints/velocity_projection.h>
#include <rgn/motion/control/kinematic_position.h>
#include <rgn/navigation/foundation/vector_precision.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <plane.h>
#include <span>
#include <vector3.h>
#include <vector>

#include "rgn/navigation/foundation/navigation_types.h"
namespace rgn::avoidance_detail {
namespace {
// Existing one-neighbor binary32 velocity stencil (27 candidates). Exact
// kinematic and half-space certificates decide admission; no tolerance grows.
constexpr int neighboringVelocityExtent=1;
Vec3 vector(const Vector3& value) {
    return {value.x(), value.y(), value.z()};
}
} // namespace
bool reachableVelocity(std::span<const Plane> planes,
                       std::span<const Plane> continuationPlanes,
                       const Vector3&,
                       const Vector3& velocity,
                       const Vector3& preferred,
                       const Vector3& planeNormal,
                       float maximumSpeed,
                       const ReciprocalMotion& motion,
                       float timeStep,
                       Vector3& output,
                       std::size_t& iterations) {
    using namespace motion_detail;
    iterations = 0;
    maximumSpeed = std::min(maximumSpeed, motion.maximumSpeed);
    const auto anchor = vector(motion.observedAnchor), v = vector(velocity),
               a = vector(motion.acceleration), n = vector(planeNormal);
    const auto desired = vector(preferred);
    // An isolated participant uses the shared discrete braking certificate. Reciprocal
    // constraints additionally require the conservative common continuation sphere.
    const bool independent = planes.empty() && continuationPlanes.empty();
    const auto dynamic = [&](Vec3 candidate) {
        return permitsKinematicVelocity(candidate,
                                        v,
                                        a,
                                        maximumSpeed,
                                        motion.maximumAcceleration,
                                        motion.maximumDeceleration,
                                        motion.maximumJerk,
                                        timeStep);
    };
    if (independent && dynamic(desired)
        && permitsKinematicPosition(
            anchor, desired, timeStep, integrateKinematicPosition(anchor, desired, timeStep))) {
        output = {desired.x, desired.y, desired.z};
        return true;
    }
    const auto storage = kinematicVelocityBalls(v,
                                                a,
                                                maximumSpeed,
                                                motion.maximumAcceleration,
                                                motion.maximumDeceleration,
                                                motion.maximumJerk,
                                                timeStep);
    const auto balls = std::span<const VelocityBall>(storage).first(independent ? 3U : 4U);
    const auto count =
        planes.size() + continuationPlanes.size() + (n.lengthSquared() > .5F ? 2U : 0U);
    std::array<VelocityHalfSpace, 64> local, localInterior;
    std::vector<VelocityHalfSpace> heap, heapInterior;
    if (count > local.size()) {
        heap.resize(count);
        heapInterior.resize(count);
    }
    auto inequalities = count <= local.size() ? std::span(local).first(count) : std::span(heap);
    for (std::size_t i = 0; i < planes.size(); ++i) {
        const auto normal = vector(planes[i].normal);
        inequalities[i] = {normal, geometry_detail::dotWide(normal, vector(planes[i].point)), true};
    }
    for (std::size_t i = 0; i < continuationPlanes.size(); ++i) {
        const auto normal = vector(continuationPlanes[i].normal);
        const auto minimum = geometry_detail::dotWide(normal, vector(continuationPlanes[i].point));
        const double dt = static_cast<double>(timeStep);
        const double horizon =
            motion.maximumJerk > 0
                ? std::max(dt,
                           static_cast<double>(
                               std::max(motion.maximumAcceleration, motion.maximumDeceleration))
                               / static_cast<double>(motion.maximumJerk))
                : std::numeric_limits<double>::infinity();
        const double fraction = dt / horizon;
        inequalities[planes.size() + i] = {normal,
                                           geometry_detail::dotWide(normal, v) * (1. - fraction)
                                               + minimum * fraction,
                                           true};
    }
    if (count > planes.size() + continuationPlanes.size()) {
        const double speed =
            static_cast<double>(std::clamp(dot(desired, n), -maximumSpeed, maximumSpeed));
        inequalities[count - 2] = {n, speed, false};
        inequalities[count - 1] = {-n, -speed, false};
    }
    const auto certifyVelocity = [&](Vec3 candidate) {
        if (iterations >= motion.maximumIterations)
            return false;
        ++iterations;
        const auto point = integrateKinematicPosition(anchor, candidate, timeStep);
        if (!permitsKinematicPosition(anchor, candidate, timeStep, point)
            || !permitsVelocity(candidate, balls, inequalities) || !dynamic(candidate))
            return false;
        output = {candidate.x, candidate.y, candidate.z};
        return true;
    };
    const auto certify = [&](Vec3 point) { return certifyVelocity((point - anchor) / timeStep); };
    const auto certifyBraking = [&] {
        if (!independent)
            return false;
        const auto brake = brakingVelocity(v, a, motion.maximumJerk, timeStep);
        const auto point = integrateKinematicPosition(anchor, brake, timeStep);
        return certifyVelocity(brake) || visitFloatLattice<neighboringVelocityExtent>(point, certify);
    };
    const Vec3 q{adjacentCoordinate(anchor.x, 1) - anchor.x,
                 adjacentCoordinate(anchor.y, 1) - anchor.y,
                 adjacentCoordinate(anchor.z, 1) - anchor.z};
    double margin = std::max(8. * static_cast<double>(std::numeric_limits<float>::epsilon())
                                 * std::max(1., static_cast<double>(maximumSpeed)),
                             .6 * static_cast<double>(q.length()) / static_cast<double>(timeStep));
    for (unsigned trial = 0; trial < 4 && iterations < motion.maximumIterations; ++trial) {
        auto innerStorage = storage;
        auto interior = std::span<VelocityBall>(innerStorage).first(balls.size());
        for (auto& ball : interior)
            ball.radius = std::max(0., ball.radius - margin);
        auto inside = count <= localInterior.size() ? std::span(localInterior).first(count)
                                                    : std::span(heapInterior);
        std::copy(inequalities.begin(), inequalities.end(), inside.begin());
        for (auto& plane : inside)
            if (plane.tighten)
                plane.minimum += margin * static_cast<double>(plane.normal.length());
        // Reserve work for exact float anchors. A diagnostic approximate projection is
        // never published without recertifying every original half-space and physical bound.
        const auto remaining = motion.maximumIterations - iterations;
        // Coupled projection keeps its historical work share: one rounded candidate
        // plus its 27 velocity neighbours. Position witnesses use only residual work.
        // Isolated motion also reserves the two optional braking witness searches.
        const auto certificationReserve = independent ? 84U : 28U;
        // The interior already includes the arithmetic margin; do not apply it twice.
        const auto projected = projectVelocity(
            vector(preferred),
            interior,
            inside,
            {remaining > certificationReserve ? remaining - certificationReserve : 1,
             0,
             VelocityProjectionAlgorithm::alternatingPairs});
        iterations += projected.iterations;
        const auto point = anchor + projected.velocity * timeStep;
        // Search in the certified physical variable first. At large world coordinates a
        // neighbouring position can imply a much larger velocity/jerk perturbation than a
        // neighbouring velocity. All candidates consume the same remaining work quota.
        if (certifyVelocity(projected.velocity)
            || visitFloatLattice<neighboringVelocityExtent>(projected.velocity, certifyVelocity)
            || visitFloatLattice<neighboringVelocityExtent>(point, certify))
            return true;
        if (certifyBraking())
            return true;
        if (projected.status != VelocityProjectionStatus::success) {
            // Rounding space is optional: a narrow original feasible set may
            // have no tightened interior. Retry the original constraints with
            // residual work; the same strict physical certificate still applies.
            if (margin > 0 && iterations < motion.maximumIterations) {
                margin = 0;
                continue;
            }
            return certifyVelocity(v);
        }
        margin *= 2.;
    }
    return false;
}
} // namespace rgn::avoidance_detail
