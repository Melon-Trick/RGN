#include <BeyondTheStars/Navigation/Runtime/NavigationStreamingSystem.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>

namespace beyond_the_stars {
namespace {

float distanceToBox(Vec3 point, const Aabb& box) noexcept {
    return distance(point, box.closestPoint(point));
}

} // namespace

bool NavigationInvoker::valid() const noexcept {
    return id != 0 && position.finite() && std::isfinite(loadRadius) &&
           std::isfinite(unloadRadius) && loadRadius >= 0.0F &&
           unloadRadius >= loadRadius;
}

NavigationStreamingSystem::NavigationStreamingSystem(
    NavigationStreamingSettings settings)
    : settings_(settings) {}

bool NavigationStreamingSystem::valid() const noexcept { return settings_.valid(); }

bool NavigationStreamingSystem::registerChunk(
    NavigationChunkDescriptor descriptor) {
    if (!valid() || !descriptor.valid()) return false;
    std::lock_guard operationLock(operationMutex_);
    std::unique_lock lock(mutex_);
    const bool inserted = descriptors_.emplace(
        descriptor.id, std::move(descriptor)).second;
    if (inserted) rebuildConnectivityLocked();
    return inserted;
}

bool NavigationStreamingSystem::unregisterChunk(NavigationChunkId id) {
    std::lock_guard operationLock(operationMutex_);
    std::shared_ptr<NavigationDataChunk> removed;
    {
        std::unique_lock lock(mutex_);
        const auto descriptor = descriptors_.find(id);
        if (descriptor == descriptors_.end()) return false;
        descriptors_.erase(descriptor);
        rebuildConnectivityLocked();
        if (const auto loaded = loaded_.find(id); loaded != loaded_.end()) {
            removed = std::move(loaded->second.chunk);
            loaded_.erase(loaded);
            ++unloadCount_;
        }
    }
    if (removed)
        for (const auto& volume : removed->navigationData())
            static_cast<void>(registry_.unregisterVolume(volume->id()));
    return true;
}

std::optional<NavigationInvokerId> NavigationStreamingSystem::addInvoker(
    Vec3 position, float loadRadius, float unloadRadius) {
    std::lock_guard operationLock(operationMutex_);
    std::unique_lock lock(mutex_);
    NavigationInvoker invoker{nextInvokerId_, position, loadRadius, unloadRadius};
    if (!invoker.valid() || nextInvokerId_ ==
            std::numeric_limits<NavigationInvokerId>::max()) return std::nullopt;
    ++nextInvokerId_;
    invokers_.emplace(invoker.id, invoker);
    return invoker.id;
}

bool NavigationStreamingSystem::updateInvoker(NavigationInvoker invoker) {
    if (!invoker.valid()) return false;
    std::lock_guard operationLock(operationMutex_);
    std::unique_lock lock(mutex_);
    const auto found = invokers_.find(invoker.id);
    if (found == invokers_.end()) return false;
    found->second = invoker;
    return true;
}

bool NavigationStreamingSystem::removeInvoker(NavigationInvokerId id) {
    std::lock_guard operationLock(operationMutex_);
    std::unique_lock lock(mutex_);
    return invokers_.erase(id) != 0;
}

bool NavigationStreamingSystem::update() {
    if (!valid()) return false;
    std::lock_guard operationLock(operationMutex_);
    std::vector<NavigationChunkId> unloads;
    std::vector<NavigationChunkDescriptor> loads;
    {
        std::shared_lock lock(mutex_);
        std::unordered_map<NavigationChunkId, bool> wanted;
        wanted.reserve(descriptors_.size());
        for (const auto& [id, descriptor] : descriptors_) {
            const bool isLoaded = loaded_.contains(id);
            bool chunkWanted{};
            for (const auto& [invokerId, invoker] : invokers_) {
                static_cast<void>(invokerId);
                const float radius = isLoaded ? invoker.unloadRadius : invoker.loadRadius;
                if (distanceToBox(invoker.position, descriptor.bounds) <= radius) {
                    chunkWanted = true;
                    break;
                }
            }
            wanted.emplace(id, chunkWanted);
            if (!chunkWanted && isLoaded) unloads.push_back(id);
        }
        std::size_t projectedCount = loaded_.size() - unloads.size();
        std::size_t projectedBytes{};
        for (const auto& [id, loaded] : loaded_)
            if (wanted[id]) projectedBytes += loaded.estimatedBytes;
        for (const auto& [id, descriptor] : descriptors_) {
            if (!wanted[id] || loaded_.contains(id)) continue;
            if (projectedCount < settings_.maximumLoadedChunks &&
                descriptor.estimatedBytes <= settings_.memoryBudgetBytes -
                    std::min(projectedBytes, settings_.memoryBudgetBytes)) {
                loads.push_back(descriptor);
                projectedBytes += descriptor.estimatedBytes;
                ++projectedCount;
            }
        }
    }

    for (const NavigationChunkId id : unloads) {
        std::shared_ptr<NavigationDataChunk> chunk;
        {
            std::unique_lock lock(mutex_);
            const auto found = loaded_.find(id);
            if (found == loaded_.end()) continue;
            chunk = std::move(found->second.chunk);
            loaded_.erase(found);
            ++unloadCount_;
        }
        for (const auto& volume : chunk->navigationData())
            static_cast<void>(registry_.unregisterVolume(volume->id()));
    }

    for (const auto& descriptor : loads) {
        std::shared_ptr<NavigationDataChunk> chunk;
        try { chunk = descriptor.loader(); } catch (...) { chunk.reset(); }
        if (!chunk || chunk->navigationData().empty()) {
            std::unique_lock lock(mutex_);
            ++failedLoadCount_;
            continue;
        }
        std::vector<VolumeId> registered;
        bool accepted = true;
        for (const auto& volume : chunk->navigationData()) {
            if (!registry_.registerVolume(volume)) {
                accepted = false;
                break;
            }
            registered.push_back(volume->id());
        }
        if (!accepted) {
            for (const VolumeId id : registered)
                static_cast<void>(registry_.unregisterVolume(id));
            std::unique_lock lock(mutex_);
            ++failedLoadCount_;
            continue;
        }
        std::unique_lock lock(mutex_);
        if (loaded_.contains(descriptor.id)) {
            lock.unlock();
            for (const VolumeId id : registered)
                static_cast<void>(registry_.unregisterVolume(id));
            continue;
        }
        loaded_.emplace(descriptor.id,
                        LoadedChunk{std::move(chunk), descriptor.estimatedBytes});
        ++loadCount_;
    }
    return true;
}

void NavigationStreamingSystem::clear() {
    std::lock_guard operationLock(operationMutex_);
    std::vector<std::shared_ptr<NavigationDataChunk>> chunks;
    {
        std::unique_lock lock(mutex_);
        for (auto& [id, loaded] : loaded_) {
            static_cast<void>(id);
            chunks.push_back(std::move(loaded.chunk));
        }
        loaded_.clear();
        descriptors_.clear();
        invokers_.clear();
        connectivityGraph_.clear();
    }
    registry_.clear();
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
    return {descriptors_.size(), loaded_.size(), registry_.volumeIds().size(),
            bytes, loadCount_, unloadCount_, failedLoadCount_};
}

void NavigationStreamingSystem::rebuildConnectivityLocked() {
    std::vector<NavigationConnectivityNode> nodes;
    nodes.reserve(descriptors_.size());
    for (const auto& [id, descriptor] : descriptors_)
        nodes.push_back({id, descriptor.bounds, {}});
    static_cast<void>(connectivityGraph_.rebuild(
        nodes, settings_.maximumConnectionGap));
}

} // namespace beyond_the_stars
