// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_catalogue.h>
#include <rgn/planning/volume_movement.h>
#include "support/box_world.h"
#include "support/tracking_resource.h"
#include "support/volume_scene.h"
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>

namespace {
using namespace rgn;
using Status = MovementCatalogueStatus;
constexpr MovementCatalogueLimits limits{64, 4096, 128, 1 << 20};
constexpr std::uint64_t credits = 1000000;
const std::array<double, 2> durations{1, 2};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
MovementDescription description() {
    return {{10, 20, 20, 10},
            MovementMetric::spatial,
            {1, 2, 3},
            MovementContact::endpointSupport,
            EndpointSupport::any,
            {},
            {}};
}
MovementCatalogueInput input(std::string_view name, SourceRevision version) {
    return {name, version, description(), {20, durations}};
}
MovementCatalogueBuild build(std::span<const MovementCatalogueInput> entries,
                             WorkBudget& work,
                             std::pmr::memory_resource& memory,
                             MovementCatalogueLimits caps = limits) {
    return MovementCatalogueBuilder().entries(entries).build({40, 1}, caps, work, memory);
}
struct MutableModel final : MovementModel {
    std::shared_ptr<const MovementModel> inner = MovementBuilder(description()).build({9, 1}).model;
    SourceRevision version{9, 1};
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementPrediction predict(const MovementRequest& r, Vec3 g, WorkContext& c) const override {
        return inner->predict(r, g, c);
    }
    MovementSampleResult
    sample(const MovementCandidate& r, double t, WorkContext& c) const override {
        return inner->sample(r, t, c);
    }
    MovementBoundsResult
    bounds(const MovementCandidate& r, double a, double b, WorkContext& c) const override {
        return inner->bounds(r, a, b, c);
    }
};
void composition() {
    rgn_tests::TrackingResource memory;
    WorkBudget work(credits);
    MovementCatalogueBuild result{Status::invalidSettings, {}, {}};
    const std::string key(80, 'a');
    {
        std::string borrowed = key;
        std::array<double, 2> times{1, 2};
        std::array entries{input("zeta", {2, 1}), input(borrowed, {1, 1})};
        entries[1].generation.durations = times;
        result = build(entries, work, memory);
        borrowed.assign(80, 'b');
        times[0] = 9;
    }
    require(result.status == Status::ready && result.catalogue, "catalogue owns caller inputs");
    const auto& catalogue = *result.catalogue;
    const auto entry = catalogue.find(key);
    require(entry && entry->key() == key && entry->choice().durations[0] == 1,
            "key and durations copied");
    require(catalogue.entries().front() == entry && !catalogue.find("walk")
                && !catalogue.find("unknown"),
            "sorted lookup, no hidden behaviors");
    require(catalogue.revision() == SourceRevision{40, 1}
                && entry->modelRevision() == SourceRevision{1, 1} && entry->description(),
            "both provenance and declarative data available");
    const auto empty = build({}, work, memory);
    require(empty.catalogue && empty.catalogue->entries().empty(),
            "empty availability is explicit, not all movements");
    std::array duplicate{input("same", {3, 1}), input("same", {4, 1})};
    require(build(duplicate, work, memory).status == Status::duplicateKey,
            "duplicate input refuses independent of values");
    auto invalid = input("broken", {3, 1});
    std::get<MovementDescription>(invalid.definition).limits.maximumDuration = 0;
    require(build(std::span{&invalid, 1}, work, memory).status == Status::invalidSettings,
            "same declaration validator as MovementBuilder");
    const std::array<double, 1> badTime{std::numeric_limits<double>::quiet_NaN()};
    invalid = input("bad-time", {4, 1});
    invalid.generation.durations = badTime;
    require(build(std::span{&invalid, 1}, work, memory).status == Status::invalidSettings,
            "nonfinite duration refused");
    invalid.generation.durations = {};
    require(build(std::span{&invalid, 1}, work, memory).status == Status::invalidSettings,
            "empty durations are not a disable sentinel");
}
void revisions() {
    rgn_tests::TrackingResource memory;
    WorkBudget work(credits);
    const std::array first{input("alpha", {1, 1}), input("beta", {2, 1})};
    auto original = build(first, work, memory);
    require(bool(original.catalogue), "base catalogue");
    std::weak_ptr<const CatalogueMovement> retired = original.catalogue->find("alpha");
    auto beta = original.catalogue->find("beta");
    const std::array added{input("gamma", {3, 1})}, changed{input("alpha", {1, 2})};
    auto next = MovementCatalogueBuilder()
                    .base(*original.catalogue)
                    .entries(added)
                    .replace(changed)
                    .build({40, 2}, limits, work, memory);
    require(next.catalogue && next.catalogue->entries().size() == 3
                && next.statistics.sharedEntries == 1,
            "version shares unchanged entries");
    require(next.catalogue->find("beta") == beta
                && original.catalogue->find("alpha")->modelRevision() == SourceRevision{1, 1}
                && next.catalogue->find("alpha")->modelRevision() == SourceRevision{1, 2},
            "no mutation of previous version");
    require(MovementCatalogueBuilder()
                    .base(*original.catalogue)
                    .entries(added)
                    .build({40, 1}, limits, work, memory)
                    .status
                == Status::revisionConflict,
            "changed catalogue cannot reuse base revision");
    const std::array unknown{input("absent", {7, 1})};
    require(MovementCatalogueBuilder()
                    .base(*original.catalogue)
                    .replace(unknown)
                    .build({40, 2}, limits, work, memory)
                    .status
                == Status::unknownKey,
            "replace requires existing key");
    require(MovementCatalogueBuilder()
                    .base(*original.catalogue)
                    .entries(changed)
                    .build({40, 2}, limits, work, memory)
                    .status
                == Status::duplicateKey,
            "add never implicitly replaces");
    const std::array reused{input("alpha", {1, 1})};
    require(MovementCatalogueBuilder()
                    .base(*original.catalogue)
                    .replace(reused)
                    .build({40, 2}, limits, work, memory)
                    .status
                == Status::revisionConflict,
            "live old and new model cannot share identity/version");
    original.catalogue.reset();
    require(retired.expired() && next.catalogue->find("beta") == beta,
            "new version retains entries, not ancestor directory");
    auto opaque = std::make_shared<MutableModel>();
    const std::array external{MovementCatalogueInput{
        "custom", opaque->version, std::shared_ptr<const MovementModel>(opaque), {20, durations}}};
    auto ext = build(external, work, memory);
    require(ext.catalogue && ext.statistics.externalModels == 1
                && !ext.catalogue->find("custom")->description(),
            "opaque extension identified and accounted separately");
    ++opaque->version.revision;
    require(build(external, work, memory).status == Status::stale,
            "mismatching host revision refused");
    require(
        MovementCatalogueBuilder().base(*ext.catalogue).build({40, 2}, limits, work, memory).status
            == Status::stale,
        "changed inherited host model cannot be republished");
}
void lifetime() {
    rgn_tests::TrackingResource memory;
    WorkBudget work(credits);
    std::shared_ptr<const MovementModel> retained;
    std::weak_ptr<const MovementModel> weak;
    {
        const std::array entries{input("owned", {1, 1})};
        auto built = build(entries, work, memory);
        require(bool(built.catalogue), "model owner built");
        retained = built.catalogue->find("owned")->choice().model;
        weak = retained;
    }
    require(memory.live > 0 && !weak.expired(), "model allocation survives catalogue and builder");
    WorkContext context{work, memory};
    const MovementRequest request{{{0, 0, 0}, {}, {}, 0}, {{1, 0, 0}, {}, {}, 0}, {1}, 2};
    require(retained->predict(request, {}, context).status == MovementStatus::ready,
            "retained model remains callable");
    retained.reset();
    require(weak.expired() && memory.live > 0,
            "weak control retains its allocator owner after model destruction");
    weak.reset();
    require(memory.live == 0, "last weak reference releases PMR control and owner safely");
    for (unsigned iteration = 0; iteration < 32; ++iteration) {
        const std::array entries{input("repeated", {iteration, 1})};
        auto built = build(entries, work, memory);
        require(bool(built.catalogue), "repeated catalogue construction");
    }
    require(memory.live == 0, "repeated snapshots leave no retained payload");
}
void resources() {
    const std::array entries{input("alpha", {1, 1}), input("beta", {2, 1})};
    rgn_tests::TrackingResource reference;
    WorkBudget work(credits);
    auto good = build(entries, work, reference);
    require(bool(good.catalogue), "reference catalogue");
    const auto needed = good.statistics.work, peak = good.statistics.peakBytes,
               allocations = reference.allocations;
    std::printf(
        "catalogue entries=%zu durations=%zu work=%llu local-resident=%zu local-peak=%zu quota-object=%zu upstream-live=%zu allocations=%zu\n",
        good.statistics.entries,
        good.statistics.durations,
        static_cast<unsigned long long>(needed),
        good.statistics.residentBytes,
        peak,
        good.statistics.quotaControlBytes,
        reference.live,
        allocations);
    good.catalogue.reset();
    require(reference.live == 0, "reference released");
    WorkBudget exact(needed), shortWork(needed - 1);
    auto bounded = limits;
    bounded.maximumBytes = peak;
    require(build(entries, exact, reference, bounded).catalogue.has_value(),
            "exact byte and work limits pass");
    require(build(entries, shortWork, reference).status == Status::workLimit && reference.live == 0,
            "one credit short yields no partial output");
    bounded.maximumBytes = peak - 1;
    require(build(entries, work, reference, bounded).status == Status::memoryLimit
                && reference.live == 0,
            "peak includes construction scratch");
    for (std::size_t failed = 0; failed < allocations; ++failed) {
        rgn_tests::TrackingResource memory;
        memory.successfulLimit = failed;
        WorkBudget budget(credits);
        const auto result = build(entries, budget, memory);
        require(result.status == Status::allocationFailure && !result.catalogue && memory.live == 0,
                "each upstream allocation failure is atomic and leak-free");
    }
    for (unsigned cap = 0; cap < 3; ++cap) {
        auto reduced = limits;
        if (cap == 0)
            reduced.maximumEntries = 1;
        else if (cap == 1)
            reduced.maximumKeyBytes = 8;
        else
            reduced.maximumDurations = 3;
        const auto result = build(entries, work, reference, reduced);
        const std::array expected{Status::entryLimit, Status::keyLimit, Status::durationLimit};
        require(result.status == expected[cap] && !result.catalogue && reference.live == 0,
                "collection limits cover totals, not only each entry");
    }
    auto old = build(entries, work, reference);
    reference.refuse = true;
    auto refused =
        MovementCatalogueBuilder().base(*old.catalogue).build({40, 2}, limits, work, reference);
    reference.refuse = false;
    require(refused.status == Status::allocationFailure && !refused.catalogue
                && old.catalogue->find("alpha"),
            "failed new version preserves existing catalogue");
    struct Capped final : std::pmr::memory_resource {
        rgn_tests::TrackingResource backing;
        std::size_t limit;
        explicit Capped(std::size_t limit) : limit(limit) {}
        void* do_allocate(std::size_t bytes, std::size_t alignment) override {
            if (bytes > limit - backing.live)
                throw std::bad_alloc();
            return backing.allocate(bytes, alignment);
        }
        void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override {
            backing.deallocate(p, bytes, alignment);
        }
        bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
            return this == &other;
        }
    } capped(reference.peak);
    auto first = build(entries, work, capped);
    require(bool(first.catalogue), "bounded common upstream admits reference");
    auto simultaneous =
        MovementCatalogueBuilder().base(*first.catalogue).build({40, 2}, limits, work, capped);
    require(simultaneous.status == Status::allocationFailure && !simultaneous.catalogue
                && first.catalogue->find("alpha"),
            "common upstream bounds simultaneously live versions, including quota control");
    first.catalogue.reset();
    require(capped.backing.live == 0, "all common upstream payload released");
}
void integration() {
    rgn_tests::TrackingResource memory;
    WorkBudget work(credits);
    rgn_tests::BoxWorld world;
    const std::array entries{input("host.action", {1, 1})};
    auto built = build(entries, work, memory);
    require(bool(built.catalogue), "physical catalogue");
    const auto model = built.catalogue->find("host.action")->choice().model;
    const MovementRequest request{
        {{0, 0, 0}, {}, MovementSupport{1}, 0}, {{4, 0, 0}, {}, MovementSupport{1}, 0}, {1}, 2};
    auto prepared = prepareMovement(*model, request, world, {4096, 1e-7, 1e-7}, work, memory);
    require(prepared.status == MovementStatus::ready && prepared.candidate->program().cost == 4,
            "catalogue model uses real preparation and objective");
    world.obstacles.push_back(rgn_tests::box({1.9, -1, -1}, {2.1, 1, 1}));
    require(prepareMovement(*model, request, world, {4096, 1e-7, 1e-7}, work, memory).status
                == MovementStatus::refused,
            "cheap movement never bypasses body collision");
    rgn_tests::BoxVolumeGeometry geometry;
    SparseVolumeBuilder builder;
    auto volume = builder.build(geometry,
                                {rgn_tests::box({0, 0, 0}, {8, 8, 8}), {}, {60, 1}},
                                VolumeSettings(2),
                                {1024, 1 << 20, 1 << 20},
                                work,
                                memory);
    require(bool(volume.volume), "Volume source fixture");
    const std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
    VolumeMovementBuild source;
    std::weak_ptr<const MovementModel> soleSourceModel;
    {
        const std::array sourceEntries{input("source.action", {5, 1})};
        auto owner = build(sourceEntries, work, memory);
        const std::array choices{owner.catalogue->find("source.action")->choice()};
        soleSourceModel = choices.front().model;
        source = buildVolumeMovementSource(*volume.volume,
                                           {{1, 2, 1}, {}, {}, 0},
                                           {{5, 2, 1}, {}, {}, 0},
                                           variants,
                                           choices,
                                           {1},
                                           {1 << 20, 1 << 20, 64},
                                           {61, 1},
                                           work,
                                           memory);
    }
    require(source.status == SearchSourceStatus::ready && source.statistics.choices == 2,
            "existing Volume source consumes effective choices");
    WorkContext context{work, memory};
    struct Count final : MovementTransitionSink {
        unsigned offers{};
        bool offer(const MovementTransition&) override {
            ++offers;
            return true;
        }
    } sink;
    require(!soleSourceModel.expired()
                && source.source->expand(source.initialState, sink, context)
                       == SearchSourceStatus::ready
                && sink.offers > 0,
            "source keeps model callable after all catalogue/input owners retire");
    source.source.reset();
    require(soleSourceModel.expired(), "last source releases the catalogue-created model");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one catalogue category");
        const std::string_view category = argv[1];
        if (category == "composition")
            composition();
        else if (category == "revisions")
            revisions();
        else if (category == "lifetime")
            lifetime();
        else if (category == "resources")
            resources();
        else if (category == "integration")
            integration();
        else
            throw std::runtime_error("unknown catalogue category");
        std::printf("catalogue %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "catalogue: %s\n", e.what());
        return 1;
    }
}
