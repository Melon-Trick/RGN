// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "resources.h"
#include "../search_query.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <cfenv>
#include <limits>

namespace {
using namespace rgn;
using namespace rgn_java;
using search_wire::SourceScope;
using Status = VolumeStatus;
constexpr std::pair<uint32_t, Status> statuses[]{
    {rgnVolumeReady, Status::ready},
    {rgnVolumeOutside, Status::outside},
    {rgnVolumeInvalidInput, Status::invalidInput},
    {rgnVolumeInvalidSettings, Status::invalidSettings},
    {rgnVolumeNumericRange, Status::numericRange},
    {rgnVolumeWorkLimit, Status::workLimit},
    {rgnVolumeCellLimit, Status::cellLimit},
    {rgnVolumeTemporaryMemoryLimit, Status::temporaryMemoryLimit},
    {rgnVolumeRetainedMemoryLimit, Status::retainedMemoryLimit},
    {rgnVolumeAllocationFailure, Status::allocationFailure},
    {rgnVolumeResourceFailure, Status::resourceFailure},
    {rgnVolumeCallbackFailure, Status::callbackFailure},
    {rgnVolumeStale, Status::stale},
    {rgnVolumeStopped, Status::stopped},
    {rgnVolumeMissingData, Status::missingData},
    {rgnVolumeUnsupported, Status::unsupported}};
std::optional<Status> detail(uint32_t code) noexcept {
    for (const auto& [wireValue, value] : statuses)
        if (wireValue == code)
            return value;
    return {};
}
Status callbackStatus(RgnStatus code) noexcept {
    switch (code) {
        case rgnReady:
            return Status::ready;
        case rgnWorkLimit:
            return Status::workLimit;
        case rgnMemoryLimit:
            return Status::temporaryMemoryLimit;
        case rgnAllocationFailure:
            return Status::allocationFailure;
        case rgnNumericRange:
            return Status::numericRange;
        case rgnMissingData:
            return Status::missingData;
        case rgnUnsupported:
            return Status::unsupported;
        case rgnStale:
            return Status::stale;
        case rgnCancelled:
            return Status::stopped;
        default:
            return Status::callbackFailure;
    }
}
Status scopedStatus(SearchSourceStatus value) noexcept {
    switch (value) {
        case SearchSourceStatus::ready:
            return Status::ready;
        case SearchSourceStatus::workLimit:
            return Status::workLimit;
        case SearchSourceStatus::memoryLimit:
            return Status::temporaryMemoryLimit;
        case SearchSourceStatus::allocationFailure:
            return Status::allocationFailure;
        case SearchSourceStatus::numericRange:
            return Status::numericRange;
        case SearchSourceStatus::callbackFailure:
            return Status::callbackFailure;
        default:
            return Status::invalidInput;
    }
}
std::optional<VolumeRegion> region(uint32_t value) noexcept {
    switch (value) {
        case rgnGeometryFree:
            return VolumeRegion::free;
        case rgnGeometryBlocked:
            return VolumeRegion::blocked;
        case rgnGeometryMixed:
            return VolumeRegion::mixed;
        case rgnGeometryUnknown:
            return VolumeRegion::unknown;
        case rgnGeometryMixedUnknown:
            return VolumeRegion::mixedUnknown;
        default:
            return {};
    }
}
std::optional<Aabb> box(const RgnBounds& input) noexcept {
    return Aabb::fromCorners(vector(input.minimum), vector(input.maximum));
}
bool positive(const Aabb& value) noexcept {
    const auto low = value.minimum(), high = value.maximum();
    return low.x < high.x && low.y < high.y && low.z < high.z;
}
bool contains(const Aabb& outer, const Aabb& inner) noexcept {
    return outer.classify(inner.minimum()) == PointRelation::inside
           && outer.classify(inner.maximum()) == PointRelation::inside;
}
bool zero(const RgnVolumeCell& value) noexcept {
    return !value.reference.revision.identity && !value.reference.revision.revision
           && !value.reference.value && !value.reference.reserved && !value.region && !value.depth
           && !value.leaf && !value.reserved && vector(value.bounds.minimum) == Vec3{}
           && vector(value.bounds.maximum) == Vec3{};
}
class HostVolume;
struct Scope;
thread_local Scope* active{};
struct Scope {
    SourceScope shared;
    const HostVolume& owner;
    VolumeCellSink* sink;
    const Aabb* bounds;
    Scope* previous;
    Status failure{Status::ready};
    bool stopped{};
    std::size_t offered{};
    Scope(WorkContext& context, const HostVolume& volume, VolumeCellSink* output, const Aabb* area)
        : shared(context), owner(volume), sink(output), bounds(area), previous(active) {
        active = this;
    }
    ~Scope() {
        active = previous;
    }
};
struct Result {
    Status status{Status::invalidInput};
    std::optional<VolumeCell> cell;
    VolumeRegion region{VolumeRegion::unknown};
    VolumeQueryStatistics statistics;
};
enum class Kind {
    locate,
    cell,
    classify,
    visit
};
class HostVolume final : public Volume {
public:
    HostVolume(RgnVolumeHostDefinition definition, Aabb domain)
        : definition_(definition), bounds_(domain) {
        const auto& s = definition_.metadata.statistics;
        statistics_.cells = s.cells;
        statistics_.branches = s.branches;
        statistics_.leaves = s.leaves;
        statistics_.freeLeaves = s.freeLeaves;
        statistics_.blockedLeaves = s.blockedLeaves;
        statistics_.mixedLeaves = s.mixedLeaves;
        statistics_.unknownLeaves = s.unknownLeaves;
        statistics_.deepestLeaf = s.deepestLeaf;
        statistics_.controlBytes = sizeof(HostVolume);
    }
    SourceRevision revision() const noexcept override {
        if (std::this_thread::get_id() != owner_) {
            metadataFailure_ = Status::invalidInput;
            return {};
        }
        if (metadataFailure_ != Status::ready)
            return {};
        try {
            const auto value = definition_.revision(definition_.user);
            if (!value.identity || !value.revision)
                metadataFailure_ = Status::invalidInput;
            return rgn_java::revision(value);
        } catch (...) {
            metadataFailure_ = Status::callbackFailure;
            return {};
        }
    }
    Status health() const noexcept {
        const auto current = revision();
        if (metadataFailure_ != Status::ready)
            return metadataFailure_;
        if (current != rgn_java::revision(definition_.metadata.revision))
            return Status::stale;
        return std::fegetround() == FE_TONEAREST ? Status::ready : Status::numericRange;
    }
    Aabb bounds() const noexcept override {
        return bounds_;
    }
    Vec3 origin() const noexcept override {
        return vector(definition_.metadata.origin);
    }
    VolumeSettings settings() const noexcept override {
        return VolumeSettings(definition_.metadata.maximumDepth);
    }
    bool fullyKnown() const noexcept override {
        return definition_.metadata.fullyKnown != 0;
    }
    const VolumeBuildStatistics& statistics() const noexcept override {
        return statistics_;
    }
    std::optional<VolumeCell> decode(const RgnVolumeCell& value, bool leaf) const noexcept {
        const auto bounds = box(value.bounds);
        const auto state = ::region(value.region);
        if (value.reserved || value.reference.reserved || value.leaf > 1 || (leaf && !value.leaf)
            || value.depth > definition_.metadata.maximumDepth || !bounds || !positive(*bounds)
            || !contains(bounds_, *bounds) || !state
            || (fullyKnown()
                && (*state == VolumeRegion::unknown || *state == VolumeRegion::mixedUnknown))
            || rgn_java::revision(value.reference.revision)
                   != rgn_java::revision(definition_.metadata.revision))
            return {};
        return VolumeCell{{value.reference.value}, *bounds, *state, value.depth, value.leaf != 0};
    }
    VolumeCellResult locate(Vec3 point, WorkContext& context) const override {
        if (!point.finite())
            return {Status::invalidInput, {}, {}};
        if (bounds_.classify(point) != PointRelation::inside)
            return {Status::outside, {}, {}};
        const auto input = wire(point);
        auto result =
            run(Kind::locate,
                definition_.maximumScratchBytes,
                context,
                nullptr,
                nullptr,
                [&](Scope& scope, RgnVolumeHostResult& out) {
                    return definition_.locate(definition_.user, scope.shared.token, &input, &out);
                });
        if (result.status == Status::ready
            && result.cell->bounds.classify(point) != PointRelation::inside)
            return {Status::invalidInput, {}, result.statistics};
        return {result.status, result.cell, result.statistics};
    }
    VolumeCellResult
    cell(VolumeCellId id, std::size_t scratch, WorkContext& context) const override {
        auto result =
            run(Kind::cell,
                scratch,
                context,
                nullptr,
                nullptr,
                [&](Scope& scope, RgnVolumeHostResult& out) {
                    return definition_.cell(definition_.user, scope.shared.token, id.value, &out);
                });
        if (result.status == Status::ready && result.cell->id != id)
            return {Status::invalidInput, {}, result.statistics};
        return {result.status, result.cell, result.statistics};
    }
    VolumeRegionResult
    classify(const Aabb& area, std::size_t scratch, WorkContext& context) const override {
        if (!contains(bounds_, area))
            return {{Status::outside, VolumeRegion::unknown}, {}};
        const RgnBounds input{wire(area.minimum()), wire(area.maximum())};
        auto result =
            run(Kind::classify,
                scratch,
                context,
                nullptr,
                &area,
                [&](Scope& scope, RgnVolumeHostResult& out) {
                    return definition_.classify(definition_.user, scope.shared.token, &input, &out);
                });
        return {{result.status, result.region}, result.statistics};
    }
    VolumeVisitResult visit(const Aabb& area,
                            VolumeCellSink& sink,
                            std::size_t scratch,
                            WorkContext& context) const override {
        if (!contains(bounds_, area))
            return {Status::outside, {}};
        const RgnBounds input{wire(area.minimum()), wire(area.maximum())};
        auto result =
            run(Kind::visit,
                scratch,
                context,
                &sink,
                &area,
                [&](Scope& scope, RgnVolumeHostResult& out) {
                    return definition_.visit(definition_.user, scope.shared.token, &input, &out);
                });
        return {result.status, result.statistics};
    }

private:
    template <class F>
    Result run(Kind kind,
               std::size_t cap,
               WorkContext& context,
               VolumeCellSink* sink,
               const Aabb* bounds,
               F&& callback) const {
        Result result;
        const auto start = context.work.used();
        if ((result.status = health()) != Status::ready)
            return result;
        if (!context.work.consume(1)) {
            result.status = Status::workLimit;
            return result;
        }
        QuotaResource memory(std::min<std::size_t>(cap, definition_.maximumScratchBytes),
                             context.memory);
        WorkContext local{context.work, memory};
        // O(1) descriptors/conversion, O(K) glue for K offers, no retained tree.
        // Callback traversal/work, allocator and VM costs are separate. Dynamic
        // scratch is bounded and reclaimed once; credits use the caller's budget.
        Scope scope(local, *this, sink, bounds);
        RgnVolumeHostResult output{};
        if (kind == Kind::classify)
            output.region = UINT32_MAX;
        try {
            result.status = callbackStatus(callback(scope, output));
        } catch (const std::bad_alloc&) {
            result.status = Status::allocationFailure;
        } catch (...) {
            result.status = Status::callbackFailure;
        }
        scope.shared.endCallback();
        if (result.status == Status::ready) {
            const auto value = ::detail(output.detail);
            result.status = value.value_or(Status::invalidInput);
            if (output.reserved || output.hasCell > 1
                || output.visitedCells > std::numeric_limits<std::size_t>::max())
                result.status = Status::invalidInput;
            else if (result.status == Status::ready
                     && (kind == Kind::locate || kind == Kind::cell)) {
                if (output.hasCell == 1 && !output.region)
                    result.cell = decode(output.cell, kind == Kind::locate);
                if (!result.cell)
                    result.status = Status::invalidInput;
            } else if (output.hasCell || !zero(output.cell))
                result.status = Status::invalidInput;
            else if (result.status == Status::ready && kind == Kind::classify) {
                const auto value = ::region(output.region);
                if (!value
                    || (fullyKnown()
                        && (*value == VolumeRegion::unknown
                            || *value == VolumeRegion::mixedUnknown)))
                    result.status = Status::invalidInput;
                else
                    result.region = *value;
            } else if (output.region)
                result.status = Status::invalidInput;
            result.statistics.visitedCells = output.visitedCells;
        }
        const auto current = health();
        if (current != Status::ready)
            result.status = current;
        if (scope.stopped)
            result.status = Status::stopped;
        if (scope.failure != Status::ready)
            result.status = scope.failure;
        const auto failure = scopedStatus(scope.shared.status(SearchSourceStatus::ready));
        if (failure != Status::ready)
            result.status = failure;
        if (memory.allocationFailed())
            result.status = Status::allocationFailure;
        if (memory.exhausted())
            result.status = Status::temporaryMemoryLimit;
        if (context.work.exhausted())
            result.status = Status::workLimit;
        if (result.status != Status::ready)
            result.cell.reset();
        result.statistics.work = context.work.used() - start;
        result.statistics.peakTemporaryBytes = memory.peak();
        result.statistics.offeredCells = scope.offered;
        return result;
    }
    const std::thread::id owner_ = std::this_thread::get_id();
    const RgnVolumeHostDefinition definition_;
    const Aabb bounds_;
    VolumeBuildStatistics statistics_;
    mutable Status metadataFailure_{Status::ready};
};
bool valid(const RgnVolumeHostDefinition& value) noexcept {
    const auto& m = value.metadata;
    const auto& s = m.statistics;
    const auto bounds = box(m.localBounds);
    return value.revision && value.locate && value.cell && value.classify && value.visit
           && m.revision.identity && m.revision.revision && m.fullyKnown <= 1 && !m.reserved
           && m.storageKind == rgnVolumeStorageExternal && vector(m.origin).finite() && bounds
           && positive(*bounds) && (vector(m.origin) + bounds->minimum()).finite()
           && (vector(m.origin) + bounds->maximum()).finite() && !s.reserved && !s.work
           && !s.classifications && !s.peakTemporaryBytes && !s.retainedBytes
           && !s.peakRetainedBytes && !s.controlBytes && !s.descriptorBytes
           && s.deepestLeaf <= m.maximumDepth
           && value.maximumScratchBytes <= std::numeric_limits<std::size_t>::max();
}
} // namespace
namespace rgn_java::geometry {
VolumeStatus hostVolumeState(const RgnVolume& value) noexcept {
    return value.external_ ? static_cast<const HostVolume&>(*value.value_).health()
                           : VolumeStatus::ready;
}
}
RgnStatus rgnVolumeHostCreate(const RgnVolumeHostDefinition* input,
                              uint64_t cap,
                              RgnVolume** output,
                              uint64_t* bytes) {
    if (rgn_java::CallGuard::busy())
        return rgnReentrant;
    if (!output || !bytes)
        return rgnInvalid;
    *output = nullptr;
    *bytes = 0;
    if (!input || !valid(*input))
        return rgnInvalid;
    const rgn_java::CallGuard guard;
    *bytes = sizeof(HostVolume) + sizeof(RgnVolume);
    if (*bytes > cap)
        return rgnMemoryLimit;
    try {
        auto value = std::make_shared<HostVolume>(*input, *box(input->metadata.localBounds));
        const auto status = value->health();
        if (status != Status::ready)
            return rgn_java::wire(status);
        auto handle = std::make_unique<RgnVolume>();
        handle->value_ = std::move(value);
        handle->external_ = true;
        handle->declaredExternalBytes_ = input->metadata.declaredExternalBytes;
        *output = handle.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
RgnStatus rgnVolumeHostOffer(uint64_t token, const RgnVolumeCell* value) {
    auto* scope = active;
    if (!scope || !search_wire::sourceScope(token) || token != scope->shared.token)
        return rgnStale;
    if (scope->stopped)
        return rgnCancelled;
    if (scope->failure != Status::ready)
        return rgn_java::wire(scope->failure);
    if (!value || !scope->sink || !scope->bounds) {
        scope->failure = Status::invalidInput;
        return rgnInvalid;
    }
    if (!scope->shared.context.work.consume(1))
        return rgnWorkLimit;
    const auto cell = scope->owner.decode(*value, true);
    if (!cell || !scope->bounds->overlaps(cell->bounds)) {
        scope->failure = Status::invalidInput;
        return rgnInvalid;
    }
    try {
        ++scope->offered;
        if (!scope->sink->offer(*cell)) {
            scope->stopped = true;
            return rgnCancelled;
        }
        return rgnReady;
    } catch (const std::bad_alloc&) {
        scope->failure = Status::allocationFailure;
        return rgnAllocationFailure;
    } catch (...) {
        scope->failure = Status::callbackFailure;
        return rgnCallbackFailure;
    }
}
