#pragma once
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <span>
namespace beyond_the_stars::moving_formation_detail::deformation_detail {
// Candidate builders synchronously borrow Work and same-orientation local offsets. They
// preserve member indices and endpoint coordinates, own only Work-budgeted knot storage,
// and charge construction/pruning to Work. Empty means this proposal cannot be constructed.
// Builders are proposals: common certification and final timed Work chords remain mandatory.
enum class Certificate {
    accepted,
    separation,
    terrain
};
OffsetTargets copy(const DeformationInput&, std::span<const Vec3>);
DeformationSpan empty(const DeformationInput&);
bool pair(const DeformationInput&, std::size_t, std::size_t, Vec3, Vec3, Vec3, Vec3);
bool permits(const DeformationInput&, std::size_t, Vec3, Vec3);
Certificate certify(const DeformationInput&, const DeformationSpan&);
// Fixed-reference fallback cannot repair an endpoint outside its retained support.
bool supportedEndpoints(const DeformationInput&);
void parameterize(const DeformationInput&, DeformationSpan&);
// Reject sampled terrain collisions before timing, without certifying unsampled points.
// A common fixed orientation is required; sampleSpan reuses the retained native spline.
bool prefilter(const DeformationInput&,
               const DeformationSpan&,
               const NavigationTrajectory&,
               const NavigationTransform&,
               const NavigationTransform&,
               std::size_t);
std::span<const DeformationBuilder> localCandidates() noexcept;
std::span<const DeformationBuilder> candidates() noexcept;
DeformationSpan direct(const DeformationInput&);
DeformationSpan longitudinalFirst(const DeformationInput&);
DeformationSpan transverseFirst(const DeformationInput&);
DeformationSpan axisBatches(const DeformationInput&);
DeformationSpan reverseAxisBatches(const DeformationInput&);
DeformationSpan transverseBatches(const DeformationInput&);
DeformationSpan reverseTransverseBatches(const DeformationInput&);
DeformationSpan compactLongitudinalLanes(const DeformationInput&);
DeformationSpan forwardLanes(const DeformationInput&);
DeformationSpan backwardLanes(const DeformationInput&);
DeformationSpan forwardAssembly(const DeformationInput&);
DeformationSpan backwardAssembly(const DeformationInput&);
DeformationSpan rightAssembly(const DeformationInput&);
DeformationSpan leftAssembly(const DeformationInput&);
// Shared layer construction colors conflicts in the planar proposal, then lifts members before
// that proposal and lowers them at its end. Every edge still uses the common terrain/pair oracle.
DeformationSpan layered(const DeformationInput&, DeformationBuilder, float direction);
DeformationSpan liftedTransverse(const DeformationInput&);
DeformationSpan liftedLongitudinal(const DeformationInput&);
DeformationSpan liftedDirect(const DeformationInput&);
DeformationSpan loweredTransverse(const DeformationInput&);
DeformationSpan loweredLongitudinal(const DeformationInput&);
DeformationSpan loweredDirect(const DeformationInput&);
inline float coordinate(Vec3 v, std::size_t axis) {
    return axis == 0 ? v.x : axis == 1 ? v.y : v.z;
}
inline void coordinate(Vec3& v, std::size_t axis, float value) {
    if (axis == 0)
        v.x = value;
    else if (axis == 1)
        v.y = value;
    else
        v.z = value;
}

} // namespace beyond_the_stars::moving_formation_detail::deformation_detail
