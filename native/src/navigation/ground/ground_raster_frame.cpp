#include <rgn/navigation/ground/build/ground_raster_frame.h>
#include <rgn/navigation/ground/build/ground_build_configuration.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>

#include <cmath>
#include <limits>

namespace rgn::ground::build_detail {
namespace {

// Both outer columns are ledges, independent of the configured climb/radius.
constexpr int boundaryCellCount = 2;

// Distinct raster cells require a step at least as large as adjacent binary32 spacing.
// This is an encoding condition, not a world tolerance. Checking origin and extrema
// bounds every intermediate lattice index/product to binary64's exact integer range.
bool resolves(float value, float step) noexcept {
    const float infinity = std::numeric_limits<float>::infinity();
    return static_cast<double>(step) >= static_cast<double>(std::nextafter(value, infinity))
                                           - static_cast<double>(value)
           && static_cast<double>(step) >= static_cast<double>(value)
                                              - static_cast<double>(std::nextafter(value, -infinity));
}

bool aligned(float value, float origin, float step, bool lower, float& output) noexcept {
    if (!resolves(value, step) || !resolves(origin, step))
        return false;
    const double relative = (static_cast<double>(value) - static_cast<double>(origin))
                            / static_cast<double>(step);
    double index = lower ? std::floor(relative) : std::ceil(relative);
    const auto reconstruct = [&] {
        const double world = std::fma(index, static_cast<double>(step), static_cast<double>(origin));
        if (!std::isfinite(world)
            || std::abs(world) > static_cast<double>(std::numeric_limits<float>::max()))
            return false;
        output = static_cast<float>(world);
        return true;
    };
    if (!reconstruct())
        return false;
    // A rounded division can choose the inward adjacent boundary. One integer correction
    // suffices under the spacing precondition; never introduce an epsilon or change step.
    if ((lower && output > value) || (!lower && output < value)) {
        index += lower ? -1.0 : 1.0;
        if (!reconstruct())
            return false;
    }
    return lower ? output <= value : output >= value;
}

} // namespace

// Prepare each requested resolution separately. O(1) time/space, no allocation/callback.
// Preserve raw-grid/scalar refusals before enclosure, then charge the enclosed grid to
// the same cell quota. Boundary cells are ledges: a raw dimension <=2 has no interior
// surface (ground_builder_filters.cpp); padding must not manufacture a coarse route.
RasterBuildBounds prepareRasterBounds(Aabb raw, RasterFrame frame, const GroundBuildSettings& settings) noexcept {
    RasterBuildBounds result{raw, settings.cellSize, GroundBuildStatus::invalidInput};
    if (!raw.valid() || !prepareBuildSettings(settings))
        return result;
    const auto original = prepareRasterGrid(raw, settings);
    result.status = original.status;
    if (result.status != GroundBuildStatus::success)
        return result;
    if (original.width <= boundaryCellCount || original.depth <= boundaryCellCount) {
        result.status = GroundBuildStatus::emptySurface;
        return result;
    }
    Aabb bounds = raw;
    if (!aligned(raw.min.x, frame.x, settings.cellSize, true, bounds.min.x)
        || !aligned(raw.min.y, frame.y, settings.cellSize, true, bounds.min.y)
        || !aligned(raw.max.x, frame.x, settings.cellSize, false, bounds.max.x)
        || !aligned(raw.max.y, frame.y, settings.cellSize, false, bounds.max.y)
        || !bounds.valid()) {
        result.status = GroundBuildStatus::invalidInput;
        return result;
    }
    const double limit = maximumRasterEnclosureCellSteps * static_cast<double>(settings.cellSize);
    if (static_cast<double>(raw.min.x) - static_cast<double>(bounds.min.x) > limit
        || static_cast<double>(raw.min.y) - static_cast<double>(bounds.min.y) > limit
        || static_cast<double>(bounds.max.x) - static_cast<double>(raw.max.x) > limit
        || static_cast<double>(bounds.max.y) - static_cast<double>(raw.max.y) > limit) {
        result.status = GroundBuildStatus::invalidInput;
        return result;
    }
    result.bounds = bounds;
    result.status = prepareRasterGrid(bounds, settings).status;
    return result;
}

} // namespace rgn::ground::build_detail
