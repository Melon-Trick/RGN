#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathTraversalCostCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <shared_mutex>
#include <vector>

namespace beyond_the_stars {

using NavAreaId = std::uint64_t;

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

enum class NavAction : std::uint8_t {
    none,
    openDoor,
    climb,
    swim,
    enterVent,
    takeCover,
    jump,
    land,
    changeGravity,
    teleport,
    count,
};

[[nodiscard]] constexpr std::uint32_t semanticBit(NavSemantic semantic) noexcept {
    return std::uint32_t{1} << static_cast<std::uint8_t>(semantic);
}

struct NavAreaMetadata {
    NavSemantic semantic{NavSemantic::none};
    NavAction action{NavAction::none};
    float traversalCostMultiplier{1.0F};
    std::int32_t priority{};
    bool blocked{};
    std::uint64_t userData{};

    [[nodiscard]] bool valid() const noexcept;
};

struct NavAreaMatch {
    NavAreaId id{};
    Aabb bounds{};
    NavAreaMetadata metadata{};
};

struct NavigationPathAnnotation {
    std::size_t pathPointIndex{};
    NavAreaMatch area{};
};

class NavigationSemanticLayer final {
public:
    [[nodiscard]] std::optional<NavAreaId> addArea(
        Aabb bounds, NavAreaMetadata metadata);
    bool updateArea(NavAreaId id, Aabb bounds, NavAreaMetadata metadata);
    bool removeArea(NavAreaId id);
    void clear();

    [[nodiscard]] std::optional<NavAreaMatch> area(NavAreaId id) const;
    [[nodiscard]] std::optional<NavAreaMatch> resolve(Vec3 position) const;
    [[nodiscard]] std::vector<NavAreaMatch> areas() const;
    [[nodiscard]] std::vector<NavigationPathAnnotation> annotate(const Path& path) const;
    [[nodiscard]] std::uint64_t revision() const noexcept;

private:
    mutable std::shared_mutex mutex_;
    std::vector<NavAreaMatch> areas_;
    NavAreaId nextId_{1};
    std::uint64_t revision_{1};
};

struct NavigationSemanticPolicySettings {
    std::uint32_t allowedSemanticsMask{0xFFFFFFFFU};
    bool allowBlockedAreas{};
};

class NavigationSemanticPolicy final : public NavigationQueryFilter,
                                  public NavigationPathTraversalCostCalculator {
public:
    explicit NavigationSemanticPolicy(
        const NavigationSemanticLayer& layer,
        NavigationSemanticPolicySettings settings = {}) noexcept
        : layer_(&layer), settings_(settings) {}

    [[nodiscard]] bool allow(
        const Volume& volume, Int3 from, Int3 to) const noexcept override;
    [[nodiscard]] float cost(
        const Volume& volume, Int3 from, Int3 to) const noexcept override;

private:
    const NavigationSemanticLayer* layer_{};
    NavigationSemanticPolicySettings settings_{};
};

} // namespace beyond_the_stars
