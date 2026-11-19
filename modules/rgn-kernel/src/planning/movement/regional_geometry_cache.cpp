// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/regional_geometry_cache.h>
#include <rgn/support/shared_resource_allocator.h>
#include <stdexcept>

namespace rgn {
namespace {
using Status = SearchSourceStatus;

QuotaResource* exclusiveQuota(const std::shared_ptr<QuotaResource>& memory) {
    if (!memory || memory->resident() != 0)
        throw std::invalid_argument("Regional geometry requires an empty, dedicated quota");
    return memory.get();
}

bool valid(SourceRevision revision) noexcept {
    return revision.identity != 0 && revision.revision != 0;
}

SourceRevision geometryRevision(const RegionalGeometryData& data,
                                NavigationSourceDomain domain) noexcept {
    if (domain == NavigationSourceDomain::ground) {
        const auto* mesh = std::get_if<std::unique_ptr<GroundMesh>>(&data);
        return mesh && *mesh ? (*mesh)->revision() : SourceRevision{};
    }
    const auto* volume = std::get_if<std::unique_ptr<Volume>>(&data);
    return volume && *volume ? (*volume)->revision() : SourceRevision{};
}
} // namespace

struct RegionalGeometryCache::Entry {
    RegionalGeometryKey key{};
    std::size_t externalBytes{};
    // Geometry releases all of its payload before the borrowed quota is destroyed.
    std::optional<QuotaResource> payload;
    RegionalGeometryData geometry;

    std::size_t bytes() const noexcept {
        return payload ? payload->resident() + externalBytes : 0;
    }
};

const GroundMesh* RegionalGeometryLease::ground() const noexcept {
    const auto* mesh = std::get_if<std::shared_ptr<const GroundMesh>>(&geometry_);
    return mesh ? mesh->get() : nullptr;
}

const Volume* RegionalGeometryLease::volume() const noexcept {
    const auto* volume = std::get_if<std::shared_ptr<const Volume>>(&geometry_);
    return volume ? volume->get() : nullptr;
}

RegionalGeometryLease RegionalGeometryCache::lease(const std::shared_ptr<Entry>& entry) noexcept {
    if (const auto* mesh = std::get_if<std::unique_ptr<GroundMesh>>(&entry->geometry))
        return RegionalGeometryLease(std::shared_ptr<const GroundMesh>(entry, mesh->get()));
    const auto& volume = std::get<std::unique_ptr<Volume>>(entry->geometry);
    return RegionalGeometryLease(std::shared_ptr<const Volume>(entry, volume.get()));
}

RegionalGeometryCache::RegionalGeometryCache(std::shared_ptr<QuotaResource> memory,
                                             std::size_t maximumEntries)
    : memory_(std::move(memory)), entries_(exclusiveQuota(memory_)) {
    // Fixed control capacity. Every slot and shared ownership block is
    // charged before accepting providers; acquiring a lease allocates nothing.
    entries_.reserve(maximumEntries);
    while (entries_.size() < maximumEntries)
        entries_.push_back(std::allocate_shared<Entry>(SharedResourceAllocator<Entry>(memory_)));
    peakBytes_ = memory_->resident();
}

RegionalGeometryResidence RegionalGeometryCache::residence() const noexcept {
    const auto resident = memory_->resident() + externalBytes_;
    return {resident, std::max(peakBytes_, resident)};
}

void RegionalGeometryCache::evict(Entry& entry) noexcept {
    entry.geometry = std::monostate{};
    entry.payload.reset();
    externalBytes_ -= entry.externalBytes;
    entry.externalBytes = 0;
}

RegionalGeometryAcquisition RegionalGeometryCache::acquire(const RegionalGeometryKey& key,
                                                           RegionalGeometryReservation reservation,
                                                           RegionalGeometryBuilder& builder,
                                                           WorkBudget& work) {
    if (busy_ || !valid(key.world) || !valid(key.region) || !valid(key.construction)
        || (key.domain != NavigationSourceDomain::ground
            && key.domain != NavigationSourceDomain::volume))
        return {Status::invalid, {}};
    busy_ = true;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{busy_};

    // N fixed slots, O(N) charged lookups and O(1) scratch. The hit path
    // creates one alias and performs no geometry build or allocation.
    std::optional<std::size_t> vacant;
    for (std::size_t index = 0; index < entries_.size(); ++index) {
        if (!work.consume(1))
            return {Status::workLimit, {}};
        const auto& entry = entries_[index];
        if (!entry->payload) {
            if (!vacant)
                vacant = index;
        } else if (entry->key == key) {
            if (geometryRevision(entry->geometry, key.domain) != key.region)
                return {Status::stale, {}};
            return {Status::ready, lease(entry), true};
        }
    }
    const auto ceiling = memory_->limit();
    if (reservation.maximumExternalBytes > ceiling
        || reservation.maximumResourceBytes > ceiling - reservation.maximumExternalBytes)
        return {Status::memoryLimit, {}};
    const auto requested = reservation.maximumResourceBytes + reservation.maximumExternalBytes;
    const auto available = ceiling - residence().residentBytes;
    std::size_t inspected = 0;
    if (!vacant || requested > available) {
        auto reclaimed = available;
        auto victim = nextVictim_;
        // Prove room in a read-only pass before dropping any resident entry.
        // Circular pressure order is deterministic, with at most N inspections
        // and N evictions, O(1) scratch, and explicit work for both passes.
        while ((!vacant || requested > reclaimed) && inspected < entries_.size()) {
            if (!work.consume(1))
                return {Status::workLimit, {}};
            const auto& entry = entries_[victim];
            if (entry->payload && entry.use_count() == 1) {
                reclaimed += entry->bytes();
                if (!vacant)
                    vacant = victim;
            }
            ++inspected;
            victim = (victim + 1) % entries_.size();
        }
        if (!vacant || requested > reclaimed)
            return {Status::memoryLimit, {}};
    }
    if (!work.consume(inspected) || !work.consume(1))
        return {Status::workLimit, {}};
    while (inspected > 0) {
        auto& entry = entries_[nextVictim_];
        if (entry->payload && entry.use_count() == 1)
            evict(*entry);
        nextVictim_ = (nextVictim_ + 1) % entries_.size();
        --inspected;
    }
    auto& entry = entries_[*vacant];
    const auto residentBefore = residence().residentBytes;
    entry->payload.emplace(reservation.maximumResourceBytes, *memory_);
    entry->externalBytes = reservation.maximumExternalBytes;
    externalBytes_ += entry->externalBytes;
    Status status;
    try {
        auto product = builder.build(key, reservation, work, *entry->payload);
        status = product.status;
        if (status == Status::ready) {
            const auto built = geometryRevision(product.geometry, key.domain);
            status = !valid(built)         ? Status::invalid
                     : built != key.region ? Status::stale
                                           : Status::ready;
        }
        if (status == Status::ready)
            entry->geometry = std::move(product.geometry);
    } catch (const QuotaResource::LimitExceeded&) {
        status = Status::memoryLimit;
    } catch (const std::bad_alloc&) {
        status = Status::allocationFailure;
    } catch (...) {
        status = Status::callbackFailure;
    }
    if (work.exhausted())
        status = Status::workLimit;
    else if (entry->payload->exhausted())
        status = Status::memoryLimit;
    else if (entry->payload->allocationFailed())
        status = Status::allocationFailure;
    peakBytes_ = std::max(
        peakBytes_, residentBefore + entry->payload->peak() + reservation.maximumExternalBytes);
    if (status != Status::ready) {
        evict(*entry);
        return {status, {}};
    }
    entry->key = key;
    return {Status::ready, lease(entry)};
}
} // namespace rgn
