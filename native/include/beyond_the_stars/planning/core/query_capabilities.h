#pragma once

#include <beyond_the_stars/planning/core/query_options.h>

#include <cstdint>
#include <initializer_list>

namespace beyond_the_stars {

/// Options are grouped only when they share one implementation and applicability condition.
/// Bit identities are stable across C++/C/Java. These describe one provider, not an entire world.
enum class QueryFeature : std::uint64_t {
    heuristic = 1ULL << 0U,
    heuristicWeight = 1ULL << 1U,
    connectivity = 1ULL << 2U,
    expansionBudget = 1ULL << 3U,
    partialPath = 1ULL << 4U,
    agentRadius = 1ULL << 5U,
    clearancePreference = 1ULL << 6U,
    fixedTraversalCost = 1ULL << 7U,
    slopeCost = 1ULL << 8U,
    actionCost = 1ULL << 9U,
    shortcut = 1ULL << 10U,
    subdivisionSmoothing = 1ULL << 11U,
    postProcessCostTolerance = 1ULL << 12U,
    corridorSampling = 1ULL << 13U,
    corridorCapture = 1ULL << 14U,
    trajectorySpeed = 1ULL << 15U,
    hierarchy = 1ULL << 16U,
    kinematicLimits = 1ULL << 17U,
    heuristicCallback = 1ULL << 18U,
    traversalCostCallback = 1ULL << 19U,
    filterCallback = 1ULL << 20U,
    observation = 1ULL << 21U,
    cancellation = 1ULL << 22U,
    deadline = 1ULL << 23U,
    scratchAdmission = 1ULL << 24U,
    genericPolicy = 1ULL << 25U,
    retainedFineRouting = 1ULL << 26U,
};
using QueryFeatures = std::uint64_t;
inline constexpr QueryFeatures allQueryFeatures = (1ULL << 27U) - 1U;
[[nodiscard]] constexpr QueryFeatures
queryFeatures(std::initializer_list<QueryFeature> features) noexcept {
    QueryFeatures result{};
    for (const auto feature : features)
        result |= static_cast<QueryFeatures>(feature);
    return result;
}

enum class QueryFeatureSupport : std::uint32_t {
    unknown,
    supported,
    adapted,
    unavailable,
};

[[nodiscard]] constexpr std::uint32_t
queryAlgorithms(std::initializer_list<SearchAlgorithm> algorithms) noexcept {
    std::uint32_t result{};
    for (const auto algorithm : algorithms) {
        const auto value = static_cast<unsigned>(algorithm);
        if (value <= static_cast<unsigned>(SearchAlgorithm::dijkstra))
            result |= 1U << value;
    }
    return result;
}

/// An adapted feature has provider-specific semantics documented by that adapter.
/// Unknown is deliberately distinct from unsupported, including for custom providers.
/// Capabilities do not replace validation of a particular world, body or request.
struct QueryCapabilities {
    std::uint32_t nativeAlgorithms{};
    std::uint32_t adaptedAlgorithms{};
    QueryFeatures supported{};
    QueryFeatures adapted{};
    QueryFeatures unavailable{};
    bool operator==(const QueryCapabilities&) const noexcept = default;

    [[nodiscard]] constexpr bool valid() const noexcept {
        constexpr auto algorithms =
            (1U << (static_cast<unsigned>(SearchAlgorithm::dijkstra) + 1U)) - 1U;
        return ((nativeAlgorithms | adaptedAlgorithms) & ~algorithms) == 0
               && (nativeAlgorithms & adaptedAlgorithms) == 0
               && ((supported | adapted | unavailable) & ~allQueryFeatures) == 0
               && (supported & adapted) == 0 && (supported & unavailable) == 0
               && (adapted & unavailable) == 0;
    }

    [[nodiscard]] constexpr QueryFeatureSupport support(QueryFeature feature) const noexcept {
        const auto bit = static_cast<QueryFeatures>(feature);
        if ((supported & bit) != 0)
            return QueryFeatureSupport::supported;
        if ((adapted & bit) != 0)
            return QueryFeatureSupport::adapted;
        if ((unavailable & bit) != 0)
            return QueryFeatureSupport::unavailable;
        return QueryFeatureSupport::unknown;
    }
    [[nodiscard]] constexpr QueryFeatureSupport support(SearchAlgorithm algorithm) const noexcept {
        const auto value = static_cast<unsigned>(algorithm);
        if (value > static_cast<unsigned>(SearchAlgorithm::dijkstra))
            return QueryFeatureSupport::unavailable;
        const auto bit = 1U << value;
        if ((nativeAlgorithms & bit) != 0)
            return QueryFeatureSupport::supported;
        if ((adaptedAlgorithms & bit) != 0)
            return QueryFeatureSupport::adapted;
        return nativeAlgorithms == 0 && adaptedAlgorithms == 0 ? QueryFeatureSupport::unknown
                                                               : QueryFeatureSupport::unavailable;
    }
};

} // namespace beyond_the_stars
