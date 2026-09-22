#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/streaming/chunk_world_assembler.h>
#include <beyond_the_stars/engine/streaming/navigation_residency.h>
#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/engine/streaming/residency_interest.h>
#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

namespace beyond_the_stars {
bool NavigationInvoker::valid() const noexcept {
    return id != 0 && position.finite() && velocity.finite() && std::isfinite(loadRadius)
           && std::isfinite(unloadRadius) && loadRadius >= 0.0F && unloadRadius >= loadRadius;
}

NavigationStreamingSystem::NavigationStreamingSystem(NavigationStreamingSettings settings,
                                                     std::shared_ptr<NavigationEventSink> events)
    : settings_(settings), events_(std::move(events)) {}

bool NavigationStreamingSystem::valid() const noexcept {
    return settings_.valid();
}

bool NavigationStreamingSystem::registerChunk(NavigationChunkDescriptor descriptor) {
    if (!valid() || !descriptor.valid())
        return false;
    const NavigationChunkId id = descriptor.id;
    bool inserted{};
    {
        std::lock_guard operationLock(operationMutex_);
        std::unique_lock lock(mutex_);
        inserted = descriptors_.emplace(descriptor.id, std::move(descriptor)).second;
        if (inserted)
            rebuildConnectivityLocked();
    }
    if (inserted && events_)
        events_->emit(NavigationChunkEvent{id, NavigationChunkEventPhase::registered, 0});
    return inserted;
}

bool NavigationStreamingSystem::unregisterChunk(NavigationChunkId id) {
    std::unique_lock operationLock(operationMutex_);
    std::shared_ptr<NavigationChunk> removed;
    {
        std::unique_lock lock(mutex_);
        const auto descriptor = descriptors_.find(id);
        if (descriptor == descriptors_.end())
            return false;
        if (const auto loaded = loaded_.find(id); loaded != loaded_.end()) {
            if (!publishLoadedWorldLocked(std::span{&id, 1}))
                return false;
            removed = loaded->second.chunk;
            loaded_.erase(loaded);
            ++unloadCount_;
        }
        descriptors_.erase(descriptor);
        rebuildConnectivityLocked();
    }
    const std::size_t volumeCount = removed ? removed->volumes().size() : 0;
    operationLock.unlock();
    if (events_) {
        if (removed)
            events_->emit(
                NavigationChunkEvent{id, NavigationChunkEventPhase::unloaded, volumeCount});
        events_->emit(
            NavigationChunkEvent{id, NavigationChunkEventPhase::unregistered, volumeCount});
    }
    return true;
}

std::optional<NavigationInvokerId>
NavigationStreamingSystem::addInvoker(Vec3 position, float loadRadius, float unloadRadius) {
    std::lock_guard operationLock(operationMutex_);
    std::unique_lock lock(mutex_);
    NavigationInvoker invoker{nextInvokerId_, position, loadRadius, unloadRadius};
    if (!invoker.valid() || nextInvokerId_ == std::numeric_limits<NavigationInvokerId>::max())
        return std::nullopt;
    ++nextInvokerId_;
    invokers_.emplace(invoker.id, invoker);
    return invoker.id;
}

bool NavigationStreamingSystem::updateInvoker(NavigationInvoker invoker) {
    if (!invoker.valid())
        return false;
    std::lock_guard operationLock(operationMutex_);
    std::unique_lock lock(mutex_);
    const auto found = invokers_.find(invoker.id);
    if (found == invokers_.end())
        return false;
    found->second = invoker;
    return true;
}

bool NavigationStreamingSystem::removeInvoker(NavigationInvokerId id) {
    std::lock_guard operationLock(operationMutex_);
    std::unique_lock lock(mutex_);
    return invokers_.erase(id) != 0;
}

bool NavigationStreamingSystem::configureResidency(NavigationResidencySettings settings) {
    if (!settings.valid())
        return false;
    std::lock_guard operationLock(operationMutex_);
    std::unique_lock lock(mutex_);
    residency_ = settings;
    return true;
}
bool NavigationStreamingSystem::setResidencyHint(std::uint64_t id, NavigationResidencyHint hint) {
    if (!hint.valid())
        return false;
    std::lock_guard operationLock(operationMutex_);
    std::unique_lock lock(mutex_);
    const auto found = descriptors_.find(id);
    if (found == descriptors_.end())
        return false;
    found->second.residency = hint;
    return true;
}
bool NavigationStreamingSystem::setInvokerVelocity(NavigationInvokerId id, Vec3 velocity) {
    if (!velocity.finite())
        return false;
    std::lock_guard operationLock(operationMutex_);
    std::unique_lock lock(mutex_);
    const auto found = invokers_.find(id);
    if (found == invokers_.end())
        return false;
    found->second.velocity = velocity;
    return true;
}

bool NavigationStreamingSystem::update() {
    if (!valid())
        return false;
    std::unique_lock operationLock(operationMutex_);
    std::vector<NavigationChunkEvent> emitted;
    std::vector<NavigationChunkId> unloads;
    std::vector<streaming_detail::ResidencyCandidate> loads;
    std::vector<streaming_detail::ResidencyCandidate> residents;
    std::size_t residentBytes{};
    {
        std::shared_lock lock(mutex_);
        residents.reserve(std::min(descriptors_.size(), settings_.maximumLoadedChunks));
        for (const auto& [id, descriptor] : descriptors_) {
            const auto loaded = loaded_.find(id);
            const bool isLoaded = loaded != loaded_.end();
            const auto priority = streaming_detail::residencyCandidate(descriptor.bounds,
                                                                       invokers_,
                                                                       isLoaded,
                                                                       id,
                                                                       descriptor.estimatedBytes,
                                                                       residency_,
                                                                       descriptor.residency);
            if (isLoaded) {
                if (priority) {
                    residents.push_back(*priority);
                    residentBytes += priority->bytes;
                } else {
                    unloads.push_back(id);
                }
            } else if (priority) {
                loads.push_back(*priority);
            }
        }
        std::ranges::sort(loads, {}, &streaming_detail::ResidencyCandidate::priority);
        std::ranges::sort(unloads);
        emitted.reserve(unloads.size() + loads.size() + residents.size());
    }

    if (!unloads.empty()) {
        std::unique_lock lock(mutex_);
        if (!publishLoadedWorldLocked(unloads))
            return false;
        for (const NavigationChunkId id : unloads) {
            const auto found = loaded_.find(id);
            if (found == loaded_.end())
                continue;
            const std::size_t volumeCount = found->second.chunk->volumes().size();
            loaded_.erase(found);
            ++unloadCount_;
            emitted.push_back({id, NavigationChunkEventPhase::unloaded, volumeCount});
        }
    }

    for (const auto& candidate : loads) {
        NavigationChunkDescriptor descriptor;
        {
            std::shared_lock lock(mutex_);
            descriptor = descriptors_.at(candidate.id);
        }
        const auto victims = streaming_detail::residencyVictims(residents,
                                                                candidate,
                                                                residentBytes,
                                                                settings_.maximumLoadedChunks,
                                                                settings_.memoryBudgetBytes,
                                                                residency_.evictUnderPressure);
        if (!victims)
            continue;
        std::shared_ptr<NavigationChunk> chunk;
        try {
            chunk = descriptor.loader();
        } catch (...) {
            chunk.reset();
        }
        if (!chunk || chunk->volumes().empty()) {
            std::unique_lock lock(mutex_);
            ++failedLoadCount_;
            emitted.push_back({descriptor.id, NavigationChunkEventPhase::loadFailed, 0});
            continue;
        }
        std::unique_lock lock(mutex_);
        if (loaded_.contains(descriptor.id)) {
            continue;
        }
        bool published{};
        try {
            // Stage bookkeeping before publishing: a map allocation must not orphan a world.
            loaded_.emplace(descriptor.id, LoadedChunk{chunk, descriptor.estimatedBytes});
            published = publishLoadedWorldLocked(*victims);
        } catch (...) {
            loaded_.erase(descriptor.id);
            throw;
        }
        if (!published) {
            loaded_.erase(descriptor.id);
            ++failedLoadCount_;
            emitted.push_back(
                {descriptor.id, NavigationChunkEventPhase::loadFailed, chunk->volumes().size()});
            continue;
        }
        for (const auto victim : *victims) {
            const auto count = loaded_.at(victim).chunk->volumes().size();
            residentBytes -= loaded_.at(victim).estimatedBytes;
            loaded_.erase(victim);
            ++unloadCount_;
            emitted.push_back({victim, NavigationChunkEventPhase::unloaded, count});
        }
        if (!victims->empty())
            std::erase_if(residents, [&](const auto& resident) {
                return std::ranges::find(*victims, resident.id) != victims->end();
            });
        residents.push_back(candidate);
        residentBytes += candidate.bytes;
        const std::size_t volumeCount = chunk->volumes().size();
        ++loadCount_;
        emitted.push_back({descriptor.id, NavigationChunkEventPhase::loaded, volumeCount});
    }
    operationLock.unlock();
    if (events_)
        for (const NavigationChunkEvent& event : emitted)
            events_->emit(event);
    return true;
}

void NavigationStreamingSystem::clear() {
    std::unique_lock operationLock(operationMutex_);
    std::vector<std::shared_ptr<NavigationChunk>> chunks;
    std::vector<NavigationChunkEvent> emitted;
    {
        std::unique_lock lock(mutex_);
        for (auto& [id, loaded] : loaded_) {
            emitted.push_back({id,
                               NavigationChunkEventPhase::unloaded,
                               loaded.chunk ? loaded.chunk->volumes().size() : 0});
            chunks.push_back(std::move(loaded.chunk));
        }
        loaded_.clear();
        descriptors_.clear();
        invokers_.clear();
        registeredChunkGraph_.clear();
    }
    registry_.clear();
    operationLock.unlock();
    if (events_)
        for (const NavigationChunkEvent& event : emitted)
            events_->emit(event);
}

bool NavigationStreamingSystem::loaded(NavigationChunkId id) const {
    std::shared_lock lock(mutex_);
    return loaded_.contains(id);
}

std::vector<NavigationChunkId> NavigationStreamingSystem::loadedChunkIds() const {
    std::shared_lock lock(mutex_);
    std::vector<NavigationChunkId> result;
    result.reserve(loaded_.size());
    for (const auto& [id, chunk] : loaded_) {
        static_cast<void>(chunk);
        result.push_back(id);
    }
    std::sort(result.begin(), result.end());
    return result;
}

NavigationStreamingStats NavigationStreamingSystem::stats() const {
    std::shared_lock lock(mutex_);
    std::size_t bytes{};
    for (const auto& [id, chunk] : loaded_) {
        static_cast<void>(id);
        bytes += chunk.estimatedBytes;
    }
    return {descriptors_.size(),
            loaded_.size(),
            registry_.volumeIds().size(),
            bytes,
            loadCount_,
            unloadCount_,
            failedLoadCount_};
}

NavigationRoute NavigationStreamingSystem::routeRegisteredChunks(Vec3 start, Vec3 goal) const {
    return registeredChunkGraph_.route(start, goal);
}

bool NavigationStreamingSystem::publishLoadedWorldLocked(
    std::span<const NavigationChunkId> excluded) {
    std::vector<std::shared_ptr<NavigationChunk>> chunks;
    chunks.reserve(loaded_.size());
    for (const auto& [id, loaded] : loaded_)
        if (std::find(excluded.begin(), excluded.end(), id) == excluded.end())
            chunks.push_back(loaded.chunk);
    const auto world = detail::assembleChunkWorld(chunks, settings_.maximumConnectionGap);
    return world && registry_.publishWorld(world->volumes, world->portals);
}

void NavigationStreamingSystem::rebuildConnectivityLocked() {
    std::vector<NavigationConnectivityNode> nodes;
    nodes.reserve(descriptors_.size());
    for (const auto& [id, descriptor] : descriptors_)
        nodes.push_back({id, descriptor.bounds});
    static_cast<void>(registeredChunkGraph_.rebuild(nodes, settings_.maximumConnectionGap));
}

} // namespace beyond_the_stars
