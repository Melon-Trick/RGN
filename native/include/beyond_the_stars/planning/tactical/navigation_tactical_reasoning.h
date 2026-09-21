#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/planning/tactical/navigation_tactical_data_converter.h>

namespace beyond_the_stars {

/// Desired line-of-sight relationship between candidates and observers.
enum class VisibilityPreference {
    ignore,
    preferVisible,
    preferHidden
};

/// Weighted candidate-ranking request.
struct TacticalQuery {
    Vec3 origin{};
    std::vector<Vec3> observers;
    VisibilityPreference visibility{static_cast<VisibilityPreference>(
        configuration::defaults::planning::tacticalQuery::visibility)};
    float distanceWeight{configuration::defaults::planning::tacticalQuery::distanceWeight};
    float visibilityWeight{configuration::defaults::planning::tacticalQuery::visibilityWeight};
    float spaceWeight{configuration::defaults::planning::tacticalQuery::spaceWeight};
    std::size_t maximumResults{configuration::defaults::planning::tacticalQuery::maximumResults};
    [[nodiscard]] bool valid() const noexcept;
};

/// Ranked tactical position and scoring diagnostics.
struct TacticalCandidate {
    std::uint32_t region{};
    Vec3 position{};
    float score{};
    std::size_t visibleObserverCount{};
};

/// Engine-neutral tactical build and position-ranking façade.
class NavigationTacticalReasoning final {
public:
    /// Builds revision-bound tactical data from @p volume.
    [[nodiscard]] TacticalBuildResult build(const Volume& volume,
                                            const TacticalBuildSettings& settings = {}) const {
        return NavigationTacticalDataConverter{}.build(volume, settings);
    }
    [[nodiscard]] std::vector<TacticalCandidate>
    findBest(const Volume& volume, const TacticalData& data, const TacticalQuery& query) const;
};

/// Concise compatibility alias for NavigationTacticalReasoning.
using TacticalReasoning = NavigationTacticalReasoning;

} // namespace beyond_the_stars
