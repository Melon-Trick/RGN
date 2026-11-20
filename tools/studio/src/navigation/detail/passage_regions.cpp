// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "passage_regions.h"
#include "passage_streaming.h"
#include "scene/box_geometry.h"
#include <algorithm>

namespace rgn::studio::navigation_detail {
using Status = SearchSourceStatus;

namespace {
Status buildGround(PassageDetail& detail,
                   const PreviewDefinition& definition,
                   const BoxIndex* index,
                   Vec3 origin,
                   SourceRevision revision,
                   WorkBudget& work,
                   std::pmr::memory_resource& memory,
                   const GroundMesh* resident) {
    std::pmr::vector<Triangle> triangles(&memory);
    // Clip only intersecting solids. P platform visits and the charged
    // index traversal produce K clipped boxes, O(K) triangle scratch.
    // Raster work and memory are accounted separately by the builder.
    const auto emit = [&](const Aabb& box) {
        if (!work.consume(1))
            return false;
        const auto a = box.minimum(), b = box.maximum();
        const auto low = detail.bounds.minimum(), high = detail.bounds.maximum();
        const Vec3 start{std::max(a.x, low.x), std::max(a.y, low.y), std::max(a.z, low.z)};
        const Vec3 end{std::min(b.x, high.x), std::min(b.y, high.y), std::min(b.z, high.z)};
        if (start.x < end.x && start.y < end.y && start.z < end.z)
            forBoxTriangle(*Aabb::fromCorners(start, end), {}, [&](Triangle triangle) {
                triangles.push_back(triangle);
            });
        return true;
    };
    for (const auto& platform : definition.platforms)
        if (!emit(platform))
            return Status::workLimit;
    if (index) {
        if (!index->visitOverlapping(detail.bounds, work, emit))
            return Status::workLimit;
    } else
        for (const auto& obstacle : definition.obstacles)
            if (!emit(obstacle))
                return Status::workLimit;
    const auto local =
        Aabb::fromCorners(detail.bounds.minimum() - origin, detail.bounds.maximum() - origin);
    if (!local)
        return Status::numericRange;
    auto built = RecastGroundBuilder().buildWithTopologyReuse(
        {triangles, {origin, GroundUpAxis::positiveY}, *local, revision},
        definition.ground,
        definition.groundLimits,
        work,
        memory,
        resident);
    if (built.mesh) {
        detail.ground = std::move(built.mesh);
        return Status::ready;
    }
    switch (built.status) {
        case GroundBuildStatus::workLimit:
            return Status::workLimit;
        case GroundBuildStatus::temporaryMemoryLimit:
        case GroundBuildStatus::retainedMemoryLimit:
        case GroundBuildStatus::cellLimit:
            return Status::memoryLimit;
        case GroundBuildStatus::allocationFailure:
            return Status::allocationFailure;
        case GroundBuildStatus::empty:
            return Status::missingData;
        default:
            return Status::invalid;
    }
}
}

RegionalGeometryProduct buildPassageGeometry(Aabb bounds,
                                             const PreviewDefinition& definition,
                                             const BoxIndex* index,
                                             Vec3 origin,
                                             SourceRevision revision,
                                             WorkBudget& work,
                                             std::pmr::memory_resource& memory,
                                             const GroundMesh* neighbor) {
    if (definition.domain == SceneDomain::ground) {
        PassageDetail detail{bounds, {}, {}, {}, {}};
        const auto status =
            buildGround(detail, definition, index, origin, revision, work, memory, neighbor);
        return {status, std::move(detail.ground)};
    }
    if (!definition.volume)
        return {Status::invalid, {}};
    BoxVolumeGeometry geometry(definition.platforms, definition.obstacles, revision, index);
    const auto& configuration = *definition.volume;
    auto built = SparseVolumeBuilder().build(geometry,
                                             {bounds, {}, revision},
                                             configuration.settings,
                                             configuration.limits,
                                             work,
                                             memory);
    if (built.volume)
        return {Status::ready, std::move(built.volume)};
    switch (built.status) {
        case VolumeStatus::workLimit:
            return {Status::workLimit, {}};
        case VolumeStatus::temporaryMemoryLimit:
        case VolumeStatus::retainedMemoryLimit:
        case VolumeStatus::cellLimit:
            return {Status::memoryLimit, {}};
        case VolumeStatus::allocationFailure:
            return {Status::allocationFailure, {}};
        default:
            return {Status::invalid, {}};
    }
}

PassageMap::PassageMap(const PreviewScene& scene,
                       const RegionalPassageSettings& settings,
                       const JourneySettings& profile,
                       std::pmr::memory_resource& upstream,
                       std::optional<std::size_t> deferredRegion)
    : scene_(scene), settings_(settings), profile_(profile),
      groundSampler_(scene.definition().domain == SceneDomain::ground
                         ? std::optional{makeSceneWorld(scene, profile, {1}, true)}
                         : std::nullopt),
      memory_(settings.maximumDetailBytes, upstream),
      deferredDetail_(deferredRegion ? std::optional{at(*deferredRegion)} : std::nullopt),
      collisionRevision_(scene.revision()) {
    if (deferredRegion && settings.streaming && settings.passages
        && *deferredRegion <= settings.passages) {
        const auto tile = std::min(*deferredRegion, settings.passages - 1);
        streaming_ = std::make_unique<PassageStreaming>(scene, settings, tile, at(tile), upstream);
    }
}

PassageMap::~PassageMap() = default;

Vec3 PassageMap::point(std::size_t member, std::size_t node) const noexcept {
    constexpr std::size_t legs = 2;
    const auto passage = std::min(node / legs, settings_.passages - 1);
    const auto& lane = settings_.lanes[settings_.laneAt(member, passage)];
    const auto local = node - passage * legs;
    return (local == 0   ? lane.spawn
            : local == 1 ? lane.frontier
                         : lane.goal)
           + settings_.passageStride * static_cast<double>(passage);
}

std::optional<Vec3> PassageMap::alternateFrontier(std::size_t member,
                                                  std::size_t passage) const noexcept {
    const auto& lane = settings_.lanes[settings_.laneAt(member, passage)];
    if (!lane.alternateFrontier || *lane.alternateFrontier == lane.frontier)
        return {};
    return *lane.alternateFrontier + settings_.passageStride * static_cast<double>(passage);
}

SourceRevision PassageMap::detailRevision(std::size_t region) const noexcept {
    const auto base = at(region);
    const bool restored =
        deferredDetail_ && deferredDetail_->identity == base.identity && *deferredDetail_ != base;
    return {base.identity, detailEpoch_ + restored};
}

std::optional<SourceRevision> PassageMap::missingDetail(std::size_t region) const noexcept {
    const auto base = at(region);
    return deferredDetail_ == base ? std::optional{detailRevision(region)} : std::nullopt;
}

Status PassageMap::publishDetail(SourceRevision missing) noexcept {
    if (!deferredDetail_ || deferredDetail_->revision != 1
        || missing != SourceRevision{deferredDetail_->identity, detailEpoch_})
        return Status::stale;
    ++deferredDetail_->revision;
    return Status::ready;
}

Status PassageMap::requestStreamedDetail(SourceRevision missing) noexcept {
    if (!streaming_ || !deferredDetail_ || deferredDetail_->revision != 1
        || missing != SourceRevision{deferredDetail_->identity, detailEpoch_})
        return Status::stale;
    return streaming_->request() ? Status::ready : Status::stale;
}

std::optional<Status> PassageMap::advanceStreaming() noexcept {
    return streaming_ ? streaming_->advance() : std::nullopt;
}

void PassageMap::cancelStreaming() noexcept {
    if (streaming_)
        streaming_->cancel();
}

std::optional<PassageStreamingReport> PassageMap::streamingReport() const noexcept {
    return streaming_ ? std::optional{streaming_->report()} : std::nullopt;
}

Status PassageMap::publishCollision(SourceRevision revision, const BoxIndex& index) noexcept {
    if (revision.identity != collisionRevision_.identity
        || revision.revision <= collisionRevision_.revision)
        return Status::stale;
    // Reserve one additional revision if a deferred tile can be published.
    if (detailEpoch_ >= anchorRevisionBit - 1 - deferredDetail_.has_value())
        return Status::numericRange;
    // Two fixed slots. O(1) publication and retained control with no allocation.
    // Building the index and admitting the stopped bodies are caller work.
    if (std::ranges::any_of(slots_, [](const auto& slot) { return !slot.detail.expired(); }))
        return Status::memoryLimit;
    retireExpired();
    obstacleIndex_ = &index;
    collisionRevision_ = revision;
    ++detailEpoch_;
    if (groundSampler_) {
        groundSampler_->physics.version = revision;
        groundSampler_->physics.sceneObstacles = index.boxes();
        groundSampler_->physics.obstacleIndex = &index;
    }
    return Status::ready;
}

Status PassageMap::attachInitialObstacleIndex(const BoxIndex& index) noexcept {
    const std::span<const Aabb> original = scene_.definition().obstacles;
    if (collisionRevision_ != scene_.revision() || index.boxes().data() != original.data()
        || index.boxes().size() != original.size())
        return Status::stale;
    obstacleIndex_ = &index;
    if (streaming_)
        streaming_->attachIndex(index);
    return Status::ready;
}

std::shared_ptr<const PassageDetail>
PassageMap::borrowResident(SourceRevision revision) const noexcept {
    if (revision.identity < at(0).identity)
        return {};
    const auto region = revision.identity - at(0).identity;
    if (region > settings_.passages || revision != detailRevision(region) || missingDetail(region))
        return {};
    // Two fixed slots. O(1) lookup and one shared reference, without a load,
    // a work grant or allocation. The original detail remains quota-charged.
    const auto& slot = slots_[region % slots_.size()];
    return slot.revision == revision ? slot.detail.lock() : nullptr;
}

std::shared_ptr<const PassageDetail> PassageMap::bindSharedDetail(
    Slot& slot, SourceRevision revision, const std::shared_ptr<const PassageDetail>& physical) {
    // O(1) lease and quota-charged control allocation per equivalent ticket.
    // The physical detail stays alive while either lease exists. One lease
    // cannot keep the other ticket's ring slot occupied.
    using DetailOwner = std::shared_ptr<const PassageDetail>;
    auto lease = std::allocate_shared<DetailOwner>(
        std::pmr::polymorphic_allocator<DetailOwner>(&memory_), physical);
    DetailOwner view(std::move(lease), physical.get());
    slot = {revision, view, physical};
    return view;
}

PassageDetailLoad PassageMap::load(SourceRevision revision, WorkBudget& work) {
    if (revision.identity < at(0).identity)
        return {Status::missingData, {}};
    const auto region = revision.identity - at(0).identity;
    if (region > settings_.passages)
        return {Status::missingData, {}};
    if (revision != detailRevision(region))
        return {Status::stale, {}};
    if (missingDetail(region))
        return {Status::missingData, {}};
    if (!work.consume(1))
        return {Status::workLimit, {}};
    auto& slot = slots_[region % slots_.size()];
    if (const auto resident = slot.detail.lock()) {
        if (slot.revision != revision)
            return {Status::memoryLimit, {}};
        ++hits_;
        return {Status::ready, resident};
    }
    slot = {};
    auto before = work.used();
    try {
        const auto tile = std::min<std::uint64_t>(region, settings_.passages - 1);
        const bool sharedTile = tile == settings_.passages - 1;
        // Only collision publication changes the physical epoch. A published
        // stream lease takes precedence over the synchronous tile alias.
        const SourceRevision physicalRevision{at(tile).identity, detailEpoch_};
        const bool streamed = streaming_ && streaming_->matches(physicalRevision);
        if (sharedTile && !streamed) {
            const auto peerRegion = region == tile ? settings_.passages : tile;
            // Same owner, physical epoch, tile index, frame and configuration.
            // The peer must also have a current, available ticket and a live lease.
            if (const auto peer = borrowResident(detailRevision(peerRegion))) {
                auto resident = bindSharedDetail(
                    slot, revision, slots_[peerRegion % slots_.size()].physical.lock());
                ++hits_;
                return {Status::ready, std::move(resident)};
            }
        }
        const auto offset = settings_.passageStride * static_cast<double>(tile);
        const auto bounds = Aabb::fromCorners(settings_.regionBounds.minimum() + offset,
                                              settings_.regionBounds.maximum() + offset);
        if (!bounds)
            return {Status::numericRange, {}};
        PassageDetail detail{*bounds, {}, {}, {}, {}};
        auto status = Status::ready;
        if (streamed) {
            auto acquired = streaming_->lookup(work);
            status = acquired.status;
            detail.streamed = std::move(acquired.geometry);
        } else {
            const auto& peer = slots_[(region % slots_.size() + 1) % slots_.size()];
            const auto neighbor = borrowResident(peer.revision);
            auto built = buildPassageGeometry(*bounds,
                                              scene_.definition(),
                                              obstacleIndex_,
                                              offset,
                                              physicalRevision,
                                              work,
                                              memory_,
                                              neighbor ? neighbor->groundMesh() : nullptr);
            status = built.status;
            if (auto* ground = std::get_if<std::unique_ptr<GroundMesh>>(&built.geometry))
                detail.ground = std::move(*ground);
            else if (auto* volume = std::get_if<std::unique_ptr<Volume>>(&built.geometry))
                detail.volume = std::move(*volume);
            if (status != Status::ready) {
                if (work.exhausted())
                    status = Status::workLimit;
                else if (memory_.exhausted() && !memory_.allocationFailed())
                    status = Status::memoryLimit;
            }
        }
        const auto* ground = detail.groundMesh();
        if (status == Status::ready && ground) {
            // Same immutable state-offer policy as every actor built
            // from this scene/profile. Build O(N) samples once per live
            // tile instead of retaining O(G*N) for G body windows.
            auto samples = buildGroundSampleSet(*ground,
                                                *groundSampler_,
                                                profile_.generation,
                                                profile_.sourceLimits,
                                                work,
                                                memory_);
            status = memory_.exhausted() ? Status::memoryLimit : samples.status;
            detail.groundSamples = std::move(samples.samples);
        }
        work_ += work.used() - before;
        before = work.used();
        if (status != Status::ready)
            return {status, {}};
        std::shared_ptr<const PassageDetail> owner = std::allocate_shared<PassageDetail>(
            std::pmr::polymorphic_allocator<PassageDetail>(&memory_), std::move(detail));
        if (sharedTile)
            owner = bindSharedDetail(slot, revision, owner);
        else
            slot = {revision, owner, {}};
        if (streamed)
            ++hits_;
        else
            ++builds_;
        return {Status::ready, std::move(owner)};
    } catch (const std::bad_alloc&) {
        work_ += work.used() - before;
        return {memory_.allocationFailed() ? Status::allocationFailure : Status::memoryLimit, {}};
    }
}

void PassageMap::retireExpired() noexcept {
    // Two weak slots, O(1) work and storage. An expired control block is
    // released promptly, while a live window's strong lease stays intact.
    for (auto& slot : slots_)
        if (slot.detail.expired())
            slot = {};
}

struct PassageRegions::Lease {
    std::shared_ptr<const PassageDetail> detail;
    std::unique_ptr<MovementSource> source;
};

PassageRegions::PassageRegions(PassageMap& map,
                               std::size_t member,
                               const RegionalPassageSettings& settings,
                               const JourneySettings& profile,
                               simulation::SceneWorld& world,
                               const std::shared_ptr<const MovementModel>& model) noexcept
    : map_(map), member_(member), settings_(settings), profile_(profile), world_(world),
      model_(model) {}

MovementState PassageRegions::resting(Vec3 position) const {
    return {position, {}, world_.contact(position, {}), 0};
}

void PassageRegions::replaceAnchors(SourceRevision region,
                                    MovementState initial,
                                    MovementState terminal) noexcept {
    const auto detail = map_.detailRevision(region.identity - PassageMap::at(0).identity);
    revised_ = RevisedAnchors{region, detail, initial, terminal};
}

RegionalMovementLoad
PassageRegions::load(SourceRevision revision, WorkBudget& work, std::pmr::memory_resource& memory) {
    const auto changed = revised_ && revised_->region == revision;
    const auto region = revision.identity - PassageMap::at(0).identity;
    // O(1) metadata check before acquiring a lease or spending build work.
    // An override binds the physical detail observed at its preparation.
    if (changed && revised_->detail != map_.detailRevision(region))
        return {Status::stale, {}};
    const auto detail = map_.load(changed ? revised_->detail : revision, work);
    if (!detail.detail)
        return {detail.status, {}};
    // At most two O(P) contact lookups over P platform rectangles.
    if (!work.consume(world_.platforms.size()) || !work.consume(world_.platforms.size()))
        return {Status::workLimit, {}};
    const auto initial = changed ? revised_->initial : resting(map_.point(member_, 2 * region));
    const auto terminal = changed ? revised_->terminal
                          : region == settings_.passages
                              ? initial
                              : resting(map_.point(member_, 2 * region + 1));
    const std::array times{settings_.phaseDuration};
    const auto range = profile_.volume ? profile_.volume->generationDistance
                                       : profile_.generationDistances.front();
    const std::array choices{MovementChoice{
        model_,
        range.value_or(
            (profile_.volume ? profile_.volume->movement : profile_.walk).limits.maximumRange),
        times}};
    std::unique_ptr<MovementSource> source;
    if (detail.detail->groundMesh()) {
        if (!initial.support || !terminal.support)
            return {Status::missingData, {}};
        const std::array anchors{initial, terminal};
        auto built = buildGroundMovementView(detail.detail->groundSamples,
                                             world_,
                                             choices,
                                             {member_ + 1},
                                             profile_.sourceLimits,
                                             revision,
                                             work,
                                             memory,
                                             anchors);
        if (!built.source)
            return {built.status, {}};
        source = std::move(built.source);
    } else {
        const auto& configured = *profile_.volume;
        auto built = buildVolumeMovementSource(*detail.detail->volumeGeometry(),
                                               initial,
                                               terminal,
                                               configured.variants,
                                               choices,
                                               {member_ + 1},
                                               configured.source,
                                               revision,
                                               work,
                                               memory);
        if (!built.source)
            return {built.status, {}};
        source = std::move(built.source);
    }
    auto lease = std::allocate_shared<Lease>(std::pmr::polymorphic_allocator<Lease>(&memory));
    lease->detail = detail.detail;
    lease->source = std::move(source);
    return {Status::ready,
            LoadedMovementRegion{{lease, lease->source.get()}, detail.detail->bounds}};
}
}
