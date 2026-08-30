#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_query_filter.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars {

using NavigationModifierId = std::uint64_t;
using NavigationUsageFlags = std::uint32_t;
inline constexpr NavigationUsageFlags allNavigationUsageFlags = ~NavigationUsageFlags{};

struct NavigationUsagePolicy {
    NavigationUsageFlags allowed{allNavigationUsageFlags};
    NavigationUsageFlags required{};
    NavigationUsageFlags blocked{};

    [[nodiscard]] bool valid() const noexcept {
        return (required & blocked) == 0 && (required & ~allowed) == 0;
    }
};

struct NavigationModifierVolume {
    NavigationModifierId id{};
    Aabb bounds{};
    float costMultiplier{1.0F};
    NavigationUsageFlags usageFlags{};
    bool enabled{true};

    [[nodiscard]] bool valid() const noexcept;
};

struct NavigationModifierChange {
    std::uint64_t revision{};
    Aabb bounds{};
};

class NavigationModifierSnapshot final {
public:
    [[nodiscard]] std::uint64_t revision() const noexcept {
        return revision_;
    }
    [[nodiscard]] const std::vector<NavigationModifierVolume>& volumes() const noexcept {
        return volumes_;
    }
    [[nodiscard]] NavigationUsageFlags usageAt(Vec3 position) const noexcept;
    [[nodiscard]] float costMultiplierAt(Vec3 position) const noexcept;

private:
    friend class NavigationModifierSystem;
    NavigationModifierSnapshot(std::uint64_t revision,
                               std::vector<NavigationModifierVolume> volumes);

    std::uint64_t revision_{};
    std::vector<NavigationModifierVolume> volumes_;
    float spatialCellSize_{1.0F};
    std::unordered_map<Int3, std::vector<std::size_t>, Int3Hash> spatialIndex_;
    std::vector<std::size_t> globalVolumes_;
};

class NavigationModifierQueryFilter final : public NavigationQueryFilter {
public:
    NavigationModifierQueryFilter(std::shared_ptr<const NavigationModifierSnapshot> snapshot,
                                  NavigationUsagePolicy policy = {});

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool allow(const Volume& volume, Int3 from, Int3 to) const noexcept override;
    [[nodiscard]] float
    costMultiplier(const Volume& volume, Int3 from, Int3 to) const noexcept override;

private:
    std::shared_ptr<const NavigationModifierSnapshot> snapshot_;
    NavigationUsagePolicy policy_;
};

class NavigationModifierSystem final {
public:
    explicit NavigationModifierSystem(std::size_t maximumChangeHistory = 4'096);

    [[nodiscard]] std::optional<NavigationModifierId> add(NavigationModifierVolume volume);
    bool update(NavigationModifierVolume volume);
    bool remove(NavigationModifierId id);
    void clear();

    [[nodiscard]] std::optional<NavigationModifierVolume> modifier(NavigationModifierId id) const;
    [[nodiscard]] std::vector<NavigationModifierVolume> modifiers() const;
    [[nodiscard]] std::shared_ptr<const NavigationModifierSnapshot> snapshot() const;
    [[nodiscard]] std::uint64_t revision() const noexcept;
    [[nodiscard]] bool pathAffected(const Path& path, std::uint64_t sinceRevision) const;

private:
    void recordChange(Aabb bounds);

    const std::size_t maximumChangeHistory_;
    mutable std::shared_mutex mutex_;
    std::vector<NavigationModifierVolume> volumes_;
    std::vector<NavigationModifierChange> changes_;
    NavigationModifierId nextId_{1};
    std::uint64_t revision_{1};
};

} // namespace beyond_the_stars
