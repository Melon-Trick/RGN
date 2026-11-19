// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/regional_geometry_cache.h>
#include <rgn/support/shared_resource_allocator.h>
#include <limits>
#include <stdexcept>
#include <utility>

namespace rgn {
namespace {
using Status = SearchSourceStatus;

struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};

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

RegionalGeometryProduct construct(RegionalGeometryBuilder& builder,
                                  const RegionalGeometryKey& key,
                                  RegionalGeometryReservation reservation,
                                  WorkBudget& work,
                                  QuotaResource& memory) noexcept {
    RegionalGeometryProduct result{Status::invalid, {}};
    try {
        result = builder.build(key, reservation, work, memory);
        if (result.status == Status::ready) {
            const auto built = geometryRevision(result.geometry, key.domain);
            result.status = !valid(built)         ? Status::invalid
                            : built != key.region ? Status::stale
                                                  : Status::ready;
        }
    } catch (const QuotaResource::LimitExceeded&) {
        result.status = Status::memoryLimit;
    } catch (const std::bad_alloc&) {
        result.status = Status::allocationFailure;
    } catch (...) {
        result.status = Status::callbackFailure;
    }
    if (work.exhausted())
        result.status = Status::workLimit;
    else if (memory.exhausted())
        result.status = Status::memoryLimit;
    else if (memory.allocationFailed())
        result.status = Status::allocationFailure;
    if (result.status != Status::ready)
        result.geometry = std::monostate{};
    return result;
}
} // namespace

RegionalGeometryTask::RegionalGeometryTask(RegionalGeometryKey key,
                                           RegionalGeometryReservation reservation,
                                           std::size_t slot,
                                           std::uint64_t ticket,
                                           std::uint64_t maximumWork,
                                           std::shared_ptr<RegionalGeometryBuilder> builder)
    : key_(key), reservation_(reservation), slot_(slot), ticket_(ticket),
      builder_(std::move(builder)), work_(maximumWork),
      memory_(reservation.maximumResourceBytes, *std::pmr::new_delete_resource()) {}

void RegionalGeometryTask::run() noexcept {
    if (finished_)
        return;
    product_ = construct(*builder_, key_, reservation_, work_, memory_);
    finished_ = true;
}

struct RegionalGeometryCache::Entry {
    RegionalGeometryKey key{};
    std::size_t externalBytes{}, reservedBytes{};
    std::uint64_t ticket{};
    // Geometry releases all of its payload before the borrowed quota is destroyed.
    std::optional<QuotaResource> payload;
    RegionalGeometryData geometry;
    std::unique_ptr<RegionalGeometryTask> task;

    bool resident() const noexcept {
        return payload.has_value() || bool(task);
    }
    std::size_t bytes() const noexcept {
        return (payload ? payload->resident() : 0) + externalBytes;
    }
    const RegionalGeometryData& data() const noexcept {
        return task ? task->product_.geometry : geometry;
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
    const auto& data = entry->data();
    if (const auto* mesh = std::get_if<std::unique_ptr<GroundMesh>>(&data))
        return RegionalGeometryLease(std::shared_ptr<const GroundMesh>(entry, mesh->get()));
    const auto& volume = std::get<std::unique_ptr<Volume>>(data);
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

RegionalGeometryCache::RegionalGeometryCache(std::shared_ptr<QuotaResource> memory,
                                             std::size_t maximumEntries,
                                             RegionalGeometryRevisionView& revisions)
    : RegionalGeometryCache(std::move(memory), maximumEntries) {
    revisions_ = &revisions;
}

RegionalGeometryResidence RegionalGeometryCache::residence() const noexcept {
    const auto resident = memory_->resident() + externalBytes_;
    return {resident, std::max(peakBytes_, resident + reservedBytes_), reservedBytes_};
}

void RegionalGeometryCache::evict(Entry& entry) noexcept {
    entry.task.reset();
    entry.geometry = std::monostate{};
    entry.payload.reset();
    externalBytes_ -= entry.externalBytes;
    entry.externalBytes = 0;
}

RegionalGeometryFreshness RegionalGeometryCache::inspect(const RegionalGeometryKey& key,
                                                         WorkBudget& work) const noexcept {
    if (!valid(key.world) || !valid(key.region) || !valid(key.construction)
        || (key.domain != NavigationSourceDomain::ground
            && key.domain != NavigationSourceDomain::volume))
        return {Status::invalid};
    if (!revisions_)
        return {Status::ready};
    if (!work.consume(1))
        return {Status::workLimit};
    const auto freshness = revisions_->inspect(key, work);
    return work.exhausted() ? RegionalGeometryFreshness{Status::workLimit} : freshness;
}

RegionalGeometryCache::Selection RegionalGeometryCache::select(const RegionalGeometryKey& key,
                                                               WorkBudget& work) const noexcept {
    const auto freshness = inspect(key, work);
    if (freshness.status != Status::ready)
        return {freshness.status, {}, {}};
    // N fixed slots, O(N) charged lookups and O(1) scratch.
    std::optional<std::size_t> vacant;
    for (std::size_t index = 0; index < entries_.size(); ++index) {
        if (!work.consume(1))
            return {Status::workLimit, {}, {}};
        const auto& entry = entries_[index];
        if (!entry->resident() && entry->ticket == 0) {
            if (!vacant)
                vacant = index;
        } else if (entry->key == key) {
            if (entry->ticket != 0)
                return {Status::missingData, index, {}};
            if (geometryRevision(entry->data(), key.domain) != key.region)
                return {Status::stale, {}, {}};
            return {Status::ready, index, {}};
        }
    }
    return {Status::missingData, {}, vacant, true};
}

RegionalGeometryCache::Selection RegionalGeometryCache::claim(Selection location,
                                                              std::size_t requested,
                                                              bool allowEviction,
                                                              WorkBudget& work) noexcept {
    const auto ceiling = memory_->limit();
    const auto available = ceiling - residence().residentBytes - reservedBytes_;
    auto vacant = location.vacant;
    std::size_t inspected = 0;
    if (!vacant || requested > available) {
        if (!allowEviction)
            return {Status::memoryLimit, {}, {}};
        auto reclaimed = available;
        auto victim = nextVictim_;
        // Two charged O(N) passes, O(1) scratch. Pending reservations
        // and leased geometry are never eligible for eviction.
        while ((!vacant || requested > reclaimed) && inspected < entries_.size()) {
            if (!work.consume(1))
                return {Status::workLimit, {}, {}};
            const auto& entry = entries_[victim];
            if (entry->resident() && entry.use_count() == 1) {
                reclaimed += entry->bytes();
                if (!vacant)
                    vacant = victim;
            }
            ++inspected;
            victim = (victim + 1) % entries_.size();
        }
        if (!vacant || requested > reclaimed)
            return {Status::memoryLimit, {}, {}};
    }
    if (!work.consume(inspected) || !work.consume(1))
        return {Status::workLimit, {}, {}};
    while (inspected > 0) {
        auto& entry = entries_[nextVictim_];
        if (entry->resident() && entry.use_count() == 1)
            evict(*entry);
        nextVictim_ = (nextVictim_ + 1) % entries_.size();
        --inspected;
    }
    return {Status::ready, vacant, {}};
}

RegionalGeometryAcquisition RegionalGeometryCache::lookup(const RegionalGeometryKey& key,
                                                          WorkBudget& work) {
    if (busy_)
        return {Status::invalid, {}};
    busy_ = true;
    const Leave leave{busy_};
    const auto found = select(key, work);
    return found.status == Status::ready
               ? RegionalGeometryAcquisition{Status::ready, lease(entries_[*found.index]), true}
               : RegionalGeometryAcquisition{found.status, {}};
}

RegionalGeometryAcquisition RegionalGeometryCache::acquire(const RegionalGeometryKey& key,
                                                           RegionalGeometryReservation reservation,
                                                           RegionalGeometryBuilder& builder,
                                                           WorkBudget& work) {
    if (busy_)
        return {Status::invalid, {}};
    busy_ = true;
    const Leave leave{busy_};
    const auto found = select(key, work);
    if (found.status == Status::ready)
        return {Status::ready, lease(entries_[*found.index]), true};
    if (!found.buildable)
        return {found.status, {}};
    const auto ceiling = memory_->limit();
    if (reservation.maximumExternalBytes > ceiling
        || reservation.maximumResourceBytes > ceiling - reservation.maximumExternalBytes)
        return {Status::memoryLimit, {}};
    const auto room = claim(
        found, reservation.maximumResourceBytes + reservation.maximumExternalBytes, true, work);
    if (room.status != Status::ready)
        return {room.status, {}};
    auto& entry = entries_[*room.index];
    const auto occupied = residence().residentBytes + reservedBytes_;
    entry->payload.emplace(reservation.maximumResourceBytes, *memory_);
    entry->externalBytes = reservation.maximumExternalBytes;
    externalBytes_ += entry->externalBytes;
    auto product = construct(builder, key, reservation, work, *entry->payload);
    peakBytes_ =
        std::max(peakBytes_, occupied + entry->payload->peak() + reservation.maximumExternalBytes);
    if (product.status != Status::ready) {
        evict(*entry);
        return {product.status, {}};
    }
    entry->geometry = std::move(product.geometry);
    entry->key = key;
    return {Status::ready, lease(entry)};
}

RegionalGeometryCache::Submission
RegionalGeometryCache::reserve(const RegionalGeometryKey& key,
                               RegionalGeometryReservation reservation,
                               std::uint64_t maximumWork,
                               const std::shared_ptr<RegionalGeometryBuilder>& builder,
                               bool allowEviction,
                               WorkBudget& work) {
    if (busy_ || !builder)
        return {Status::invalid, {}};
    busy_ = true;
    const Leave leave{busy_};
    const auto found = select(key, work);
    if (found.status == Status::ready)
        return {Status::ready, {}, lease(entries_[*found.index])};
    if (!found.buildable)
        return {found.status, {}};
    auto available = memory_->limit();
    if (available < sizeof(RegionalGeometryTask))
        return {Status::memoryLimit, {}};
    available -= sizeof(RegionalGeometryTask);
    if (reservation.maximumExternalBytes > available
        || reservation.maximumResourceBytes > available - reservation.maximumExternalBytes)
        return {Status::memoryLimit, {}};
    if (nextTicket_ == std::numeric_limits<std::uint64_t>::max())
        return {Status::numericRange, {}};
    const auto bytes = sizeof(RegionalGeometryTask) + reservation.maximumResourceBytes
                       + reservation.maximumExternalBytes;
    const auto room = claim(found, bytes, allowEviction, work);
    if (room.status != Status::ready)
        return {room.status, {}};
    try {
        auto task = std::unique_ptr<RegionalGeometryTask>(new RegionalGeometryTask(
            key, reservation, *room.index, ++nextTicket_, maximumWork, builder));
        auto& entry = *entries_[*room.index];
        entry.key = key;
        entry.ticket = task->ticket();
        entry.reservedBytes = bytes;
        reservedBytes_ += bytes;
        peakBytes_ = residence().peakBytes;
        return {Status::ready, std::move(task)};
    } catch (const std::bad_alloc&) {
        return {Status::allocationFailure, {}};
    }
}

SearchSourceStatus RegionalGeometryCache::complete(std::unique_ptr<RegionalGeometryTask> task,
                                                   bool publish) noexcept {
    if (busy_ || !task || task->slot_ >= entries_.size())
        return Status::invalid;
    auto& entry = *entries_[task->slot_];
    if (entry.ticket != task->ticket_ || entry.key != task->key_)
        return Status::stale;
    busy_ = true;
    const Leave leave{busy_};
    const auto status = task->finished_ ? task->product_.status : Status::invalid;
    if (publish && status == Status::ready) {
        entry.externalBytes = sizeof(RegionalGeometryTask) + task->memory_.resident()
                              + task->reservation_.maximumExternalBytes;
        externalBytes_ += entry.externalBytes;
        entry.task = std::move(task);
    } else {
        task.reset();
    }
    reservedBytes_ -= std::exchange(entry.reservedBytes, 0);
    entry.ticket = 0;
    return status;
}

void RegionalGeometryCache::abandon(std::uint64_t ticket) noexcept {
    // Only after the executor has stopped and disposed of this work.
    for (const auto& entry : entries_) {
        if (entry->ticket == ticket) {
            reservedBytes_ -= std::exchange(entry->reservedBytes, 0);
            entry->ticket = 0;
            return;
        }
    }
}
} // namespace rgn
