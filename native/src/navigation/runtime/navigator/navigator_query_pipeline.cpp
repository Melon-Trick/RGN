#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_query_filter.h>
#include <beyond_the_stars/navigation/runtime/navigation_modifier_system.h>
#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>
#include <beyond_the_stars/navigation/runtime/navigator/navigator_query_pipeline.h>
#include <beyond_the_stars/navigation/runtime/volume_registry.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars::runtime_detail {

NavigatorQueryPipeline::NavigatorQueryPipeline(VolumeRegistry& registry,
                                               NavigationQueryScheduler& scheduler,
                                               NavigationModifierSystem* modifiers) noexcept
    : registry_(&registry), scheduler_(&scheduler), modifiers_(modifiers) {}

bool NavigatorQueryPipeline::valid() const noexcept {
    return registry_ && scheduler_ && scheduler_->valid();
}

std::optional<NavigatorQuerySubmission>
NavigatorQueryPipeline::submit(Vec3 start, Vec3 goal, NavigatorQueryParameters parameters) const {
    if (!valid() || !start.finite() || !goal.finite())
        return std::nullopt;

    auto snapshot = registry_->captureSnapshot();
    if (!snapshot || snapshot->volumeCount() == 0)
        return std::nullopt;

    QueryOptions options = std::move(parameters.options);
    options.traversal.agentRadius = std::max(options.traversal.agentRadius, parameters.agentRadius);

    std::uint64_t modifierRevision{};
    if (modifiers_) {
        auto modifierSnapshot = modifiers_->snapshot();
        modifierRevision = modifierSnapshot->revision();
        auto modifierFilter = std::make_shared<NavigationModifierQueryFilter>(
            std::move(modifierSnapshot), parameters.usage);
        if (!modifierFilter->valid())
            return std::nullopt;

        if (options.policies.queryFilter) {
            options.policies.queryFilter = std::make_shared<NavigationCompositeQueryFilter>(
                std::vector<std::shared_ptr<const NavigationQueryFilter>>{
                    options.policies.queryFilter, std::move(modifierFilter)});
        } else {
            options.policies.queryFilter = std::move(modifierFilter);
        }
    }

    AsyncNavigationQuery query;
    query.snapshot = snapshot;
    query.start = start;
    query.goal = goal;
    query.options = std::move(options);
    query.maximumInterVolumeGap = parameters.maximumInterVolumeGap;
    query.priority = parameters.priority;
    query.maximumRuntime = parameters.maximumRuntime;

    auto handle = scheduler_->submit(std::move(query));
    if (!handle.valid())
        return std::nullopt;
    return NavigatorQuerySubmission{std::move(handle), std::move(snapshot), modifierRevision};
}

bool NavigatorQueryPipeline::snapshotCurrent(
    const std::shared_ptr<const NavigationSnapshot>& snapshot) const {
    if (!snapshot || !registry_ || registry_->generation() != snapshot->generation())
        return false;
    for (const auto& manifest : snapshot->manifest()) {
        const auto current = registry_->volume(manifest.id);
        if (!current || current->revision() != manifest.revision)
            return false;
    }
    return true;
}

bool NavigatorQueryPipeline::pathAffected(const Path& path, std::uint64_t modifierRevision) const {
    return modifiers_ && modifiers_->pathAffected(path, modifierRevision);
}

} // namespace beyond_the_stars::runtime_detail
