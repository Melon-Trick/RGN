// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../journey.h"
#include "scene/regional_passage.h"
#include "scene/box_index.h"
#include <rgn/planning/regional_geometry_cache.h>
#include <rgn/support/quota_resource.h>

namespace rgn::studio::navigation_detail {
class PassageStreaming;
RegionalGeometryProduct buildPassageGeometry(Aabb,
                                             const PreviewDefinition&,
                                             const BoxIndex*,
                                             Vec3 origin,
                                             SourceRevision,
                                             WorkBudget&,
                                             std::pmr::memory_resource&,
                                             const GroundMesh* neighbor);
struct PassageDetail {
    Aabb bounds;
    RegionalGeometryLease streamed;
    std::unique_ptr<GroundMesh> ground;
    std::shared_ptr<const GroundSampleSet> groundSamples;
    std::unique_ptr<Volume> volume;
    const GroundMesh* groundMesh() const noexcept {
        return ground ? ground.get() : streamed.ground();
    }
    const Volume* volumeGeometry() const noexcept {
        return volume ? volume.get() : streamed.volume();
    }
};
struct PassageDetailLoad {
    SearchSourceStatus status;
    std::shared_ptr<const PassageDetail> detail;
};

// Shared immutable navigation detail. The host scene and aggregate quota
// outlive this owner and all borrowed source/window leases.
class PassageMap {
public:
    PassageMap(const PreviewScene&,
               const RegionalPassageSettings&,
               const JourneySettings&,
               std::pmr::memory_resource&,
               std::optional<std::size_t> deferredRegion = {});
    ~PassageMap();
    Vec3 point(std::size_t member, std::size_t node) const noexcept;
    std::optional<Vec3> alternateFrontier(std::size_t member, std::size_t passage) const noexcept;
    static SourceRevision at(std::size_t region) noexcept {
        return {101 + region, 1};
    }
    // Detail tickets and body-specific anchor overrides share the region
    // identity. Reserve the upper half for topology revisions so that an
    // override can never be interpreted as a canonical detail ticket.
    static SourceRevision anchorOverride(std::size_t region, std::uint64_t topology) noexcept {
        return {at(region).identity, anchorRevisionBit | topology};
    }
    SourceRevision detailRevision(std::size_t region) const noexcept;
    std::optional<SourceRevision> missingDetail(std::size_t region) const noexcept;
    [[nodiscard]] SearchSourceStatus publishDetail(SourceRevision missing) noexcept;
    [[nodiscard]] SearchSourceStatus requestStreamedDetail(SourceRevision missing) noexcept;
    [[nodiscard]] std::optional<SearchSourceStatus> advanceStreaming() noexcept;
    void cancelStreaming() noexcept;
    [[nodiscard]] std::optional<PassageStreamingReport> streamingReport() const noexcept;
    // Publish a staged obstacle index while keeping supports and the coordinate
    // frame fixed. The caller retains the index and its boxes until the next
    // publication or destruction. Live detail leases refuse publication.
    [[nodiscard]] SearchSourceStatus publishCollision(SourceRevision, const BoxIndex&) noexcept;
    [[nodiscard]] std::shared_ptr<const PassageDetail>
        borrowResident(SourceRevision) const noexcept;
    PassageDetailLoad load(SourceRevision, WorkBudget&);
    [[nodiscard]] SearchSourceStatus attachInitialObstacleIndex(const BoxIndex&) noexcept;
    void retireExpired() noexcept;
    std::size_t residentBytes() const noexcept {
        return memory_.resident();
    }
    std::size_t peakBytes() const noexcept {
        return memory_.peak();
    }
    std::size_t builds() const noexcept {
        return builds_;
    }
    std::size_t hits() const noexcept {
        return hits_;
    }
    std::uint64_t work() const noexcept {
        return work_;
    }

private:
    static constexpr std::uint64_t anchorRevisionBit = std::uint64_t{1} << 63;
    struct Slot {
        SourceRevision revision{};
        std::weak_ptr<const PassageDetail> detail;
        std::weak_ptr<const PassageDetail> physical;
    };
    std::shared_ptr<const PassageDetail>
    bindSharedDetail(Slot&, SourceRevision, const std::shared_ptr<const PassageDetail>&);
    const PreviewScene& scene_;
    const RegionalPassageSettings& settings_;
    const JourneySettings& profile_;
    std::optional<simulation::SceneWorld> groundSampler_;
    const BoxIndex* obstacleIndex_{};
    QuotaResource memory_;
    // Availability marker local to the deferred region. Public tickets also
    // carry the current collision epoch.
    std::optional<SourceRevision> deferredDetail_;
    SourceRevision collisionRevision_;
    std::uint64_t detailEpoch_{1};
    // A passage borrows its own region and its successor. The fixed ring
    // rejects replacement of a live slot, rather than evicting a lease.
    std::array<Slot, 2> slots_;
    std::size_t builds_{}, hits_{};
    std::uint64_t work_{};
    std::unique_ptr<PassageStreaming> streaming_;
};

// Per-body source state and configuration. Only the immutable detail is shared.
class PassageRegions final : public RegionalMovementProvider {
public:
    PassageRegions(PassageMap&,
                   std::size_t,
                   const RegionalPassageSettings&,
                   const JourneySettings&,
                   simulation::SceneWorld&,
                   const std::shared_ptr<const MovementModel>&) noexcept;
    RegionalMovementLoad load(SourceRevision, WorkBudget&, std::pmr::memory_resource&) override;
    MovementState resting(Vec3 position) const;
    void
    replaceAnchors(SourceRevision region, MovementState initial, MovementState terminal) noexcept;

private:
    struct Lease;
    PassageMap& map_;
    std::size_t member_;
    const RegionalPassageSettings& settings_;
    const JourneySettings& profile_;
    simulation::SceneWorld& world_;
    const std::shared_ptr<const MovementModel>& model_;
    struct RevisedAnchors {
        SourceRevision region, detail;
        MovementState initial, terminal;
    };
    std::optional<RevisedAnchors> revised_;
};
}
