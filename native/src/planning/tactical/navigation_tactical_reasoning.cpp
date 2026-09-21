#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/tactical/navigation_tactical_data_converter.h>
#include <beyond_the_stars/planning/tactical/navigation_tactical_reasoning.h>
#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace beyond_the_stars {

bool TacticalQuery::valid() const noexcept {
    return maximumResults > 0 && origin.finite() && std::isfinite(distanceWeight)
           && std::isfinite(visibilityWeight) && std::isfinite(spaceWeight)
           && (visibility == VisibilityPreference::ignore
               || visibility == VisibilityPreference::preferVisible
               || visibility == VisibilityPreference::preferHidden)
           && std::all_of(
               observers.begin(), observers.end(), [](Vec3 observer) { return observer.finite(); });
}

std::vector<TacticalCandidate> NavigationTacticalReasoning::findBest(
    const Volume& volume, const TacticalData& data, const TacticalQuery& query) const {
    if (data.volume != volume.id() || data.volumeRevision != volume.revision() || !query.valid())
        return {};
    std::vector<TacticalCandidate> candidates;
    candidates.reserve(data.regions.size());
    const float maximumDistance = std::max(volume.navigationBounds().size().length(), 1.0F);
    std::size_t largest{};
    for (const auto& region : data.regions)
        largest = std::max(largest, region.voxelCount);
    for (const auto& region : data.regions) {
        std::size_t visible{};
        for (const Vec3 observer : query.observers)
            visible += static_cast<std::size_t>(
                NavigationRaycaster::lineOfSight(volume, region.center, observer));
        const float distanceScore =
            1.0F - std::clamp(distance(query.origin, region.center) / maximumDistance, 0.0F, 1.0F);
        const float visibleFraction =
            query.observers.empty()
                ? 0.0F
                : static_cast<float>(visible) / static_cast<float>(query.observers.size());
        float visibilityScore = 0.5F;
        if (query.visibility == VisibilityPreference::preferVisible)
            visibilityScore = visibleFraction;
        if (query.visibility == VisibilityPreference::preferHidden)
            visibilityScore = 1.0F - visibleFraction;
        const float spaceScore =
            largest == 0 ? 0.0F
                         : static_cast<float>(region.voxelCount) / static_cast<float>(largest);
        candidates.push_back({region.id,
                              region.center,
                              query.distanceWeight * distanceScore
                                  + query.visibilityWeight * visibilityScore
                                  + query.spaceWeight * spaceScore,
                              visible});
    }
    std::stable_sort(candidates.begin(), candidates.end(), [](const auto& lhs, const auto& rhs) {
        if (lhs.score != rhs.score)
            return lhs.score > rhs.score;
        return lhs.region < rhs.region;
    });
    if (candidates.size() > query.maximumResults)
        candidates.resize(query.maximumResults);
    return candidates;
}

} // namespace beyond_the_stars
