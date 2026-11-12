// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/movement/movement_catalogue.h>
#include <rgn/support/quota_resource.h>
#include <rgn/support/shared_resource_allocator.h>
#include "support/tracking_resource.h"
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
constexpr SourceRevision modelRevision{13, 2}, sourceRevision{7, 1};
constexpr std::size_t testBytes = 8192;
void require(bool value, const char* detail) {
    if (!value)
        throw std::runtime_error(detail);
}
MovementDescription description() {
    return {{10, 20, 20, 10},
            MovementMetric::spatial,
            {1, 2, 3},
            MovementContact::endpointSupport,
            EndpointSupport::any,
            {},
            {},
            false};
}
MovementRequest request() {
    return {{{}, {}, {}, 11}, {{4, 0, 0}, {}, {}, 22}, {1}, 2};
}
struct SamplerStatistics {
    unsigned calls{}, destroyed{};
    bool throwOnSample{};
};
class Pose final : public MovementPoseSampler {
public:
    explicit Pose(SamplerStatistics& statistics) : statistics_(statistics) {}
    ~Pose() override {
        ++statistics_.destroyed;
    }
    MovementPoseSample sample(SourceRevision revision,
                              const MovementRequest& input,
                              double elapsed,
                              WorkContext& context) const override {
        ++statistics_.calls;
        require(revision == modelRevision, "sampler receives the model revision");
        if (statistics_.throwOnSample)
            throw std::runtime_error("host pose failure");
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        return {MovementStatus::ready,
                elapsed == 0                ? input.initial.hostState
                : elapsed == input.duration ? input.terminal.hostState
                                            : 33};
    }

private:
    SamplerStatistics& statistics_;
};
// Test host: whole conservative body enclosure, zero gravity, no contacts.
// These are explicit fixture assumptions, not a production physical validator.
class World final : public MovementWorld {
public:
    SourceRevision version = sourceRevision;
    std::optional<Aabb> obstacle;
    SourceRevision revision() const noexcept override {
        return version;
    }
    Vec3 gravity() const noexcept override {
        return {};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}, {}, version};
        require(candidate.request().body.value == 1, "host receives the body");
        const auto bounds = trajectory.bounds(0, trajectory.duration());
        if (bounds.status != MovementStatus::ready || !bounds.bounds)
            return {bounds.status, {}, {}, version};
        const auto bodySweep = Aabb::fromCorners(bounds.bounds->minimum() - Vec3{.2, .5, .2},
                                                 bounds.bounds->maximum() + Vec3{.2, .5, .2});
        if (obstacle && bodySweep->overlaps(*obstacle))
            return {MovementStatus::refused,
                    MovementRefusal::collision,
                    MovementCoverage::wholeMovement,
                    version};
        return {MovementStatus::ready, {}, MovementCoverage::wholeMovement, version};
    }
};
MovementPreparation
prepare(const MovementModel& model, World& world, MovementRequest input = request()) {
    WorkBudget work(1000);
    return prepareMovement(
        model, input, world, {testBytes, 1e-8, 1e-8}, work, *std::pmr::new_delete_resource());
}
std::shared_ptr<QuotaResource> quota(rgn_tests::TrackingResource& upstream,
                                     std::size_t bytes = testBytes) {
    // The caller explicitly owns this fixed quota controller separately from
    // the allocation payload it measures, as documented by QuotaResource.
    return std::make_shared<QuotaResource>(bytes, upstream);
}
void composition() {
    rgn_tests::TrackingResource upstream;
    auto memory = quota(upstream);
    World world;
    auto input = request();
    input.terminal.hostState = input.initial.hostState;
    const auto plain = MovementBuilder(description()).build(modelRevision, {}, memory);
    const auto legacy = MovementBuilder(description()).build(modelRevision);
    require(plain.status == MovementStatus::ready && legacy.status == MovementStatus::ready,
            "both public creation paths produce native models");
    const auto a = prepare(*plain.model, world, input), b = prepare(*legacy.model, world, input);
    require(a.candidate && b.candidate && a.candidate->program().cost == b.candidate->program().cost
                && a.candidate->program().priority == b.candidate->program().priority,
            "allocator choice preserves native program semantics");
    WorkBudget work(100);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    require(plain.model->sample(*a.candidate, 1, context).sample.position
                == legacy.model->sample(*b.candidate, 1, context).sample.position,
            "allocator choice preserves the same reference curve");
    SamplerStatistics statistics;
    auto pose = std::allocate_shared<Pose>(SharedResourceAllocator<Pose>(memory), statistics);
    const auto configured = MovementBuilder(description()).build(modelRevision, pose, memory);
    require(configured.model && statistics.calls == 0, "creation never executes a callback");
    const auto candidate = prepare(*configured.model, world);
    require(candidate.candidate.has_value(), "independent sampler prepares a changing pose");
    const auto sampled = sampleMovement(*configured.model,
                                        *candidate.candidate,
                                        1,
                                        world,
                                        testBytes,
                                        work,
                                        *std::pmr::new_delete_resource());
    require(sampled.status == MovementStatus::ready && sampled.sample.hostState == 33,
            "bounded model invokes its actual independent pose sampler");
}
void resources() {
    rgn_tests::TrackingResource upstream;
    auto measured = quota(upstream);
    auto plain = MovementBuilder(description()).build(modelRevision, {}, measured);
    require(plain.model && measured->resident() > 0, "actual model/control allocation is charged");
    const auto plainBytes = measured->resident();
    plain.model.reset();
    require(upstream.live == 0, "model allocation returned");
    auto shortMemory = quota(upstream, plainBytes - 1);
    const auto refused = MovementBuilder(description()).build(modelRevision, {}, shortMemory);
    require(refused.status == MovementStatus::memoryLimit && !refused.model && upstream.live == 0,
            "one-byte-short cap refuses without publishing or leaking");
    auto exact = quota(upstream, plainBytes);
    auto first = MovementBuilder(description()).build(modelRevision, {}, exact);
    require(first.model && exact->resident() == plainBytes, "measured exact cap succeeds");
    const auto second = MovementBuilder(description()).build(modelRevision, {}, exact);
    require(second.status == MovementStatus::memoryLimit && !second.model
                && exact->resident() == plainBytes,
            "simultaneous models share the caller cap");
    first.model.reset();
    auto reused = MovementBuilder(description()).build(modelRevision, {}, exact);
    require(reused.model && exact->resident() == plainBytes,
            "released capacity is reusable without growing the grant");
    reused.model.reset();
    SamplerStatistics statistics;
    auto pose = std::allocate_shared<Pose>(SharedResourceAllocator<Pose>(measured), statistics);
    const auto samplerBytes = measured->resident();
    auto combined = MovementBuilder(description()).build(modelRevision, pose, measured);
    require(combined.model && measured->resident() > samplerBytes,
            "sampler and model use the same quota");
    const auto totalBytes = measured->resident();
    pose.reset();
    combined.model.reset();
    require(upstream.live == 0, "combined payload returned");
    for (const auto cap : {totalBytes - 1, totalBytes}) {
        auto shared = quota(upstream, cap);
        auto callback =
            std::allocate_shared<Pose>(SharedResourceAllocator<Pose>(shared), statistics);
        const auto built = MovementBuilder(description()).build(modelRevision, callback, shared);
        require((built.status == MovementStatus::ready) == (cap == totalBytes),
                "combined sampler/model cap is enforced from actual bytes");
        require(built.model ? shared->resident() == totalBytes : shared->resident() == samplerBytes,
                "failure leaves only the caller's existing sampler allocation");
    }
    require(upstream.live == 0, "all boundary attempts reclaimed");
}
void lifetime() {
    rgn_tests::TrackingResource upstream;
    SamplerStatistics statistics;
    auto memory = quota(upstream);
    std::weak_ptr<std::pmr::memory_resource> resourceObserver = memory;
    auto pose = std::allocate_shared<Pose>(SharedResourceAllocator<Pose>(memory), statistics);
    std::weak_ptr<const MovementPoseSampler> poseObserver = pose;
    auto built = MovementBuilder(description()).build(modelRevision, pose, memory);
    require(bool(built.model), "lifetime model created");
    std::weak_ptr<const MovementModel> modelObserver = built.model;
    auto captured = built.model;
    built.model.reset();
    pose.reset();
    memory.reset();
    require(!resourceObserver.expired() && !poseObserver.expired() && statistics.destroyed == 0,
            "capture owns resource and callback after input owners disappear");
    World world;
    require(prepare(*captured, world).candidate.has_value(), "surviving capture remains usable");
    captured.reset();
    require(modelObserver.expired() && poseObserver.expired() && statistics.destroyed == 1,
            "last strong model reference destroys its callback exactly once");
    require(!resourceObserver.expired() && upstream.live > 0,
            "weak control blocks still own their allocation resource");
    modelObserver.reset();
    require(!resourceObserver.expired(), "sampler weak control also retains the resource");
    poseObserver.reset();
    require(resourceObserver.expired() && upstream.live == 0,
            "last weak release reclaims controls and resource without dangling PMR");
}
class ThrowingResource final : public std::pmr::memory_resource {
    void* do_allocate(std::size_t, std::size_t) override {
        throw std::runtime_error("custom resource failure");
    }
    void do_deallocate(void*, std::size_t, std::size_t) override {}
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
void failures() {
    rgn_tests::TrackingResource upstream;
    SamplerStatistics statistics;
    auto memory = quota(upstream);
    auto pose = std::make_shared<Pose>(statistics);
    const auto references = pose.use_count();
    auto invalid = description();
    invalid.limits.maximumSpeed = std::numeric_limits<double>::quiet_NaN();
    require(MovementBuilder(invalid).build(modelRevision, pose, memory).status
                == MovementStatus::invalidSettings,
            "invalid settings rejected before allocation");
    require(
        MovementBuilder(description()).poseFromWorld(true).build(modelRevision, pose, memory).status
            == MovementStatus::invalidSettings,
        "two competing pose owners rejected");
    require(MovementBuilder(description()).build(modelRevision, pose, {}).status
                == MovementStatus::invalidSettings,
            "missing resource is not silently replaced");
    require(upstream.allocations == 0 && statistics.calls == 0 && pose.use_count() == references,
            "invalid creation has no allocation, callback or capture side effect");
    upstream.refuse = true;
    const auto refused = MovementBuilder(description()).build(modelRevision, pose, memory);
    require(refused.status == MovementStatus::allocationFailure && !refused.model
                && memory->allocationFailed() && !memory->exhausted() && upstream.live == 0,
            "upstream failure remains distinct from caller quota exhaustion");
    require(pose.use_count() == references, "allocation failure releases the attempted capture");
    auto throwing = std::make_shared<ThrowingResource>();
    const auto exceptional = MovementBuilder(description()).build(modelRevision, pose, throwing);
    require(exceptional.status == MovementStatus::allocationFailure && !exceptional.model,
            "nonstandard upstream exception cannot escape noexcept or publish a model");
    upstream.refuse = false;
    statistics.throwOnSample = true;
    const auto created = MovementBuilder(description()).build(modelRevision, pose, memory);
    World world;
    require(created.model
                && prepare(*created.model, world).status == MovementStatus::callbackFailure,
            "host callback failure is still handled by real native preparation");
}
void consumers() {
    rgn_tests::TrackingResource upstream, catalogueMemory;
    SamplerStatistics statistics;
    std::weak_ptr<QuotaResource> resourceObserver;
    std::shared_ptr<const MovementModel> selected;
    {
        auto memory = quota(upstream);
        resourceObserver = memory;
        auto pose = std::allocate_shared<Pose>(SharedResourceAllocator<Pose>(memory), statistics);
        const auto model = MovementBuilder(description()).build(modelRevision, pose, memory);
        require(bool(model.model), "consumer model creation");
        const std::array durations{2.};
        const std::array entries{
            MovementCatalogueInput{"host-defined", modelRevision, model.model, {10, durations}}};
        WorkBudget work(1000);
        auto catalogue = MovementCatalogueBuilder().entries(entries).build(
            {50, 1}, {1, 64, 1, testBytes}, work, catalogueMemory);
        require(catalogue.catalogue.has_value(),
                "real catalogue captures the bounded external model");
        selected = catalogue.catalogue->find("host-defined")->choice().model;
    }
    require(catalogueMemory.live == 0 && !resourceObserver.expired() && statistics.destroyed == 0,
            "selected model does not retain the directory and survives all input owners");
    World world;
    const auto ready = prepare(*selected, world);
    require(ready.candidate.has_value(), "captured model prepares through common physics");
    WorkBudget work(100);
    const auto sample = sampleMovement(
        *selected, *ready.candidate, 1, world, testBytes, work, *std::pmr::new_delete_resource());
    require(sample.status == MovementStatus::ready && sample.sample.hostState == 33,
            "captured independent sampler remains executable");
    world.obstacle = Aabb::fromCorners({1.9, -.1, -.1}, {2.1, .1, .1});
    const auto blocked = prepare(*selected, world);
    require(blocked.status == MovementStatus::refused
                && blocked.refusal == MovementRefusal::collision,
            "allocation/ownership does not weaken whole-body obstacle validation");
    ++world.version.revision;
    require(sampleMovement(*selected,
                           *ready.candidate,
                           1,
                           world,
                           testBytes,
                           work,
                           *std::pmr::new_delete_resource())
                    .status
                == MovementStatus::stale,
            "retained model cannot replay a stale physical candidate");
    selected.reset();
    require(resourceObserver.expired() && upstream.live == 0 && statistics.destroyed == 1,
            "last actual consumer releases the callback, control blocks and resource");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one allocation category required");
        const std::string_view category = argv[1];
        if (category == "composition")
            composition();
        else if (category == "resources")
            resources();
        else if (category == "lifetime")
            lifetime();
        else if (category == "failures")
            failures();
        else if (category == "consumers")
            consumers();
        else
            throw std::runtime_error("unknown allocation category");
        std::printf("movement allocation %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "movement allocation: %s\n", error.what());
        return 1;
    }
}
