// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "regional_input.h"
#include "declared_input.h"
#include <cmath>

namespace {
using namespace rgn;
using namespace rgn_java;
using Status = SearchSourceStatus;

// Ground keeps this revision witness after its last geometry callback.
class RegionalSampler final : public GroundStateSampler {
public:
    explicit RegionalSampler(SourceRevision revision) : revision_(revision) {}

    void borrow(const RgnRegionalGroundView& view) {
        host_.emplace(RgnGroundHost{view.sample, nullptr, view.user},
                      RgnRevision{revision_.identity, revision_.revision},
                      RgnVec3{});
    }
    void release() noexcept {
        host_.reset();
    }
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    Status sample(const GroundMesh& mesh,
                  uint32_t polygon,
                  Vec3 point,
                  GroundStateSink& sink,
                  WorkContext& context) override {
        return host_ ? host_->sample(mesh, polygon, point, sink, context) : Status::invalid;
    }

private:
    const SourceRevision revision_;
    std::optional<HostWorld> host_;
};

struct GroundRegion {
    explicit GroundRegion(SourceRevision revision) : sampler(revision) {}
    RegionalSampler sampler;
    std::unique_ptr<GroundMesh> mesh;
    std::unique_ptr<GroundMovementSource> source;
};

struct VolumeRegionOwner {
    std::unique_ptr<Volume> volume;
    std::unique_ptr<MovementSource> source;
};

struct SourceBuild {
    Status status;
    std::shared_ptr<MovementSource> source;
};

template <class T>
bool withinTransfer(uint64_t& bytes, const T* input, uint64_t count) noexcept {
    return (!count || input) && chargeBytes(bytes, count, sizeof(T));
}

template <class T>
Status decodeChoices(std::span<const T> moves, std::pmr::vector<MovementChoice>& choices) {
    // O(M) conversion and scratch for M models. Model controls own a
    // separate lifetime because a sequence can outlive its input source.
    choices.reserve(moves.size());
    for (const auto& item : moves) {
        const RgnMove& move = [&]() -> const RgnMove& {
            if constexpr (std::is_same_v<T, RgnMove>)
                return item;
            else
                return item.movement;
        }();
        const auto model = [&] {
            if constexpr (std::is_same_v<T, RgnMove>)
                return makeModel(move);
            else
                return makeModel(move, item.maximumControlAcceleration);
        }();
        if (!model.model)
            return regionalSourceStatus(wire(model.status));
        choices.push_back({model.model, move.generationDistance, {&move.duration, 1}});
    }
    return Status::ready;
}

SourceBuild ground(const RgnRegionalGroundView& view,
                   SourceRevision region,
                   MovementBody body,
                   uint64_t bytes,
                   WorkBudget& work,
                   std::pmr::memory_resource& memory) {
    if (!view.geometry || !view.sample || !view.anchorCount || !view.anchors
        || (view.triangleCount && !view.triangles) || (view.moveCount && !view.moves))
        return {Status::invalid, {}};
    const auto& geometry = *view.geometry;
    if (view.moveCount > geometry.movementChoices
        || !withinTransfer(bytes, view.triangles, view.triangleCount)
        || !withinTransfer(bytes, view.anchors, view.anchorCount)
        || !withinTransfer(bytes, view.moves, view.moveCount))
        return {Status::memoryLimit, {}};
    if (!work.consume(view.triangleCount) || !work.consume(view.anchorCount)
        || !work.consume(view.moveCount))
        return {Status::workLimit, {}};

    auto mesh =
        buildGroundGeometry(geometry, region, {view.triangles, view.triangleCount}, work, memory);
    if (!mesh.mesh)
        return {mesh.status == GroundBuildStatus::empty ? Status::invalid
                                                        : regionalSourceStatus(wire(mesh.status)),
                {}};
    std::pmr::vector<MovementState> anchors(&memory);
    anchors.reserve(view.anchorCount);
    for (const auto& anchor : std::span(view.anchors, view.anchorCount)) {
        if (!valid(anchor))
            return {Status::invalid, {}};
        anchors.push_back(state(anchor));
    }
    std::pmr::vector<MovementChoice> choices(&memory);
    const auto decoded = decodeChoices(std::span(view.moves, view.moveCount), choices);
    if (decoded != Status::ready)
        return {decoded, {}};
    auto detail = std::allocate_shared<GroundRegion>(
        std::pmr::polymorphic_allocator<GroundRegion>(&memory), region);
    detail->mesh = std::move(mesh.mesh);
    detail->sampler.borrow(view);
    auto built = buildGroundMovementSource(*detail->mesh,
                                           detail->sampler,
                                           choices,
                                           body,
                                           {geometry.edgeSpacing, geometry.projectionDistance},
                                           {geometry.sourceStates, geometry.sourceBytes},
                                           region,
                                           work,
                                           memory,
                                           anchors);
    detail->sampler.release();
    if (!built.source)
        return {built.status, {}};
    detail->source = std::move(built.source);
    auto* source = detail->source.get();
    return {Status::ready, {std::move(detail), source}};
}

SourceBuild volume(const RgnRegionalVolumeView& view,
                   SourceRevision region,
                   MovementBody body,
                   uint64_t bytes,
                   WorkBudget& work,
                   std::pmr::memory_resource& memory) {
    if (!view.classify || !view.variantCount || !view.variants || (view.moveCount && !view.moves)
        || !valid(view.entry) || !valid(view.exit))
        return {Status::invalid, {}};
    const auto entry = state(view.entry), exit = state(view.exit);
    if (entry == exit)
        return {Status::invalid, {}};
    if (!withinTransfer(bytes, view.variants, view.variantCount)
        || !withinTransfer(bytes, view.moves, view.moveCount))
        return {Status::memoryLimit, {}};
    if (!work.consume(view.variantCount) || !work.consume(view.moveCount))
        return {Status::workLimit, {}};

    auto tree = buildVolumeGeometry(view.geometry, region, view.classify, view.user, work, memory);
    if (!tree.volume)
        return {regionalSourceStatus(wire(tree.status)), {}};
    std::pmr::vector<VolumeMovementVariant> variants(&memory);
    variants.reserve(view.variantCount);
    for (const auto& variant : std::span(view.variants, view.variantCount))
        variants.push_back({vector(variant.velocity), variant.hostState});
    std::pmr::vector<MovementChoice> choices(&memory);
    const auto decoded = decodeChoices(std::span(view.moves, view.moveCount), choices);
    if (decoded != Status::ready)
        return {decoded, {}};
    auto built = buildVolumeMovementSource(*tree.volume,
                                           entry,
                                           exit,
                                           variants,
                                           choices,
                                           body,
                                           {view.geometry.sourceBytes,
                                            view.geometry.sourceScratchBytes,
                                            view.geometry.proposalsPerState},
                                           region,
                                           work,
                                           memory);
    if (!built.source)
        return {built.status, {}};
    auto detail = std::allocate_shared<VolumeRegionOwner>(
        std::pmr::polymorphic_allocator<VolumeRegionOwner>(&memory));
    detail->volume = std::move(tree.volume);
    detail->source = std::move(built.source);
    auto* source = detail->source.get();
    return {Status::ready, {std::move(detail), source}};
}

class NativeProvider final : public RegionalMovementProvider {
public:
    NativeProvider(RgnRegionalNativeLoad load, void* user, MovementBody body, uint64_t bytes)
        : load_(load), user_(user), body_(body), bytes_(bytes) {}

    RegionalMovementLoad
    load(SourceRevision region, WorkBudget& work, std::pmr::memory_resource& memory) override {
        RgnRegionalNativeView view{};
        const RgnRevision requested{region.identity, region.revision};
        uint64_t used{};
        const auto result =
            load_(user_, &requested, &view, bytes_, work.limit() - work.used(), &used);
        if (!work.consume(used))
            return {Status::workLimit, {}};
        if (result != rgnReady)
            return {regionalSourceStatus(result), {}};
        if (revision(view.region) != region)
            return {Status::stale, {}};
        const auto bounds =
            Aabb::fromCorners(vector(view.bounds.minimum), vector(view.bounds.maximum));
        const auto translation = vector(view.translation);
        if (!bounds || !translation.finite() || bool(view.ground) == bool(view.volume))
            return {Status::invalid, {}};
        RigidRotation rotation;
        std::optional<double> positionError, velocityError;
        if (view.frame) {
            const auto frame =
                RigidRotation::fromQuaternion(view.frame->scalar, vector(view.frame->vector));
            if (!frame || !std::isfinite(view.frame->maximumPositionError)
                || view.frame->maximumPositionError < 0
                || !std::isfinite(view.frame->maximumVelocityError)
                || view.frame->maximumVelocityError < 0)
                return {Status::invalid, {}};
            rotation = *frame;
            positionError = view.frame->maximumPositionError;
            velocityError = view.frame->maximumVelocityError;
        }
        auto built = view.ground ? ground(*view.ground, region, body_, bytes_, work, memory)
                                 : volume(*view.volume, region, body_, bytes_, work, memory);
        if (!built.source)
            return {built.status, {}};
        return {Status::ready,
                LoadedMovementRegion{std::move(built.source),
                                     *bounds,
                                     translation,
                                     rotation,
                                     positionError,
                                     velocityError}};
    }

private:
    const RgnRegionalNativeLoad load_;
    void* const user_;
    const MovementBody body_;
    const uint64_t bytes_;
};
} // namespace

rgn::NavigationBuild rgn_java::buildNativeRegionalPlan(const NavigationBuilder& builder,
                                                       RgnRegionalNativeLoad load,
                                                       void* user,
                                                       const rgn::RegionalMovementRequest& request,
                                                       uint64_t transferBytes,
                                                       uint64_t loadBytes,
                                                       rgn::WorkBudget& work,
                                                       std::pmr::memory_resource& memory,
                                                       RegionalMovementStatistics& statistics,
                                                       const RegionalStopOrigin* departure) {
    NativeProvider provider(load, user, request.body, transferBytes);
    return builder.buildRegional(provider, request, loadBytes, work, memory, statistics, departure);
}

RegionalRouteRefinement
rgn_java::refineNativeRegionalAttempt(const NavigationBuilder& builder,
                                      const RegionalRepairGuide& guide,
                                      uint64_t index,
                                      SourceRevision window,
                                      RgnRegionalNativeLoad load,
                                      void* user,
                                      RegionalMovementStatistics& statistics) {
    NativeProvider provider(load, user, guide.body, guide.physical.maximumTransferBytes);
    return builder.refineRegional(
        *guide.repair,
        guide.search,
        guide.path,
        index,
        provider,
        window,
        {guide.physical.maximumLookupBytes, guide.physical.maximumLoadBytes},
        *std::pmr::new_delete_resource(),
        nullptr,
        nullptr,
        &statistics);
}
