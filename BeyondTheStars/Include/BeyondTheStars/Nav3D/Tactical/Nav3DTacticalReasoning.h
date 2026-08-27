#pragma once

#include <BeyondTheStars/Nav3D/Tactical/Nav3DTacticalDataConverter.h>

namespace beyond_the_stars {

enum class VisibilityPreference { ignore, preferVisible, preferHidden };

struct TacticalQuery {
    Vec3 origin{};
    std::vector<Vec3> observers;
    VisibilityPreference visibility{VisibilityPreference::preferHidden};
    float distanceWeight{1.0F};
    float visibilityWeight{1.0F};
    float spaceWeight{0.25F};
    std::size_t maximumResults{8};
};

struct TacticalCandidate {
    std::uint32_t region{};
    Vec3 position{};
    float score{};
    std::size_t visibleObserverCount{};
};

class Nav3DTacticalReasoning final {
public:
    [[nodiscard]] TacticalBuildResult build(
        const Volume& volume, const TacticalBuildSettings& settings = {}) const {
        return Nav3DTacticalDataConverter{}.build(volume, settings);
    }
    [[nodiscard]] std::vector<TacticalCandidate> findBest(
        const Volume& volume, const TacticalData& data,
        const TacticalQuery& query) const;
};

using TacticalReasoning = Nav3DTacticalReasoning;

} // namespace beyond_the_stars
