// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/regional_geometry_cache.h>

namespace rgn {
namespace {
class SamplerWitness final : public GroundStateSampler {
public:
    SamplerWitness(SourceRevision revision, GroundStateSampler& sampler)
        : revision_(revision), sampler_(&sampler) {}
    SourceRevision revision() const noexcept override {
        return sampler_ ? sampler_->revision() : revision_;
    }
    void release() noexcept {
        sampler_ = nullptr;
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t polygon,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        return sampler_ ? sampler_->sample(mesh, polygon, local, sink, context)
                        : SearchSourceStatus::invalid;
    }

private:
    const SourceRevision revision_;
    GroundStateSampler* sampler_;
};

template <class Geometry>
struct GroundRegion {
    GroundRegion(SourceRevision revision, GroundStateSampler& borrowed, Geometry geometry)
        : sampler(revision, borrowed), geometry(std::move(geometry)) {}
    SamplerWitness sampler;
    Geometry geometry;
    std::unique_ptr<GroundMovementSource> source;
};

template <class Geometry>
struct VolumeRegionOwner {
    Geometry geometry;
    std::unique_ptr<MovementSource> source;
};

template <class Geometry>
RegionalGeometryBuild buildGround(const GroundMesh* mesh,
                                  Geometry geometry,
                                  GroundStateSampler& sampler,
                                  std::span<const MovementState> anchors,
                                  std::span<const MovementChoice> choices,
                                  MovementBody body,
                                  GroundMovementSettings settings,
                                  GroundMovementLimits limits,
                                  SourceRevision revision,
                                  WorkBudget& work,
                                  std::pmr::memory_resource& memory) {
    if (!mesh || anchors.empty())
        return {SearchSourceStatus::invalid, {}};
    if (mesh->revision() != revision || sampler.revision() != revision)
        return {SearchSourceStatus::stale, {}};
    auto owner = std::allocate_shared<GroundRegion<Geometry>>(
        std::pmr::polymorphic_allocator<GroundRegion<Geometry>>(&memory),
        revision,
        sampler,
        std::move(geometry));
    auto built = buildGroundMovementSource(
        *mesh, owner->sampler, choices, body, settings, limits, revision, work, memory, anchors);
    owner->sampler.release();
    if (!built.source)
        return {built.status, {}};
    // O(1) owner and alias, excluding graph construction and allocator
    // internals. The source dies before its mesh and revision witness.
    owner->source = std::move(built.source);
    auto* source = owner->source.get();
    return {SearchSourceStatus::ready, {std::move(owner), source}};
}

template <class Geometry>
RegionalGeometryBuild buildVolume(const Volume* volume,
                                  Geometry geometry,
                                  MovementState entry,
                                  MovementState exit,
                                  std::span<const VolumeMovementVariant> variants,
                                  std::span<const MovementChoice> choices,
                                  MovementBody body,
                                  VolumeMovementLimits limits,
                                  SourceRevision revision,
                                  WorkBudget& work,
                                  std::pmr::memory_resource& memory) {
    if (!volume || entry == exit)
        return {SearchSourceStatus::invalid, {}};
    if (volume->revision() != revision)
        return {SearchSourceStatus::stale, {}};
    auto built = buildVolumeMovementSource(
        *volume, entry, exit, variants, choices, body, limits, revision, work, memory);
    if (!built.source)
        return {built.status, {}};
    // O(1) owner, no copy of the sparse volume. The graph is destroyed first.
    auto owner = std::allocate_shared<VolumeRegionOwner<Geometry>>(
        std::pmr::polymorphic_allocator<VolumeRegionOwner<Geometry>>(&memory));
    owner->geometry = std::move(geometry);
    owner->source = std::move(built.source);
    auto* source = owner->source.get();
    return {SearchSourceStatus::ready, {std::move(owner), source}};
}
} // namespace

RegionalGeometryBuild buildRegionalGroundSource(std::unique_ptr<GroundMesh> mesh,
                                                GroundStateSampler& sampler,
                                                std::span<const MovementState> anchors,
                                                std::span<const MovementChoice> choices,
                                                MovementBody body,
                                                GroundMovementSettings settings,
                                                GroundMovementLimits limits,
                                                SourceRevision revision,
                                                WorkBudget& work,
                                                std::pmr::memory_resource& memory) {
    const auto* view = mesh.get();
    return buildGround(view,
                       std::move(mesh),
                       sampler,
                       anchors,
                       choices,
                       body,
                       settings,
                       limits,
                       revision,
                       work,
                       memory);
}

RegionalGeometryBuild buildRegionalGroundSource(RegionalGeometryLease lease,
                                                GroundStateSampler& sampler,
                                                std::span<const MovementState> anchors,
                                                std::span<const MovementChoice> choices,
                                                MovementBody body,
                                                GroundMovementSettings settings,
                                                GroundMovementLimits limits,
                                                SourceRevision revision,
                                                WorkBudget& work,
                                                std::pmr::memory_resource& memory) {
    const auto* view = lease.ground();
    return buildGround(view,
                       std::move(lease),
                       sampler,
                       anchors,
                       choices,
                       body,
                       settings,
                       limits,
                       revision,
                       work,
                       memory);
}

RegionalGeometryBuild buildRegionalVolumeSource(std::unique_ptr<Volume> volume,
                                                MovementState entry,
                                                MovementState exit,
                                                std::span<const VolumeMovementVariant> variants,
                                                std::span<const MovementChoice> choices,
                                                MovementBody body,
                                                VolumeMovementLimits limits,
                                                SourceRevision revision,
                                                WorkBudget& work,
                                                std::pmr::memory_resource& memory) {
    const auto* view = volume.get();
    return buildVolume(view,
                       std::move(volume),
                       entry,
                       exit,
                       variants,
                       choices,
                       body,
                       limits,
                       revision,
                       work,
                       memory);
}

RegionalGeometryBuild buildRegionalVolumeSource(RegionalGeometryLease lease,
                                                MovementState entry,
                                                MovementState exit,
                                                std::span<const VolumeMovementVariant> variants,
                                                std::span<const MovementChoice> choices,
                                                MovementBody body,
                                                VolumeMovementLimits limits,
                                                SourceRevision revision,
                                                WorkBudget& work,
                                                std::pmr::memory_resource& memory) {
    const auto* view = lease.volume();
    return buildVolume(view,
                       std::move(lease),
                       entry,
                       exit,
                       variants,
                       choices,
                       body,
                       limits,
                       revision,
                       work,
                       memory);
}
}
