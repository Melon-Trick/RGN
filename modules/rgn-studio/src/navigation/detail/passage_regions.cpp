// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "passage_regions.h"
#include "scene/box_geometry.h"
#include <algorithm>

namespace rgn::studio::navigation_detail {
using Status = SearchSourceStatus;

struct PassageMap::Detail {
    std::unique_ptr<Volume> volume;
    explicit Detail(std::unique_ptr<Volume> value) noexcept : volume(std::move(value)) {}
};

PassageMap::PassageMap(const PreviewScene& scene,
                       const RegionalPassageSettings& settings,
                       std::pmr::memory_resource& upstream)
    : scene_(scene), settings_(settings), memory_(settings.maximumDetailBytes, upstream) {}

Vec3 PassageMap::point(std::size_t member, std::size_t node) const noexcept {
    constexpr std::size_t legs = 2;
    const auto passage = std::min(node / legs, settings_.passages - 1);
    const auto& lane = settings_.lanes[(member + passage) % settings_.lanes.size()];
    const auto local = node - passage * legs;
    return (local == 0   ? lane.spawn
            : local == 1 ? lane.frontier
                         : lane.goal)
           + settings_.passageStride * static_cast<double>(passage);
}

PassageDetailLoad PassageMap::load(SourceRevision revision, WorkBudget& work) {
    if (revision.identity < at(0).identity || revision.revision != 1)
        return {Status::missingData, {}};
    const auto region = revision.identity - at(0).identity;
    if (region > settings_.passages)
        return {Status::missingData, {}};
    if (!work.consume(1))
        return {Status::workLimit, {}};
    auto& slot = slots_[region % slots_.size()];
    if (const auto resident = slot.volume.lock()) {
        if (slot.revision != revision)
            return {Status::memoryLimit, {}};
        ++hits_;
        return {Status::ready, resident};
    }
    slot.volume.reset();
    auto before = work.used();
    try {
        const auto tile = std::min<std::uint64_t>(region, settings_.passages - 1);
        const auto offset = settings_.passageStride * static_cast<double>(tile);
        const auto bounds = Aabb::fromCorners(settings_.regionBounds.minimum() + offset,
                                              settings_.regionBounds.maximum() + offset);
        if (!bounds)
            return {Status::numericRange, {}};
        const auto& definition = scene_.definition();
        BoxVolumeGeometry geometry(
            definition.platforms, definition.obstacles, revision, obstacleIndex_);
        const auto& configuration = *definition.volume;
        auto built = SparseVolumeBuilder().build(geometry,
                                                 {*bounds, {}, revision},
                                                 configuration.settings,
                                                 configuration.limits,
                                                 work,
                                                 memory_);
        work_ += work.used() - before;
        before = work.used();
        if (!built.volume) {
            if (work.exhausted())
                return {Status::workLimit, {}};
            if ((memory_.exhausted() && !memory_.allocationFailed())
                || built.status == VolumeStatus::temporaryMemoryLimit
                || built.status == VolumeStatus::retainedMemoryLimit
                || built.status == VolumeStatus::cellLimit)
                return {Status::memoryLimit, {}};
            return {built.status == VolumeStatus::allocationFailure ? Status::allocationFailure
                                                                    : Status::invalid,
                    {}};
        }
        auto owner = std::allocate_shared<Detail>(std::pmr::polymorphic_allocator<Detail>(&memory_),
                                                  std::move(built.volume));
        std::shared_ptr<const Volume> volume(owner, owner->volume.get());
        slot.revision = revision;
        slot.volume = volume;
        ++builds_;
        return {Status::ready, std::move(volume)};
    } catch (const std::bad_alloc&) {
        work_ += work.used() - before;
        return {memory_.allocationFailed() ? Status::allocationFailure : Status::memoryLimit, {}};
    }
}

void PassageMap::retireExpired() noexcept {
    // Two weak slots, O(1) work and storage. An expired control block is
    // released promptly, while a live window's strong lease stays intact.
    for (auto& slot : slots_)
        if (slot.volume.expired())
            slot.volume.reset();
}

struct PassageRegions::Lease {
    std::shared_ptr<const Volume> volume;
    std::unique_ptr<MovementSource> source;
};

PassageRegions::PassageRegions(PassageMap& map,
                               std::size_t member,
                               const RegionalPassageSettings& settings,
                               const JourneySettings& profile,
                               const std::shared_ptr<const MovementModel>& model) noexcept
    : map_(map), member_(member), settings_(settings), profile_(profile), model_(model) {}

RegionalMovementLoad
PassageRegions::load(SourceRevision revision, WorkBudget& work, std::pmr::memory_resource& memory) {
    const auto detail = map_.load(revision, work);
    if (!detail.volume)
        return {detail.status, {}};
    const auto region = revision.identity - PassageMap::at(0).identity;
    const auto initial = MovementState{map_.point(member_, 2 * region), {}, {}, 0};
    const auto terminal = region == settings_.passages
                              ? initial
                              : MovementState{map_.point(member_, 2 * region + 1), {}, {}, 0};
    const std::array times{settings_.phaseDuration};
    const auto& configured = *profile_.volume;
    const std::array choices{MovementChoice{
        model_,
        configured.generationDistance.value_or(configured.movement.limits.maximumRange),
        times}};
    auto source = buildVolumeMovementSource(*detail.volume,
                                            initial,
                                            terminal,
                                            configured.variants,
                                            choices,
                                            {member_ + 1},
                                            configured.source,
                                            revision,
                                            work,
                                            memory);
    if (!source.source)
        return {source.status, {}};
    auto lease = std::allocate_shared<Lease>(std::pmr::polymorphic_allocator<Lease>(&memory));
    lease->volume = detail.volume;
    lease->source = std::move(source.source);
    return {Status::ready,
            LoadedMovementRegion{{lease, lease->source.get()}, detail.volume->bounds()}};
}
}
