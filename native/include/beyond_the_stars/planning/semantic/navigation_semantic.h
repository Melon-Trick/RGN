#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/search/navigation_path_traversal_cost_calculator.h>
#include <beyond_the_stars/planning/search/navigation_query_filter.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <utility>
#include <vector>

namespace beyond_the_stars {

/// Stable identity assigned to a semantic navigation area.
using NavAreaId = std::uint64_t;

/// Built-in descriptive categories; applications may combine semantics with custom usage flags.
enum class NavSemantic : std::uint8_t {
    none,
    door,
    stairs,
    water,
    road,
    air,
    vent,
    cover,
    danger,
    restricted,
};

/// Returns the mask bit corresponding to @p semantic.
[[nodiscard]] constexpr std::uint32_t semanticBit(NavSemantic semantic) noexcept {
    return std::uint32_t{1} << static_cast<std::uint8_t>(semantic);
}

/// Traversal semantics, action and cost attached to an area.
struct NavAreaMetadata {
    NavSemantic semantic{NavSemantic::none};
    NavAction action;
    float traversalCostMultiplier{1.0F};
    std::int32_t priority{};
    bool blocked{};
    std::uint64_t userData{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Resolved area identity, bounds and metadata.
struct NavAreaMatch {
    NavAreaId id{};
    Aabb bounds{};
    NavAreaMetadata metadata{};
};

/// Semantic area associated with one discrete path point.
struct NavigationPathAnnotation {
    std::size_t pathPointIndex{};
    NavAreaMatch area{};
};

/// Thread-safe, revisioned store of overlapping semantic areas.
class NavigationSemanticLayer final {
public:
    /// Adds an area and returns its generated identifier.
    [[nodiscard]] std::optional<NavAreaId> addArea(Aabb bounds, NavAreaMetadata metadata);
    bool updateArea(NavAreaId id, Aabb bounds, NavAreaMetadata metadata);
    bool removeArea(NavAreaId id);
    void clear();

    [[nodiscard]] std::optional<NavAreaMatch> area(NavAreaId id) const;
    [[nodiscard]] std::optional<NavAreaMatch> resolve(Vec3 position) const;
    [[nodiscard]] std::vector<NavAreaMatch> areas() const;
    [[nodiscard]] std::vector<NavigationPathAnnotation> annotate(const Path& path) const;
    [[nodiscard]] std::uint64_t revision() const noexcept;
    /// Copies one coherent generation; later edits never affect the returned capture.
    [[nodiscard]] std::shared_ptr<const NavigationSemanticLayer> snapshot() const;

private:
    mutable std::shared_mutex mutex_;
    std::vector<NavAreaMatch> areas_;
    NavAreaId nextId_{1};
    std::uint64_t revision_{1};
};

/// Semantic admission mask and blocked-area override.
struct NavigationSemanticPolicySettings {
    std::uint32_t allowedSemanticsMask{0xFFFFFFFFU};
    bool allowBlockedAreas{};
};

/// Destination-sampled filter/cost shared by every domain. The borrowed constructor retains
/// historical live-layer behavior; use a snapshot for queued or concurrent queries.
class NavigationSemanticPolicy final : public NavigationQueryFilter,
                                       public NavigationPathTraversalCostCalculator,
                                       public NavigationQueryPolicy {
public:
    explicit NavigationSemanticPolicy(const NavigationSemanticLayer& layer,
                                      NavigationSemanticPolicySettings settings = {}) noexcept
        : layer_(&layer), settings_(settings) {}
    explicit NavigationSemanticPolicy(std::shared_ptr<const NavigationSemanticLayer> layer,
                                      NavigationSemanticPolicySettings settings = {}) noexcept
        : owner_(std::move(layer)), layer_(owner_.get()), settings_(settings) {}

    [[nodiscard]] bool allow(const Volume& volume, Int3 from, Int3 to) const noexcept override;
    [[nodiscard]] float cost(const Volume& volume, Int3 from, Int3 to) const noexcept override;
    [[nodiscard]] QueryPolicyOperations operations() const noexcept override;
    [[nodiscard]] float evaluate(const QueryPolicyContext& context) const override;

private:
    [[nodiscard]] bool allowed(Vec3 point) const;
    [[nodiscard]] float multiplier(Vec3 point) const;
    std::shared_ptr<const NavigationSemanticLayer> owner_;
    const NavigationSemanticLayer* layer_{};
    NavigationSemanticPolicySettings settings_{};
};

} // namespace beyond_the_stars
