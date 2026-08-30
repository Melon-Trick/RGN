#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/providers/navigation_transition_generator.h>
#include <beyond_the_stars/navigation/runtime/navigation_streaming_system.h>
#include <beyond_the_stars/navigation/runtime/surface_navigation_runtime.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {
float distanceToBounds(Vec3 point, const Aabb& bounds) {
    return distance(point, bounds.closestPoint(point));
}
} // namespace
bool SurfaceTileDescriptor::valid() const noexcept {
    return id != 0 && bounds.valid() && static_cast<bool>(loader) && build.valid();
}
bool SurfaceNavigationRuntimeSettings::valid() const noexcept {
    return maximumLoadedTiles > 0 && memoryBudgetBytes > 0 && transitions.valid();
}
struct SurfaceNavigationRuntime::Implementation {
    struct Loaded {
        std::shared_ptr<SurfaceNavigationProvider> provider;
        NavProviderId providerId{};
        std::size_t bytes{};
    };
    explicit Implementation(SurfaceNavigationRuntimeSettings selected) : settings(selected) {}
    mutable std::mutex mutex;
    SurfaceNavigationRuntimeSettings settings;
    std::unordered_map<SurfaceTileId, SurfaceTileDescriptor> descriptors;
    std::unordered_map<SurfaceTileId, Loaded> loaded;
    std::unordered_map<NavigationInvokerId, NavigationInvoker> invokers;
    MultiDomainPlanner planner;
    NavigationInvokerId nextInvoker{1};
    std::uint64_t loads{}, unloads{}, rebuilds{}, failed{};
};
SurfaceNavigationRuntime::SurfaceNavigationRuntime(SurfaceNavigationRuntimeSettings settings) {
    if (settings.valid())
        implementation_ = std::make_unique<Implementation>(settings);
}
SurfaceNavigationRuntime::~SurfaceNavigationRuntime() = default;
SurfaceNavigationRuntime::SurfaceNavigationRuntime(SurfaceNavigationRuntime&&) noexcept = default;
SurfaceNavigationRuntime&
SurfaceNavigationRuntime::operator=(SurfaceNavigationRuntime&&) noexcept = default;
bool SurfaceNavigationRuntime::registerTile(SurfaceTileDescriptor descriptor) {
    if (!implementation_ || !descriptor.valid())
        return false;
    std::lock_guard lock(implementation_->mutex);
    return implementation_->descriptors.emplace(descriptor.id, std::move(descriptor)).second;
}
bool SurfaceNavigationRuntime::unregisterTile(SurfaceTileId id) {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutex);
    const auto loaded = implementation_->loaded.find(id);
    if (loaded != implementation_->loaded.end()) {
        implementation_->planner.unregisterProvider(loaded->second.providerId);
        implementation_->loaded.erase(loaded);
        ++implementation_->unloads;
    }
    return implementation_->descriptors.erase(id) != 0;
}
std::optional<NavigationInvokerId>
SurfaceNavigationRuntime::addInvoker(Vec3 position, float loadRadius, float unloadRadius) {
    if (!implementation_ || !position.finite() || !std::isfinite(loadRadius)
        || !std::isfinite(unloadRadius) || loadRadius < 0.0F || unloadRadius < loadRadius
        || implementation_->nextInvoker == std::numeric_limits<NavigationInvokerId>::max())
        return std::nullopt;
    std::lock_guard lock(implementation_->mutex);
    const auto id = implementation_->nextInvoker++;
    implementation_->invokers.emplace(id,
                                      NavigationInvoker{id, position, loadRadius, unloadRadius});
    return id;
}
bool SurfaceNavigationRuntime::updateInvoker(NavigationInvoker invoker) {
    if (!implementation_ || !invoker.valid())
        return false;
    std::lock_guard lock(implementation_->mutex);
    const auto found = implementation_->invokers.find(invoker.id);
    if (found == implementation_->invokers.end())
        return false;
    found->second = invoker;
    return true;
}
bool SurfaceNavigationRuntime::removeInvoker(NavigationInvokerId id) {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutex);
    return implementation_->invokers.erase(id) != 0;
}
bool SurfaceNavigationRuntime::update() {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutex);
    std::vector<SurfaceTileId> unload;
    for (const auto& [id, value] : implementation_->loaded) {
        const auto& descriptor = implementation_->descriptors.at(id);
        const bool retained = std::ranges::any_of(implementation_->invokers, [&](const auto& pair) {
            return distanceToBounds(pair.second.position, descriptor.bounds)
                   <= pair.second.unloadRadius;
        });
        if (!retained)
            unload.push_back(id);
    }
    for (const auto id : unload) {
        implementation_->planner.unregisterProvider(implementation_->loaded.at(id).providerId);
        implementation_->loaded.erase(id);
        ++implementation_->unloads;
    }
    struct Candidate {
        SurfaceTileId id{};
        float distance{};
    };
    std::vector<Candidate> candidates;
    for (const auto& [id, descriptor] : implementation_->descriptors) {
        if (implementation_->loaded.contains(id))
            continue;
        float nearest = std::numeric_limits<float>::infinity();
        for (const auto& [invokerId, invoker] : implementation_->invokers) {
            (void)invokerId;
            nearest = std::min(nearest, distanceToBounds(invoker.position, descriptor.bounds));
        }
        if (std::ranges::any_of(implementation_->invokers, [&](const auto& pair) {
                return distanceToBounds(pair.second.position, descriptor.bounds)
                       <= pair.second.loadRadius;
            }))
            candidates.push_back({id, nearest});
    }
    std::ranges::sort(candidates, {}, &Candidate::distance);
    std::size_t bytes{};
    for (const auto& [id, loaded] : implementation_->loaded) {
        (void)id;
        bytes += loaded.bytes;
    }
    for (const auto candidate : candidates) {
        if (implementation_->loaded.size() >= implementation_->settings.maximumLoadedTiles)
            break;
        const auto& descriptor = implementation_->descriptors.at(candidate.id);
        if (descriptor.estimatedBytes
            > implementation_->settings.memoryBudgetBytes
                  - std::min(bytes, implementation_->settings.memoryBudgetBytes))
            continue;
        const auto geometry = descriptor.loader();
        auto provider = std::make_shared<SurfaceNavigationProvider>();
        if (!geometry || !provider->build(*geometry, descriptor.build)) {
            ++implementation_->failed;
            continue;
        }
        const auto providerId = implementation_->planner.registerProvider(provider);
        if (!providerId) {
            ++implementation_->failed;
            continue;
        }
        implementation_->loaded.emplace(
            candidate.id, Implementation::Loaded{provider, *providerId, descriptor.estimatedBytes});
        bytes += descriptor.estimatedBytes;
        ++implementation_->loads;
    }
    static_cast<void>(NavigationTransitionGenerator::generate(
        implementation_->planner, implementation_->settings.transitions));
    return true;
}
bool SurfaceNavigationRuntime::rebuildTile(SurfaceTileId id, const GeometryProvider& geometry) {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutex);
    const auto loaded = implementation_->loaded.find(id);
    const auto descriptor = implementation_->descriptors.find(id);
    if (loaded == implementation_->loaded.end() || descriptor == implementation_->descriptors.end())
        return false;
    auto replacement = std::make_shared<SurfaceNavigationProvider>();
    if (!replacement->build(geometry, descriptor->second.build)) {
        ++implementation_->failed;
        return false;
    }
    const auto providerId = implementation_->planner.registerProvider(replacement);
    if (!providerId) {
        ++implementation_->failed;
        return false;
    }
    implementation_->planner.unregisterProvider(loaded->second.providerId);
    loaded->second.provider = std::move(replacement);
    loaded->second.providerId = *providerId;
    ++implementation_->rebuilds;
    static_cast<void>(NavigationTransitionGenerator::generate(
        implementation_->planner, implementation_->settings.transitions));
    return true;
}
void SurfaceNavigationRuntime::clear() {
    if (!implementation_)
        return;
    std::lock_guard lock(implementation_->mutex);
    implementation_->planner.clear();
    implementation_->loaded.clear();
    implementation_->descriptors.clear();
    implementation_->invokers.clear();
}
PathResult
SurfaceNavigationRuntime::findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!implementation_)
        return {PathStatus::invalidRequest, {}, "invalid surface runtime"};
    std::lock_guard lock(implementation_->mutex);
    return implementation_->planner.findPath(start, goal, options).query;
}
std::optional<SurfaceProjectionResult> SurfaceNavigationRuntime::project(Vec3 point) const {
    if (!implementation_)
        return std::nullopt;
    std::lock_guard lock(implementation_->mutex);
    std::optional<SurfaceProjectionResult> best;
    for (const auto& [id, loaded] : implementation_->loaded) {
        (void)id;
        const auto candidate = loaded.provider->project(point);
        if (candidate && (!best || candidate->distance < best->distance))
            best = candidate;
    }
    return best;
}
std::shared_ptr<const SurfaceNavigationProvider>
SurfaceNavigationRuntime::tile(SurfaceTileId id) const {
    if (!implementation_)
        return {};
    std::lock_guard lock(implementation_->mutex);
    const auto found = implementation_->loaded.find(id);
    return found == implementation_->loaded.end() ? nullptr : found->second.provider;
}
SurfaceNavigationRuntimeStats SurfaceNavigationRuntime::stats() const {
    if (!implementation_)
        return {};
    std::lock_guard lock(implementation_->mutex);
    std::size_t bytes{};
    for (const auto& [id, loaded] : implementation_->loaded) {
        (void)id;
        bytes += loaded.bytes;
    }
    return {implementation_->descriptors.size(),
            implementation_->loaded.size(),
            bytes,
            implementation_->loads,
            implementation_->unloads,
            implementation_->rebuilds,
            implementation_->failed};
}
} // namespace beyond_the_stars
