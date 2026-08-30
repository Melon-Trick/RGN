#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_query_filter.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace beyond_the_stars {

NavigationCompositeQueryFilter::NavigationCompositeQueryFilter(
    std::vector<std::shared_ptr<const NavigationQueryFilter>> filters)
    : filters_(std::move(filters)) {}

bool NavigationCompositeQueryFilter::valid() const noexcept {
    return !filters_.empty()
           && std::all_of(filters_.begin(), filters_.end(), [](const auto& filter) {
                  return filter != nullptr;
              });
}

bool NavigationCompositeQueryFilter::allow(const Volume& volume,
                                           Int3 from,
                                           Int3 to) const noexcept {
    return valid() && std::all_of(filters_.begin(), filters_.end(), [&](const auto& filter) {
               return filter->allow(volume, from, to);
           });
}

float NavigationCompositeQueryFilter::costMultiplier(const Volume& volume,
                                                     Int3 from,
                                                     Int3 to) const noexcept {
    if (!valid())
        return std::numeric_limits<float>::infinity();
    float result = 1.0F;
    for (const auto& filter : filters_) {
        const float multiplier = filter->costMultiplier(volume, from, to);
        if (!std::isfinite(multiplier) || multiplier < 1.0F)
            return std::numeric_limits<float>::infinity();
        result *= multiplier;
        if (!std::isfinite(result))
            return std::numeric_limits<float>::infinity();
    }
    return result;
}

} // namespace beyond_the_stars
