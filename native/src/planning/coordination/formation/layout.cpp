#include <beyond_the_stars/planning/coordination/formation_layout.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <new>
#include <numbers>
#include <stdexcept>
#include <vector>

#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_failure.h"
#include "beyond_the_stars/planning/core/query_options.h"

namespace beyond_the_stars::formation_detail {
using Failure = query_detail::QueryFailure;
std::vector<NavigationFormationSlot> generateLayout(std::size_t count,
                                                    float bodyRadius,
                                                    const NavigationTransform& frame,
                                                    const NavigationFormationSettings& config,
                                                    const QueryControl& execution,
                                                    NavigationFormationResult& output) {

    if (count > config.maximumSlots)
        throw Failure{PathStatus::budgetExceeded};
    const double spacing =
        std::max(double(config.spacing), 2 * double(bodyRadius) + double(config.clearanceMargin));
    const auto n = count;
    output.shape = config.shape;
    auto widthColumns = n;
    if (config.corridorWidth > 0) {
        const double available = double(config.corridorWidth) - 2 * double(bodyRadius);
        if (available < 0)
            throw Failure{PathStatus::noPath};
        const double fits = std::floor(available / spacing) + 1;
        if (fits < double(n))
            widthColumns = static_cast<std::size_t>(fits);
    }
    std::size_t desiredColumns = config.shape == NavigationFormationShape::column ? 1
                                 : config.shape == NavigationFormationShape::grid
                                     ? std::min(n, config.columns)
                                     : n;
    auto selectedColumns = std::min(desiredColumns, widthColumns);
    // Non-rectangular shapes switch to a bounded-width grid when necessary.
    const double circleRadius = n > 1 ? spacing / (2 * std::sin(std::numbers::pi / double(n))) : 0;
    const double shapeWidth = config.shape == NavigationFormationShape::circle ? 2 * circleRadius
                              : config.shape == NavigationFormationShape::wedge
                                  ? 2 * std::ceil(double(n - 1) / 2) * spacing
                                  : double(desiredColumns - 1) * spacing;
    if (config.corridorWidth > 0
        && shapeWidth + 2 * double(bodyRadius) > double(config.corridorWidth)) {
        output.narrowed = true;
        output.shape = selectedColumns == 1 ? NavigationFormationShape::column
                                            : NavigationFormationShape::grid;
    }
    output.columns = output.shape == NavigationFormationShape::grid     ? selectedColumns
                     : output.shape == NavigationFormationShape::column ? 1
                     : output.shape == NavigationFormationShape::line   ? n
                                                                        : 0;
    const auto selected = layoutAlgorithm(output.shape);
    if (!selected)
        throw Failure{PathStatus::invalidRequest};
    const LayoutDimensions dimensions{n, selectedColumns, spacing, circleRadius};
    std::vector<NavigationFormationSlot> generated;
    generated.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        check(config, execution, output);
        const auto [x, y] = selected(i, dimensions);
        if (!std::isfinite(x) || !std::isfinite(y)
            || std::abs(x) > double(std::numeric_limits<float>::max())
            || std::abs(y) > double(std::numeric_limits<float>::max()))
            throw Failure{PathStatus::invalidRequest};
        const auto position = frame.transformPoint({float(x), float(y), 0});
        if (!position.finite())
            throw Failure{PathStatus::invalidRequest};
        generated.push_back({i + 1, position, bodyRadius});
    }
    return generated;
}
} // namespace beyond_the_stars::formation_detail

namespace beyond_the_stars {
NavigationFormationLayout generateFormationLayout(std::size_t count,
                                                  float radius,
                                                  const NavigationTransform& frame,
                                                  const NavigationFormationSettings& settings,
                                                  const QueryControl& execution) {
    NavigationFormationLayout result;
    result.shape = settings.shape;
    if (!count || !std::isfinite(radius) || radius < 0 || !frame.valid() || !settings.valid()
        || settings.shape == NavigationFormationShape::custom)
        return result;
    if (count > settings.maximumAgents || count > settings.maximumSlots) {
        result.status = PathStatus::budgetExceeded;
        return result;
    }
    NavigationFormationResult diagnostics;
    try {
        result.slots = formation_detail::generateLayout(
            count, radius, frame, settings, execution, diagnostics);
        result.status = PathStatus::success;
    } catch (const query_detail::QueryFailure& error) {
        result.status = error.status;
    } catch (const std::bad_alloc&) {
        result.status = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        result.status = PathStatus::budgetExceeded;
    }
    result.shape = diagnostics.shape;
    result.columns = diagnostics.columns;
    result.evaluations = diagnostics.evaluations;
    result.narrowed = diagnostics.narrowed;
    return result;
}
} // namespace beyond_the_stars
