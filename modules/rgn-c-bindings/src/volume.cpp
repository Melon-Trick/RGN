// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "callback_scope.h"
#include "volume_codec.h"
#include <new>
#include <utility>

struct RgnVolumeHandle {
    std::shared_ptr<const rgn::Volume> value;
};

namespace {
namespace wire = rgn_c::volume;

struct Classification {
    rgn::WorkBudget& budget;
};

class HostGeometry final : public rgn::VolumeGeometry {
public:
    explicit HostGeometry(RgnVolumeGeometry host) noexcept : host_(host) {}

    rgn::SourceRevision revision() const noexcept override {
        const rgn_c::CallbackScope scope;
        return wire::decode(host_.revision(host_.state));
    }

    rgn::VolumeCheck classify(const rgn::Aabb& bounds, rgn::WorkContext& context) override {
        Classification classification{context.work};
        const rgn_c::CallbackScope scope(classification);
        const auto box = wire::encode(bounds);
        RgnVolumeCheck result{rgnVolumeStatusCallbackFailure, rgnVolumeRegionUnknown};
        if (!scope.token() || !host_.classify(host_.state, scope.token(), &box, &result))
            return {rgn::VolumeStatus::callbackFailure, rgn::VolumeRegion::unknown};
        const auto region = wire::decodeRegion(result.region);
        if (wire::encode(region) != result.region)
            return {rgn::VolumeStatus::callbackFailure, rgn::VolumeRegion::unknown};
        return {wire::decodeStatus(result.status), region};
    }

private:
    const RgnVolumeGeometry host_;
};
} // namespace

std::uint64_t rgnVolumeAbiFingerprint() {
    return rgnVolumeAbiFingerprintValue;
}

std::size_t rgnVolumeHandleBytes() {
    return sizeof(RgnVolumeHandle);
}

RgnVolumeCreated rgnVolumeBuild(const RgnVolumeBuildInput* input,
                                RgnVolumeSettings settings,
                                RgnVolumeBuildLimits limits,
                                const RgnVolumeGeometry* geometry,
                                std::uint64_t credits,
                                std::size_t maximumHandleBytes) {
    if (rgn_c::CallbackScope::active() || !input || !geometry || !geometry->revision
        || !geometry->classify)
        return {rgnVolumeStatusInvalidInput, nullptr, {}};
    if (maximumHandleBytes < sizeof(RgnVolumeHandle))
        return {rgnVolumeStatusRetainedMemoryLimit, nullptr, {}};
    const auto bounds = rgn::Aabb::fromCorners(wire::decode(input->localBounds.minimum),
                                               wire::decode(input->localBounds.maximum));
    if (!bounds)
        return {rgnVolumeStatusInvalidInput, nullptr, {}};
    HostGeometry host(*geometry);
    rgn::WorkBudget work(credits);
    RgnVolumeBuildStatistics statistics{};
    try {
        auto built = rgn::SparseVolumeBuilder{}.build(
            host,
            {*bounds, wire::decode(input->origin), wire::decode(input->revision)},
            wire::decode(settings),
            wire::decode(limits),
            work,
            *std::pmr::new_delete_resource());
        statistics = wire::encode(built.statistics);
        const auto status = wire::encode(built.status);
        if (!built.volume)
            return {status, nullptr, statistics};
        // Transfer the tree without copying cells. O(1) additional handle and
        // shared ownership storage, excluding compiler allocator metadata.
        auto* handle =
            new RgnVolumeHandle{std::shared_ptr<const rgn::Volume>(std::move(built.volume))};
        return {status, handle, statistics};
    } catch (const std::bad_alloc&) {
        return {rgnVolumeStatusAllocationFailure, nullptr, statistics};
    } catch (...) {
        return {rgnVolumeStatusResourceFailure, nullptr, statistics};
    }
}

RgnVolumeLocation
rgnVolumeLocate(const RgnVolumeHandle* handle, RgnVolumePoint local, std::uint64_t credits) {
    if (rgn_c::CallbackScope::active() || !handle)
        return {rgnVolumeStatusInvalidInput, false, {}, {}};
    rgn::WorkBudget work(credits);
    rgn::WorkContext context{work, *std::pmr::null_memory_resource()};
    try {
        const auto result = handle->value->locate(wire::decode(local), context);
        return {wire::encode(result.status),
                result.cell.has_value(),
                result.cell ? wire::encode(*result.cell) : RgnVolumeCell{},
                wire::encode(result.statistics)};
    } catch (...) {
        return {rgnVolumeStatusResourceFailure, false, {}, {}};
    }
}

bool rgnVolumeConsume(RgnVolumeScope token, std::uint64_t credits) {
    const auto* classification = rgn_c::CallbackScope::find<Classification>(token);
    return classification && classification->budget.consume(credits);
}

void rgnVolumeRelease(RgnVolumeHandle* handle) {
    delete handle;
}
