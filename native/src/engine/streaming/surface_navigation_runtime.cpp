#include <beyond_the_stars/engine/streaming/navigation_residency.h>
#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/engine/streaming/residency_interest.h>
#include <beyond_the_stars/engine/streaming/surface_navigation_runtime.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>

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
bool SurfaceTileDescriptor::valid() const noexcept {
    return id != 0 && bounds.valid() && static_cast<bool>(loader) && build.valid()
           && residency.valid();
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
    explicit Implementation(SurfaceNavigationRuntimeSettings selected)
        : settings(selected), planner(selected.transitions) {}
    mutable std::mutex mutex;
    SurfaceNavigationRuntimeSettings settings;
    NavigationResidencySettings residency;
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
bool SurfaceNavigationRuntime::configureResidency(NavigationResidencySettings settings) {
    if (!implementation_ || !settings.valid())
        return false;
    std::lock_guard lock(implementation_->mutex);
    implementation_->residency = settings;
    return true;
}
bool SurfaceNavigationRuntime::setResidencyHint(std::uint64_t id, NavigationResidencyHint hint) {
    if (!implementation_ || !hint.valid())
        return false;
    std::lock_guard lock(implementation_->mutex);
    const auto found = implementation_->descriptors.find(id);
    if (found == implementation_->descriptors.end())
        return false;
    found->second.residency = hint;
    return true;
}
bool SurfaceNavigationRuntime::setInvokerVelocity(NavigationInvokerId id, Vec3 velocity) {
    if (!implementation_ || !velocity.finite())
        return false;
    std::lock_guard lock(implementation_->mutex);
    const auto found = implementation_->invokers.find(id);
    if (found == implementation_->invokers.end())
        return false;
    found->second.velocity = velocity;
    return true;
}

bool SurfaceNavigationRuntime::update() {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutex);
    std::vector<SurfaceTileId> unload;
    std::vector<streaming_detail::ResidencyCandidate> residents;
    residents.reserve(std::min(implementation_->descriptors.size(),
                               implementation_->settings.maximumLoadedTiles));
    std::size_t residentBytes{};
    for (const auto& [id, value] : implementation_->loaded) {
        const auto& descriptor = implementation_->descriptors.at(id);
        const auto retained = streaming_detail::residencyCandidate(descriptor.bounds,
                                                                   implementation_->invokers,
                                                                   true,
                                                                   id,
                                                                   value.bytes,
                                                                   implementation_->residency,
                                                                   descriptor.residency);
        if (!retained)
            unload.push_back(id);
        else {
            residents.push_back(*retained);
            residentBytes += retained->bytes;
        }
    }
    std::ranges::sort(unload);
    for (const auto id : unload) {
        implementation_->planner.unregisterProvider(implementation_->loaded.at(id).providerId);
        implementation_->loaded.erase(id);
        ++implementation_->unloads;
    }
    std::vector<streaming_detail::ResidencyCandidate> candidates;
    for (const auto& [id, descriptor] : implementation_->descriptors) {
        if (implementation_->loaded.contains(id))
            continue;
        const auto nearest = streaming_detail::residencyCandidate(descriptor.bounds,
                                                                  implementation_->invokers,
                                                                  false,
                                                                  id,
                                                                  descriptor.estimatedBytes,
                                                                  implementation_->residency,
                                                                  descriptor.residency);
        if (nearest)
            candidates.push_back(*nearest);
    }
    std::ranges::sort(candidates, {}, &streaming_detail::ResidencyCandidate::priority);
    for (const auto candidate : candidates) {
        const auto& descriptor = implementation_->descriptors.at(candidate.id);
        const auto victims =
            streaming_detail::residencyVictims(residents,
                                               candidate,
                                               residentBytes,
                                               implementation_->settings.maximumLoadedTiles,
                                               implementation_->settings.memoryBudgetBytes,
                                               implementation_->residency.evictUnderPressure);
        if (!victims)
            continue;
        std::shared_ptr<const GeometryProvider> geometry;
        try {
            geometry = descriptor.loader();
        } catch (...) {
            ++implementation_->failed;
            continue;
        }
        auto provider = std::make_shared<SurfaceNavigationProvider>();
        if (!geometry || !provider->build(*geometry, descriptor.build)) {
            ++implementation_->failed;
            continue;
        }
        std::optional<NavProviderId> providerId;
        try {
            // Allocate bookkeeping first, then publish addition and removals in one transaction.
            implementation_->loaded.emplace(
                candidate.id, Implementation::Loaded{provider, 0, descriptor.estimatedBytes});
            auto transaction = implementation_->planner.beginGraphTransaction();
            providerId = implementation_->planner.registerProvider(provider);
            if (providerId) {
                for (const auto victim : *victims)
                    implementation_->planner.unregisterProvider(
                        implementation_->loaded.at(victim).providerId);
                transaction.commit();
            }
        } catch (...) {
            implementation_->loaded.erase(candidate.id);
            throw;
        }
        if (!providerId) {
            implementation_->loaded.erase(candidate.id);
            ++implementation_->failed;
            continue;
        }
        implementation_->loaded.at(candidate.id).providerId = *providerId;
        for (const auto victim : *victims) {
            residentBytes -= implementation_->loaded.at(victim).bytes;
            implementation_->loaded.erase(victim);
            ++implementation_->unloads;
        }
        if (!victims->empty())
            std::erase_if(residents, [&](const auto& resident) {
                return std::ranges::find(*victims, resident.id) != victims->end();
            });
        residents.push_back(candidate);
        residentBytes += candidate.bytes;
        ++implementation_->loads;
    }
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
