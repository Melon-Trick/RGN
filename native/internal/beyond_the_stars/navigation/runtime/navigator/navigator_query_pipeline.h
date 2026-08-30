#pragma once

#include <beyond_the_stars/navigation/runtime/navigation_modifier_system.h>
#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>
#include <beyond_the_stars/navigation/runtime/volume_registry.h>

#include <chrono>
#include <memory>
#include <optional>

namespace beyond_the_stars::runtime_detail {

struct NavigatorQueryParameters {
    QueryOptions options;
    NavigationUsagePolicy usage;
    float maximumInterVolumeGap{};
    float agentRadius{};
    int priority{};
    std::chrono::milliseconds maximumRuntime{};
};

struct NavigatorQuerySubmission {
    NavigationQueryHandle handle;
    std::shared_ptr<const NavigationSnapshot> snapshot;
    std::uint64_t modifierRevision{};
};

class NavigatorQueryPipeline final {
public:
    NavigatorQueryPipeline(VolumeRegistry& registry,
                           NavigationQueryScheduler& scheduler,
                           NavigationModifierSystem* modifiers) noexcept;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::optional<NavigatorQuerySubmission>
    submit(Vec3 start, Vec3 goal, NavigatorQueryParameters parameters) const;
    [[nodiscard]] bool
    snapshotCurrent(const std::shared_ptr<const NavigationSnapshot>& snapshot) const;
    [[nodiscard]] bool pathAffected(const Path& path, std::uint64_t modifierRevision) const;

private:
    VolumeRegistry* registry_{};
    NavigationQueryScheduler* scheduler_{};
    NavigationModifierSystem* modifiers_{};
};

} // namespace beyond_the_stars::runtime_detail
