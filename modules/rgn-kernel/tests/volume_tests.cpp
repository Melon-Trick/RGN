// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/volume.h>
#include "support/tracking_resource.h"
#include "support/volume_scene.h"
#include <algorithm>
#include <array>
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <charconv>
#include <set>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
using rgn_tests::TrackingResource;
constexpr std::size_t scratchBytes = 1 << 20, retainedBytes = 1 << 22, maximumCells = 1 << 20;
constexpr std::uint64_t credits = 100000000;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
using rgn_tests::box;
using rgn_tests::contains;
using Boxes = rgn_tests::BoxVolumeGeometry;
Aabb domain() {
    return box({0, 0, 0}, {16, 16, 16});
}
bool same(const Aabb& a, const Aabb& b) {
    return a.minimum() == b.minimum() && a.maximum() == b.maximum();
}
Boxes geometry() {
    Boxes value;
    value.solids.push_back(box({6, 6, 6}, {10, 10, 10}));
    return value;
}
VolumeBuildResult build(VolumeGeometry& geometry,
                        std::pmr::memory_resource& memory,
                        std::uint32_t depth = 4,
                        VolumeBuildLimits limits = {scratchBytes, retainedBytes, maximumCells},
                        Aabb bounds = domain(),
                        Vec3 origin = {},
                        SourceRevision revision = {22, 1}) {
    SparseVolumeBuilder builder;
    VolumeBuilder& contract = builder;
    WorkBudget work(credits);
    return contract.build(
        geometry, {bounds, origin, revision}, VolumeSettings(depth), limits, work, memory);
}
struct Collect final : VolumeCellSink {
    std::vector<VolumeCell> cells;
    bool offer(const VolumeCell& cell) override {
        cells.push_back(cell);
        return true;
    }
};
std::vector<VolumeCell> leaves(const Volume& volume) {
    WorkBudget work(credits);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    Collect out;
    require(volume.visit(volume.bounds(), out, scratchBytes, context).status == VolumeStatus::ready,
            "complete leaf traversal");
    return out.cells;
}
void construction() {
    TrackingResource memory;
    Boxes empty;
    auto open = build(empty, memory, 1000, {0, 0, 1});
    require(open.status == VolumeStatus::ready && open.volume && open.statistics.cells == 1
                && open.statistics.freeLeaves == 1 && open.statistics.branches == 0
                && open.statistics.retainedBytes == 0,
            "homogeneous region needs no dynamic descriptors or depth-dependent storage");
    Boxes full;
    full.solids.push_back(domain());
    auto occupied = build(full, memory);
    require(occupied.status == VolumeStatus::ready && occupied.statistics.blockedLeaves == 1,
            "whole solid region");
    VolumeBuildResult saved{VolumeStatus::invalidInput, {}, {}};
    {
        auto source = geometry();
        saved = build(source, memory, 3);
    }
    require(saved.status == VolumeStatus::ready && saved.volume,
            "candidate owns data independently of geometry callback lifetime");
    require(saved.volume->fullyKnown(), "known mixed geometry is still fully available");
    const auto& volume = *saved.volume;
    const auto cells = leaves(volume);
    const auto& stats = volume.statistics();
    require(cells.size() == stats.leaves && stats.cells == 1 + 8 * stats.branches
                && stats.leaves == 1 + 7 * stats.branches,
            "complete adaptive subdivision");
    require(stats.classifications == stats.cells && stats.freeLeaves && stats.blockedLeaves
                && stats.mixedLeaves,
            "classified every logical cell, including implicit leaves");
    double coverage = 0;
    std::set<std::uint32_t> identities;
    auto oracle = geometry();
    WorkBudget work(credits);
    WorkContext context{work, memory};
    for (const auto& leaf : cells) {
        require(leaf.leaf && leaf.depth <= 3 && identities.insert(leaf.id.value).second,
                "distinct leaf identities");
        const auto extent = leaf.bounds.maximum() - leaf.bounds.minimum();
        coverage += extent.x * extent.y * extent.z;
        const auto located = volume.locate(leaf.bounds.center(), context),
                   byIdentity = volume.cell(leaf.id, scratchBytes, context);
        require(located.status == VolumeStatus::ready && located.cell->id == leaf.id
                    && byIdentity.status == VolumeStatus::ready
                    && same(leaf.bounds, byIdentity.cell->bounds)
                    && byIdentity.cell->region == leaf.region
                    && byIdentity.cell->depth == leaf.depth,
                "point and identity reconstruction agree on adaptive cells");
        const auto exact = oracle.classify(leaf.bounds, context);
        if (leaf.region == VolumeRegion::free || leaf.region == VolumeRegion::blocked)
            require(exact.region == leaf.region,
                    "whole-cell guarantee matches independent box geometry");
    }
    require(coverage == 16 * 16 * 16,
            "leaf partition covers domain without positive-volume gaps/overlap");
    for (std::size_t i = 0; i < stats.cells; ++i) {
        const auto cell = volume.cell({static_cast<std::uint32_t>(i)}, scratchBytes, context);
        require(cell.status == VolumeStatus::ready && contains(volume.bounds(), cell.cell->bounds),
                "every implicit or branch identity resolves");
    }
    saved.volume.reset();
    require(memory.live == 0,
            "owned descriptors reclaimed, homogeneous controls excluded from PMR");
}
void queries() {
    TrackingResource memory;
    auto source = geometry();
    source.missing.push_back(box({12, 0, 0}, {16, 16, 16}));
    auto built = build(source, memory);
    require(built.status == VolumeStatus::ready && built.statistics.unknownLeaves,
            "partial availability retained");
    const auto& volume = *built.volume;
    require(!volume.fullyKnown(), "semantic availability metadata independent of graph search");
    const auto all = leaves(volume);
    WorkBudget work(credits);
    WorkContext context{work, memory};
    const auto below = std::nextafter(8., 0.), above = std::nextafter(8., 16.);
    for (const auto query : {box({1, 1, 1}, {3, 3, 3}),
                             box({4, 5, 7}, {11, 9, 9}),
                             box({8, 0, 0}, {8, 16, 16}),
                             box({0, 8, 8}, {16, 8, 8}),
                             box({8, 8, 8}, {8, 8, 8}),
                             box({below, above, below}, {below, above, below}),
                             box({above, below, above}, {above, below, above}),
                             domain()}) {
        Collect selected;
        const auto visited = volume.visit(query, selected, scratchBytes, context);
        require(visited.status == VolumeStatus::ready, "bounded regional traversal");
        std::vector<std::uint32_t> expected, actual;
        for (const auto& cell : all)
            if (cell.bounds.overlaps(query))
                expected.push_back(cell.id.value);
        for (const auto& cell : selected.cells)
            actual.push_back(cell.id.value);
        require(actual == expected,
                "pruning preserves leaf order and exact face, edge and corner contacts");
    }
    const auto center = volume.locate({4, 8, 8}, context);
    require(center.status == VolumeStatus::ready && center.cell->region == VolumeRegion::free,
            "point is in known free space");
    const auto small =
        volume.classify(box({3.75, 7.75, 7.75}, {4.25, 8.25, 8.25}), scratchBytes, context);
    const auto body = volume.classify(box({1, 7, 7}, {7, 9, 9}), scratchBytes, context);
    require(small.check.status == VolumeStatus::ready && small.check.region == VolumeRegion::free
                && body.check.status == VolumeStatus::ready
                && body.check.region == VolumeRegion::mixed,
            "finite body envelope is not certified by its free center");
    require(volume.classify(box({14, 2, 2}, {15, 3, 3}), scratchBytes, context).check.region
                == VolumeRegion::unknown,
            "unavailable region never free");
    require(volume.classify(domain(), scratchBytes, context).check.region
                == VolumeRegion::mixedUnknown,
            "whole query preserves partial availability");
    for (const auto point : {Vec3{}, Vec3{8, 8, 8}, Vec3{16, 16, 16}})
        require(volume.locate(point, context).status == VolumeStatus::ready,
                "closed domain boundaries");
    require(volume.locate({17, 8, 8}, context).status == VolumeStatus::outside
                && volume.classify(box({-1, 0, 0}, {1, 1, 1}), scratchBytes, context).check.status
                       == VolumeStatus::outside,
            "out-of-domain is not clipped or missing data");
    struct Stop final : VolumeCellSink {
        unsigned calls{};
        bool offer(const VolumeCell&) override {
            return ++calls < 3;
        }
    } stop;
    require(volume.visit(domain(), stop, scratchBytes, context).status == VolumeStatus::stopped
                && stop.calls == 3,
            "sink stop ends enumeration immediately");
    struct Throw final : VolumeCellSink {
        bool offer(const VolumeCell&) override {
            throw std::runtime_error("explicit callback fault");
        }
    } fault;
    require(volume.visit(domain(), fault, scratchBytes, context).status
                == VolumeStatus::callbackFailure,
            "sink exceptions typed");
    struct Exhaust final : VolumeCellSink {
        WorkBudget& work;
        explicit Exhaust(WorkBudget& work) : work(work) {}
        bool offer(const VolumeCell&) override {
            (void)work.consume(std::numeric_limits<std::uint64_t>::max());
            throw std::runtime_error("fault after exhaustion");
        }
    } exhaust(work);
    require(volume.visit(domain(), exhaust, scratchBytes, context).status
                == VolumeStatus::workLimit,
            "sink exception cannot mask latched work refusal");
}
void precision() {
    TrackingResource memory;
    auto source = geometry();
    const Vec3 origin{1e12, -1e12, 1e12};
    auto translated =
        build(source, memory, 4, {scratchBytes, retainedBytes, maximumCells}, domain(), origin);
    auto local = build(source, memory);
    require(translated.status == VolumeStatus::ready && translated.volume->origin() == origin,
            "explicit double frame metadata");
    WorkBudget work(credits);
    WorkContext context{work, memory};
    for (const auto point : {Vec3{.25, .5, .75}, Vec3{8, 8, 8}, Vec3{15.75, 15.5, 15.25}}) {
        const auto a = local.volume->locate(point, context),
                   b = translated.volume->locate(point, context);
        require(a.cell->id == b.cell->id && same(a.cell->bounds, b.cell->bounds),
                "local offsets unaffected by large absolute origin");
    }
    struct Corner final : VolumeGeometry {
        SourceRevision revision() const noexcept override {
            return {1, 1};
        }
        VolumeCheck classify(const Aabb& box, WorkContext&) override {
            return {VolumeStatus::ready,
                    box.minimum() == Vec3{} ? VolumeRegion::mixed : VolumeRegion::free};
        }
    } corner;
    auto deep = build(corner,
                      memory,
                      1000,
                      {scratchBytes, retainedBytes, maximumCells},
                      box({0, 0, 0}, {1, 1, 1}));
    require(deep.status == VolumeStatus::ready && deep.statistics.deepestLeaf == 1000
                && deep.statistics.branches == 1000,
            "no hidden 21/53-level cap or native recursive stack");
    const auto deepest = deep.volume->locate({}, context);
    const auto recovered = deep.volume->cell(deepest.cell->id, scratchBytes, context);
    require(deepest.status == VolumeStatus::ready && deepest.cell->depth == 1000
                && recovered.status == VolumeStatus::ready
                && same(deepest.cell->bounds, recovered.cell->bounds),
            "deep identity reconstruction remains precise");
    for (unsigned depth : {21, 22}) {
        const auto point = Vec3{std::ldexp(1.5, -static_cast<int>(depth)), 0, 0};
        const auto located = deep.volume->locate(point, context);
        require(located.status == VolumeStatus::ready && located.cell->depth == depth,
                "nonzero octant at the packed path boundary");
        const auto indexed = deep.volume->cell(located.cell->id, scratchBytes, context);
        require(indexed.status == VolumeStatus::ready
                    && (indexed.statistics.peakTemporaryBytes == 0) == (depth == 21)
                    && same(located.cell->bounds, indexed.cell->bounds),
                "packed suffix and spilled ancestry preserve order and actual scratch bytes");
    }
    require(deep.volume->cell(deepest.cell->id, 0, context).status
                == VolumeStatus::temporaryMemoryLimit,
            "a deep identity still needs a spill quota");
    memory.refuse = true;
    const auto denied = deep.volume->cell(deepest.cell->id, scratchBytes, context);
    memory.refuse = false;
    require(denied.status == VolumeStatus::allocationFailure && !denied.cell,
            "allocation refusal remains explicit when identity ancestry spills");
    struct Mixed final : VolumeGeometry {
        SourceRevision revision() const noexcept override {
            return {1, 1};
        }
        VolumeCheck classify(const Aabb&, WorkContext&) override {
            return {VolumeStatus::ready, VolumeRegion::mixed};
        }
    } mixed;
    const auto adjacent = std::nextafter(1., 2.);
    const auto tiny = box({1, 1, 1}, {adjacent, adjacent, adjacent});
    auto unsplittable = build(mixed, memory, 1, {scratchBytes, retainedBytes, maximumCells}, tiny);
    require(unsplittable.status == VolumeStatus::numericRange && !unsplittable.volume,
            "required nonrepresentable split refuses, no degenerate cells");
    auto coarse = build(mixed, memory, 0, {scratchBytes, retainedBytes, maximumCells}, tiny);
    require(coarse.status == VolumeStatus::ready && coarse.statistics.mixedLeaves == 1,
            "explicit coarse resolution preserves uncertainty");
    const auto extreme = std::numeric_limits<double>::max();
    auto wide = build(mixed,
                      memory,
                      2,
                      {scratchBytes, retainedBytes, maximumCells},
                      box({-extreme, -extreme, -extreme}, {extreme, extreme, extreme}));
    require(wide.status == VolumeStatus::ready
                && wide.volume->locate({}, context).cell->bounds.center().finite(),
            "midpoint subdivision avoids extent/sum overflow");
    const auto rounding = std::fegetround();
    require(std::fesetround(FE_DOWNWARD) == 0, "rounding fixture changes mode");
    const auto unsupported = translated.volume->locate({4, 8, 8}, context);
    std::fesetround(rounding);
    require(unsupported.status == VolumeStatus::numericRange && !unsupported.cell,
            "changed rounding mode cannot reinterpret reconstructed bounds");
}
void validity() {
    TrackingResource memory;
    auto source = geometry();
    auto invalid = build(
        source, memory, 4, {scratchBytes, retainedBytes, maximumCells}, box({0, 0, 0}, {0, 1, 1}));
    require(invalid.status == VolumeStatus::invalidInput && !invalid.volume,
            "degenerate domain refuses");
    invalid = build(source,
                    memory,
                    4,
                    {scratchBytes, retainedBytes, maximumCells},
                    domain(),
                    {std::numeric_limits<double>::quiet_NaN(), 0, 0});
    require(invalid.status == VolumeStatus::invalidInput, "nonfinite origin refuses");
    source.hook = [&](WorkContext&) { ++source.version.revision; };
    auto stale = build(source, memory);
    require(stale.status == VolumeStatus::stale && !stale.volume && memory.live == 0,
            "revision checked across classification callback");
    source.hook = [](WorkContext&) { throw std::runtime_error("geometry fault"); };
    auto callback = build(source, memory);
    require(callback.status == VolumeStatus::callbackFailure && !callback.volume,
            "geometry failure not empty/free tree");
    source.hook = [](WorkContext&) { throw std::bad_alloc(); };
    require(build(source, memory).status == VolumeStatus::allocationFailure,
            "callback allocation refusal");
    struct Malformed final : VolumeGeometry {
        SourceRevision revision() const noexcept override {
            return {1, 1};
        }
        VolumeCheck classify(const Aabb&, WorkContext&) override {
            return {VolumeStatus::ready, static_cast<VolumeRegion>(255)};
        }
    } malformed;
    require(build(malformed, memory).status == VolumeStatus::callbackFailure,
            "invalid classification never packed into a mask");
    source.hook = [](WorkContext& context) {
        require(!context.work.consume(std::numeric_limits<std::uint64_t>::max()),
                "test exhausts credits");
    };
    require(build(source, memory).status == VolumeStatus::workLimit,
            "ignored callback exhaustion still latches");
    source.hook = [](WorkContext& context) {
        (void)context.work.consume(std::numeric_limits<std::uint64_t>::max());
        throw std::runtime_error("fault after exhausted work");
    };
    require(build(source, memory).status == VolumeStatus::workLimit,
            "callback exception cannot mask latched exhaustion");
    const auto rounding = std::fegetround();
    source.hook = [](WorkContext&) { std::fesetround(FE_DOWNWARD); };
    const auto altered = build(source, memory);
    std::fesetround(rounding);
    require(altered.status == VolumeStatus::numericRange && !altered.volume,
            "callback cannot change rounding before publication");
    source.hook = {};
    auto snapshot = build(
        source, memory, 4, {scratchBytes, retainedBytes, maximumCells}, domain(), {}, {44, 1});
    source.solids.clear();
    ++source.version.revision;
    WorkBudget work(credits);
    WorkContext context{work, memory};
    require(snapshot.volume->revision() == SourceRevision{44, 1}
                && snapshot.volume->locate({8, 8, 8}, context).cell->region
                       == VolumeRegion::blocked,
            "old owned snapshot remains its coherent revision");
    auto replacement = build(
        source, memory, 4, {scratchBytes, retainedBytes, maximumCells}, domain(), {}, {44, 2});
    require(replacement.volume->revision() != snapshot.volume->revision()
                && replacement.volume->locate({8, 8, 8}, context).cell->region
                       == VolumeRegion::free,
            "explicit edited candidate has new data/revision");
    source.missing.push_back(domain());
    auto unknown = build(source, memory, 0);
    require(unknown.status == VolumeStatus::ready && unknown.statistics.unknownLeaves == 1,
            "unknown is representable without reporting false occupancy");
}
void resources() {
    auto source = geometry();
    SparseVolumeBuilder builder;
    TrackingResource baselineMemory;
    WorkBudget baselineWork(credits);
    auto baseline = builder.build(source,
                                  {domain(), {}, {1, 1}},
                                  VolumeSettings(4),
                                  {scratchBytes, retainedBytes, maximumCells},
                                  baselineWork,
                                  baselineMemory);
    require(baseline.status == VolumeStatus::ready
                && baseline.statistics.retainedBytes == baselineMemory.live,
            "retained bytes reflect actual live descriptors");
    const auto allocations = baselineMemory.allocations;
    std::printf(
        "volume cells=%zu branches=%zu leaves=%zu descriptor=%zu retained=%zu peak-retained=%zu control=%zu scratch=%zu work=%llu allocations=%zu\n",
        baseline.statistics.cells,
        baseline.statistics.branches,
        baseline.statistics.leaves,
        baseline.statistics.descriptorBytes,
        baseline.statistics.retainedBytes,
        baseline.statistics.peakRetainedBytes,
        baseline.statistics.controlBytes,
        baseline.statistics.peakTemporaryBytes,
        static_cast<unsigned long long>(baselineWork.used()),
        allocations);
    for (const auto limits : {VolumeBuildLimits{0, retainedBytes, maximumCells},
                              VolumeBuildLimits{scratchBytes, 0, maximumCells},
                              VolumeBuildLimits{scratchBytes, retainedBytes, 8}}) {
        TrackingResource memory;
        const auto refused = build(source, memory, 4, limits);
        require(refused.status
                        == (limits.maximumTemporaryBytes == 0  ? VolumeStatus::temporaryMemoryLimit
                            : limits.maximumRetainedBytes == 0 ? VolumeStatus::retainedMemoryLimit
                                                               : VolumeStatus::cellLimit)
                    && !refused.volume && memory.live == 0,
                "separate quota refuses unpublished whole candidate and frees all allocations");
    }
    TrackingResource insufficientMemory;
    WorkBudget insufficient(baselineWork.used() - 1);
    auto refused = builder.build(source,
                                 {domain(), {}, {1, 1}},
                                 VolumeSettings(4),
                                 {scratchBytes, retainedBytes, maximumCells},
                                 insufficient,
                                 insufficientMemory);
    require(refused.status == VolumeStatus::workLimit && !refused.volume && insufficient.exhausted()
                && insufficientMemory.live == 0,
            "one credit below completion never publishes partial tree");
    const auto retry = builder.build(source,
                                     {domain(), {}, {1, 1}},
                                     VolumeSettings(4),
                                     {scratchBytes, retainedBytes, maximumCells},
                                     insufficient,
                                     insufficientMemory);
    require(retry.status == VolumeStatus::workLimit && insufficient.used() <= insufficient.limit(),
            "same exhausted grant cannot renew implicitly");
    for (std::size_t failure = 0; failure < allocations; ++failure) {
        TrackingResource memory;
        memory.successfulLimit = failure;
        auto failed = build(source, memory);
        require(failed.status == VolumeStatus::allocationFailure && !failed.volume
                    && memory.live == 0,
                "allocation failure at every allocation unwinds candidate/stack");
    }
    WorkBudget queryWork(credits);
    WorkContext context{queryWork, baselineMemory};
    const auto first = baseline.volume->locate({1, 1, 1}, context);
    baselineMemory.refuse = true;
    const auto observed = baseline.volume->locate({8, 8, 8}, context);
    require(observed.status == VolumeStatus::ready && observed.statistics.peakTemporaryBytes == 0,
            "point lookup allocates nothing");
    const auto indexed = baseline.volume->cell(first.cell->id, 0, context);
    require(indexed.status == VolumeStatus::ready && indexed.statistics.peakTemporaryBytes == 0
                && same(first.cell->bounds, indexed.cell->bounds),
            "short identity ancestry needs no allocator or dynamic scratch");
    const auto unavailable = baseline.volume->classify(domain(), scratchBytes, context);
    baselineMemory.refuse = false;
    require(unavailable.check.status == VolumeStatus::allocationFailure
                && unavailable.check.region == VolumeRegion::unknown,
            "refused descendant allocation cannot certify a partial envelope");
    const auto capped = baseline.volume->classify(domain(), 0, context);
    require(capped.check.status == VolumeStatus::temporaryMemoryLimit
                && capped.check.region == VolumeRegion::unknown,
            "failed envelope query never returns partial free certificate");
    baseline.volume.reset();
    require(baselineMemory.live == 0, "all retained/query storage reclaimed");

    const auto shallow = build(source, baselineMemory, 2);
    require(shallow.status == VolumeStatus::ready && shallow.volume,
            "shallow visit fixture contains a subdivided root");
    Collect shallowLeaves;
    baselineMemory.refuse = true;
    const auto visited = shallow.volume->visit(domain(), shallowLeaves, 0, context);
    baselineMemory.refuse = false;
    require(visited.status == VolumeStatus::ready && visited.statistics.peakTemporaryBytes == 0
                && visited.statistics.offeredCells == 64 && shallowLeaves.cells.size() == 64,
            "two levels of subdivision are visited without dynamic traversal scratch");
    for (std::size_t index = 0; index < shallowLeaves.cells.size(); ++index) {
        const auto parent = index / 8;
        const auto child = index % 8;
        const auto center = [&](unsigned axis) {
            return 2. + (parent & axis ? 8. : 0.) + (child & axis ? 4. : 0.);
        };
        const auto located = shallow.volume->locate({center(1), center(2), center(4)}, context);
        const auto& leaf = shallowLeaves.cells[index];
        require(leaf.depth == 2 && located.cell && leaf.id == located.cell->id
                    && same(leaf.bounds, located.cell->bounds),
                "root resumption preserves canonical octant order and bounds");
    }
    WorkBudget shortVisit(visited.statistics.work - 1);
    WorkContext shortContext{shortVisit, baselineMemory};
    const auto unfinished = shallow.volume->classify(domain(), 0, shortContext);
    require(unfinished.check.status == VolumeStatus::workLimit
                && unfinished.check.region == VolumeRegion::unknown,
            "the final root visit credit is required before certifying the envelope");
}
unsigned positiveCount(std::string_view text) {
    unsigned count{};
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), count);
    require(parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size() && count > 0,
            "positive profile count");
    return count;
}
void profile(unsigned repetitions, unsigned queries, bool details) {
    std::uint64_t buildWork{}, queryWork{}, checksum{};
    std::uint64_t allocations{}, visited{}, offered{};
    std::size_t peak{}, resident{}, control{}, temporary{}, largestCells{};
    const auto space = box({0, 0, 0}, {64, 64, 64});
    for (unsigned repeat = 0; repeat < repetitions; ++repeat)
        for (unsigned scene = 0; scene < 3; ++scene) {
            Boxes source;
            if (scene)
                for (double x : {16., 32., 48.})
                    for (double y : {16., 32., 48.})
                        for (double z : {16., 32., 48.})
                            source.solids.push_back(
                                box({x - 3, y - 3, z - 3}, {x + 3, y + 3, z + 3}));
            if (scene == 2)
                source.missing.push_back(box({56, 0, 0}, {64, 64, 64}));
            TrackingResource memory;
            WorkBudget work(credits);
            SparseVolumeBuilder builder;
            auto result = builder.build(source,
                                        {space, {}, {33, scene + 1}},
                                        VolumeSettings(6),
                                        {scratchBytes, retainedBytes, maximumCells},
                                        work,
                                        memory);
            require(result.status == VolumeStatus::ready,
                    "profile representation builds without retry");
            const auto before = work.used();
            buildWork += before;
            resident = std::max(resident, result.statistics.retainedBytes);
            control = std::max(control, result.statistics.controlBytes);
            largestCells = std::max(largestCells, result.statistics.cells);
            temporary = std::max(temporary, result.statistics.peakTemporaryBytes);
            WorkContext context{work, memory};
            const auto beforeQueries = memory.allocations;
            for (unsigned query = 0; query < queries; ++query) {
                const Vec3 point{
                    1. + (query * 13) % 62, 1. + (query * 29) % 62, 1. + (query * 47) % 62};
                const auto located = result.volume->locate(point, context);
                require(located.status == VolumeStatus::ready, "profile location");
                const auto restored = result.volume->cell(located.cell->id, scratchBytes, context);
                require(restored.status == VolumeStatus::ready, "profile cell reconstruction");
                const Vec3 half{.25, .5, .25};
                const auto body =
                    result.volume->classify(box(point - half, point + half), scratchBytes, context);
                require(body.check.status == VolumeStatus::ready, "profile full envelope query");
                visited += body.statistics.visitedCells;
                offered += body.statistics.offeredCells;
                checksum += located.cell->id.value + static_cast<unsigned>(body.check.region);
                temporary = std::max(temporary, body.statistics.peakTemporaryBytes);
            }
            queryWork += work.used() - before;
            allocations += memory.allocations - beforeQueries;
            peak = std::max(peak, memory.peak);
            result.volume.reset();
            require(memory.live == 0, "profile iteration releases all buffers");
        }
    // Development-only stdout, no product report or implicit file output. Three
    // fixed geometry fixtures, actual build/lookup/envelope operations; no flight.
    std::printf(
        "volume profile repetitions=%u scenes=3 queries=%u largest-cells=%zu retained=%zu peak-upstream=%zu control=%zu scratch=%zu build-work=%llu query-work=%llu checksum=%llu\n",
        repetitions,
        queries,
        largestCells,
        resident,
        peak,
        control,
        temporary,
        static_cast<unsigned long long>(buildWork),
        static_cast<unsigned long long>(queryWork),
        static_cast<unsigned long long>(checksum));
    if (details)
        std::printf("query allocations=%llu visited=%llu offered=%llu\n",
                    static_cast<unsigned long long>(allocations),
                    static_cast<unsigned long long>(visited),
                    static_cast<unsigned long long>(offered));
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc >= 2, "volume category");
        const std::string_view category = argv[1];
        if (category == "profile") {
            require(argc == 3 || argc == 4, "profile repetitions [queries per scene]");
            profile(positiveCount(argv[2]), argc == 4 ? positiveCount(argv[3]) : 200, argc == 4);
            return 0;
        }
        require(argc == 2, "volume category takes no extra arguments");
        if (category == "construction")
            construction();
        else if (category == "queries")
            queries();
        else if (category == "precision")
            precision();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else
            throw std::runtime_error("unknown volume category");
        std::printf("volume %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "volume: %s\n", e.what());
        return 1;
    }
}
