#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <ground_query.h>
#include <ground_query_mesh.h>
#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars {
namespace {

std::uint64_t nextGroundSource() {
    static std::atomic_uint64_t nextSource{1};
    return nextSource.fetch_add(1, std::memory_order_relaxed);
}

} // namespace

GroundNavigationProvider::Implementation::Implementation() : source(nextGroundSource()) {}

GroundNavigationProvider::Implementation::~Implementation() {
    if (query)
        btsGroundQueryFreeNavMeshQuery(query);
    if (mesh)
        btsGroundQueryFreeNavMesh(mesh);
}

GroundNavigationProvider::GroundNavigationProvider(
    std::shared_ptr<RetainedMemoryBudget> retainedBudget)
    : retainedBudget_(std::move(retainedBudget)) {}
GroundNavigationProvider::~GroundNavigationProvider() = default;
GroundNavigationProvider::GroundNavigationProvider(GroundNavigationProvider&&) noexcept = default;
GroundNavigationProvider&
GroundNavigationProvider::operator=(GroundNavigationProvider&&) noexcept = default;

bool GroundNavigationProvider::valid() const noexcept {
    return implementation_ && implementation_->mesh && implementation_->query;
}

PathResult
GroundNavigationProvider::findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    return findPathInternal(start, goal, options, true);
}
PathEstimate
GroundNavigationProvider::estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    PathResult result = findPathInternal(start, goal, options, false);
    const Vec3 endpoint = result.path.points.empty() ? start : result.path.points.back().position;
    // Independently rasterized tiles can disagree within one voxel. Keep those projections
    // eligible without admitting another navigable floor: two uncertainty intervals together
    // span at most half the baked body clearance.
    const float tolerance =
        implementation_ ? std::min(std::hypot(std::sqrt(2.0F) * implementation_->settings.cellSize,
                                              implementation_->settings.cellHeight),
                                   implementation_->settings.agentHeight * 0.25F)
                        : 0.0F;
    return {result.status,
            result.path.cost,
            endpoint,
            std::nullopt,
            std::move(result.message),
            tolerance};
}

const GroundField& GroundNavigationProvider::field() const noexcept {
    static const GroundField empty;
    return implementation_ ? implementation_->field : empty;
}

GroundBuildResult GroundNavigation::rasterize(const GeometryProvider& geometry,
                                              Aabb bounds,
                                              const GroundBuildSettings& settings) const {
    GroundNavigationProvider provider;
    return provider.build(geometry, bounds, settings);
}

} // namespace beyond_the_stars
