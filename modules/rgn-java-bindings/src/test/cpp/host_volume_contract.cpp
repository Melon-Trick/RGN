// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../../main/cpp/transport/geometry/resources.h"
#include "../c/geometry_resource_fixture.h"
#include <rgn/planning/volume_search.h>
#include <rgn/planning/search_registry.h>
#include <array>
#include <cfenv>
#include <cstring>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <thread>

namespace {
void require(bool value, std::source_location source = std::source_location::current()) {
    if (!value)
        throw std::runtime_error("host volume contract line " + std::to_string(source.line()));
}
enum class Fault {
    none,
    cell,
    revision,
    depth,
    region,
    absent,
    inactive,
    work,
    scratch,
    exception,
    change,
    reentrant,
    missing
};
struct Provider {
    RgnRevision current{7, 1};
    Fault fault{Fault::none};
    uint64_t token{}, calls{};
    static constexpr std::array<uint32_t, 3> ids{17, 203, 4097};
    static constexpr std::array<double, 4> cuts{0, 2, 7, 12};
    static RgnRevision revision(void* user) {
        return static_cast<Provider*>(user)->current;
    }
    static RgnVolumeCell cellValue(std::size_t index) {
        return {{{7, 1}, ids[index], 0},
                {{cuts[index], 0, 0}, {cuts[index + 1], 8, 8}},
                rgnGeometryFree,
                1,
                1,
                0};
    }
    void begin(uint64_t scope, RgnVolumeHostResult& out) {
        ++calls;
        token = scope;
        out = {};
        out.detail = rgnVolumeReady;
        (void)rgnSearchConsume(scope, 1);
        if (fault == Fault::work)
            (void)rgnSearchConsume(scope, UINT64_MAX);
        if (fault == Fault::scratch) {
            void* memory{};
            (void)rgnSearchScratchAllocate(scope, 1, 1, &memory);
        }
        if (fault == Fault::exception)
            throw std::runtime_error("producer failure");
        if (fault == Fault::reentrant) {
            RgnVolume* nested{};
            uint64_t bytes{};
            require(rgnVolumeHostCreate(nullptr, 0, &nested, &bytes) == rgnReentrant);
        }
    }
    void result(RgnVolumeHostResult& out) {
        if (fault == Fault::cell)
            out.cell.bounds.maximum.x = 99;
        if (fault == Fault::revision)
            ++out.cell.reference.revision.revision;
        if (fault == Fault::depth)
            out.cell.depth = 99;
        if (fault == Fault::region)
            out.cell.region = 99;
        if (fault == Fault::absent) {
            out.hasCell = 0;
            out.cell = {};
        }
        if (fault == Fault::inactive)
            out.region = rgnGeometryBlocked;
        if (fault == Fault::change)
            ++current.revision;
        if (fault == Fault::missing) {
            out = {};
            out.detail = rgnVolumeMissingData;
        }
    }
    static RgnStatus
    locate(void* user, uint64_t token, const RgnVec3* point, RgnVolumeHostResult* out) {
        auto& self = *static_cast<Provider*>(user);
        self.begin(token, *out);
        for (std::size_t i = 0; i < ids.size(); ++i) {
            if (point->x >= cuts[i] && point->x <= cuts[i + 1]) {
                out->hasCell = 1;
                out->cell = cellValue(i);
                out->visitedCells = i + 1;
                self.result(*out);
                return rgnReady;
            }
        }
        out->detail = rgnVolumeOutside;
        return rgnReady;
    }
    static RgnStatus cell(void* user, uint64_t token, uint32_t id, RgnVolumeHostResult* out) {
        auto& self = *static_cast<Provider*>(user);
        self.begin(token, *out);
        for (std::size_t i = 0; i < ids.size(); ++i)
            if (id == ids[i]) {
                out->hasCell = 1;
                out->cell = cellValue(i);
                out->visitedCells = i + 1;
                self.result(*out);
                return rgnReady;
            }
        out->detail = rgnVolumeInvalidInput;
        return rgnReady;
    }
    static RgnStatus
    classify(void* user, uint64_t token, const RgnBounds*, RgnVolumeHostResult* out) {
        auto& self = *static_cast<Provider*>(user);
        self.begin(token, *out);
        out->region = self.fault == Fault::region ? rgnGeometryUnknown : rgnGeometryFree;
        out->visitedCells = 3;
        return rgnReady;
    }
    static RgnStatus
    visit(void* user, uint64_t token, const RgnBounds* area, RgnVolumeHostResult* out) {
        auto& self = *static_cast<Provider*>(user);
        self.begin(token, *out);
        for (std::size_t i = 0; i < ids.size(); ++i) {
            if (cuts[i] > area->maximum.x || cuts[i + 1] < area->minimum.x)
                continue;
            auto cell = cellValue(i);
            if (self.fault == Fault::revision)
                ++cell.reference.revision.revision;
            if (self.fault == Fault::depth)
                cell.leaf = 0;
            if (self.fault == Fault::cell)
                cell.bounds.maximum.x = 99;
            ++out->visitedCells;
            // Intentionally ignore a stopped sink: the bridge must latch it.
            (void)rgnVolumeHostOffer(token, &cell);
        }
        return rgnReady;
    }
    RgnVolumeHostDefinition definition(uint64_t scratch = 65536) {
        RgnVolumeHostDefinition value{};
        value.metadata.revision = {7, 1};
        value.metadata.origin = {1e12, 0, 0};
        value.metadata.localBounds = {{0, 0, 0}, {12, 8, 8}};
        value.metadata.maximumDepth = 2;
        value.metadata.fullyKnown = 1;
        value.metadata.statistics.cells = 3;
        value.metadata.statistics.leaves = 3;
        value.metadata.statistics.freeLeaves = 3;
        value.metadata.statistics.deepestLeaf = 1;
        value.metadata.storageKind = rgnVolumeStorageExternal;
        value.metadata.declaredExternalBytes = 12345;
        value.maximumScratchBytes = scratch;
        value.user = this;
        value.revision = revision;
        value.locate = locate;
        value.cell = cell;
        value.classify = classify;
        value.visit = visit;
        return value;
    }
};
RgnVolume* create(Provider& provider, uint64_t scratch = 65536) {
    auto definition = provider.definition(scratch);
    RgnVolume* result{};
    uint64_t bytes{};
    require(rgnVolumeHostCreate(&definition, 65536, &result, &bytes) == rgnReady && result
            && bytes);
    return result;
}
constexpr RgnVolumeQueryLimits query{CREDITS, 65536};
constexpr RgnBounds whole{{0, 0, 0}, {12, 8, 8}};
RgnStatus count(void* user, const RgnVolumeCell*, uint64_t, uint64_t* work) {
    ++*static_cast<unsigned*>(user);
    *work = 1;
    return rgnReady;
}
RgnStatus stop(void* user, const RgnVolumeCell*, uint64_t, uint64_t* work) {
    ++*static_cast<unsigned*>(user);
    *work = 0;
    return rgnCancelled;
}
void values() {
    Provider provider;
    auto* volume = create(provider);
    RgnVolumeInfo info{};
    require(rgnVolumeInspect(volume, &info) == rgnReady
            && info.storageKind == rgnVolumeStorageExternal && info.origin.x == 1e12
            && info.declaredExternalBytes == 12345 && info.statistics.retainedBytes == 0
            && info.statistics.cells == 3 && info.statistics.controlBytes > 0);
    for (std::size_t i = 0; i < 3; ++i) {
        RgnVolumeCellResult result{};
        require(
            rgnVolumeLocate(
                volume, {(Provider::cuts[i] + Provider::cuts[i + 1]) / 2, 4, 4}, &query, &result)
                == rgnReady
            && result.cell.reference.value == Provider::ids[i] && result.hasCell
            && result.report.work == 2);
        require(rgnVolumeCellRead(volume, &result.cell.reference, &query, &result) == rgnReady
                && result.cell.reference.value == Provider::ids[i]);
    }
    unsigned offered{};
    RgnVolumeQueryReport report{};
    const auto status = rgnVolumeVisit(volume, &whole, &query, count, &offered, &report);
    std::cout << "host visit status=" << status << " offers=" << offered << " work=" << report.work
              << '\n';
    // Enter + producer work, then inbound offer + outbound visitor + visitor work per cell.
    require(status == rgnReady && offered == 3 && report.offeredCells == 3
            && report.visitedCells == 3 && report.work == 11);
    RgnVolumeRegionResult classified{};
    require(rgnVolumeClassifyRegion(volume, &whole, &query, &classified) == rgnReady
            && classified.hasRegion && classified.region == rgnGeometryFree);
    uint64_t remaining{};
    require(rgnSearchRemaining(provider.token, &remaining) == rgnStale);
    require(rgnVolumeHostOffer(provider.token, nullptr) == rgnStale);
    require(rgnVolumeDestroy(volume) == rgnReady);
}
void contracts() {
    for (auto fault : {Fault::cell,
                       Fault::revision,
                       Fault::depth,
                       Fault::region,
                       Fault::absent,
                       Fault::inactive,
                       Fault::exception,
                       Fault::change,
                       Fault::missing,
                       Fault::reentrant}) {
        Provider provider;
        auto* volume = create(provider);
        provider.fault = fault;
        RgnVolumeCellResult result{};
        const auto code = rgnVolumeLocate(volume, {1, 4, 4}, &query, &result);
        const auto expected = fault == Fault::exception   ? rgnCallbackFailure
                              : fault == Fault::change    ? rgnStale
                              : fault == Fault::missing   ? rgnMissingData
                              : fault == Fault::reentrant ? rgnReady
                                                          : rgnInvalid;
        require(code == expected && (code == rgnReady || !result.hasCell));
        require(rgnVolumeDestroy(volume) == rgnReady);
    }
    Provider provider;
    auto* volume = create(provider);
    RgnVolumeCellResult cell{};
    require(rgnVolumeLocate(volume, {-1, 4, 4}, &query, &cell) == rgnInvalid
            && cell.report.detail == rgnVolumeOutside);
    unsigned offered{};
    RgnVolumeQueryReport report{};
    require(rgnVolumeVisit(volume, &whole, &query, stop, &offered, &report) == rgnCancelled
            && offered == 1 && report.detail == rgnVolumeStopped && report.offeredCells == 1);
    provider.fault = Fault::region;
    RgnVolumeRegionResult result{};
    require(rgnVolumeClassifyRegion(volume, &whole, &query, &result) == rgnInvalid
            && !result.hasRegion);
    provider.fault = Fault::none;
    for (const auto fault : {Fault::revision, Fault::depth, Fault::cell}) {
        provider.fault = fault;
        offered = 0;
        require(rgnVolumeVisit(volume, &whole, &query, count, &offered, &report) == rgnInvalid
                && offered == 0 && report.offeredCells == 0);
    }
    provider.fault = Fault::none;
    std::fesetround(FE_DOWNWARD);
    const auto rounding = rgnVolumeLocate(volume, {1, 4, 4}, &query, &cell);
    std::fesetround(FE_TONEAREST);
    require(rounding == rgnNumericRange);
    ++provider.current.revision;
    RgnVolumeInfo info{};
    require(rgnVolumeInspect(volume, &info) == rgnStale);
    require(rgnVolumeDestroy(volume) == rgnReady);
    auto definition = provider.definition();
    definition.metadata.statistics.retainedBytes = 1;
    uint64_t bytes{};
    volume = nullptr;
    require(rgnVolumeHostCreate(&definition, 65536, &volume, &bytes) == rgnInvalid && !volume);
    provider.current = {7, 1};
    definition = provider.definition();
    definition.metadata.fullyKnown = 0;
    require(rgnVolumeHostCreate(&definition, 65536, &volume, &bytes) == rgnReady);
    provider.fault = Fault::region;
    require(rgnVolumeClassifyRegion(volume, &whole, &query, &result) == rgnReady && result.hasRegion
            && result.region == rgnGeometryUnknown);
    require(rgnVolumeDestroy(volume) == rgnReady);
}
void resources() {
    Provider provider;
    auto definition = provider.definition();
    RgnVolume* volume{};
    uint64_t bytes{};
    require(rgnVolumeHostCreate(&definition, 0, &volume, &bytes) == rgnMemoryLimit && !volume
            && bytes);
    const auto exact = bytes;
    require(rgnVolumeHostCreate(&definition, exact - 1, &volume, &bytes) == rgnMemoryLimit
            && !volume);
    require(rgnVolumeHostCreate(&definition, exact, &volume, &bytes) == rgnReady && volume);
    RgnVolumeCellResult result{};
    RgnVolumeQueryLimits limits{2, 65536};
    require(rgnVolumeLocate(volume, {1, 4, 4}, &limits, &result) == rgnReady
            && result.report.work == 2);
    limits.work = 1;
    provider.fault = Fault::none;
    require(rgnVolumeLocate(volume, {1, 4, 4}, &limits, &result) == rgnWorkLimit
            && !result.hasCell);
    limits.work = 0;
    const auto priorCalls = provider.calls;
    require(rgnVolumeLocate(volume, {1, 4, 4}, &limits, &result) == rgnWorkLimit && !result.hasCell
            && provider.calls == priorCalls);
    provider.fault = Fault::work;
    require(rgnVolumeLocate(volume, {1, 4, 4}, &query, &result) == rgnWorkLimit && !result.hasCell);
    provider.fault = Fault::scratch;
    require(rgnVolumeLocate(volume, {1, 4, 4}, &query, &result) == rgnReady
            && result.report.peakTemporaryBytes > 0);
    const auto scratch = result.report.peakTemporaryBytes;
    RgnVolumeRegionResult classified{};
    limits = {CREDITS, scratch};
    require(rgnVolumeClassifyRegion(volume, &whole, &limits, &classified) == rgnReady);
    limits.scratchBytes = scratch - 1;
    require(rgnVolumeClassifyRegion(volume, &whole, &limits, &classified) == rgnMemoryLimit
            && !classified.hasRegion);
    require(rgnVolumeDestroy(volume) == rgnReady);
    volume = create(provider, scratch - 1);
    require(rgnVolumeLocate(volume, {1, 4, 4}, &query, &result) == rgnMemoryLimit
            && !result.hasCell);
    require(rgnVolumeDestroy(volume) == rgnReady);
    std::cout << "host volume control=" << exact << " scratch=" << scratch << '\n';
}
void ownership() {
    Provider provider;
    auto* volume = create(provider);
    RgnStatus wrong{};
    std::thread thread([&] {
        RgnVolumeInfo info{};
        wrong = rgnVolumeInspect(volume, &info);
    });
    thread.join();
    require(wrong == rgnWrongThread);
    std::weak_ptr<const rgn::Volume> weak = volume->value_;
    RgnNavigationContext* contexts[2]{};
    const RgnVolumeSourceLimits source{1 << 20, 1 << 16, 128};
    const RgnNavigationContextLimits caps{0, 0, 1, 65536, CREDITS, 65536};
    RgnNavigationContextReport report{};
    for (auto& context : contexts)
        require(rgnNavigationContextVolumeResource(
                    volume, &source, &variant, 1, nullptr, &caps, &context, &report)
                    == rgnReady
                && report.geometryRetainedBytes == 0 && report.geometryControlBytes > 0);
    require(weak.use_count() >= 3 && rgnVolumeDestroy(volume) == rgnAuthorityUnresolved);
    RgnVolumeCellResult located{};
    require(rgnVolumeLocate(volume, {1, 4, 4}, &query, &located) == rgnReady);
    require(rgnNavigationContextDestroy(contexts[0]) == rgnReady
            && rgnVolumeDestroy(volume) == rgnAuthorityUnresolved);
    require(rgnNavigationContextDestroy(contexts[1]) == rgnReady
            && rgnVolumeDestroy(volume) == rgnReady && weak.expired());
}
void consumers() {
    Provider provider;
    auto* volume = create(provider);
    for (const auto key : {rgn::searchAlgorithms::aStar, rgn::searchAlgorithms::dijkstra}) {
        rgn::VolumeSearchSpace graph(*volume->value_, {1, 4, 4}, {11, 4, 4}, 65536, {25, 1});
        rgn::WorkBudget work(CREDITS);
        rgn::SearchRegistry registry;
        auto query = registry.create(
            key, graph, {0}, work, {256, 256, 1 << 20}, *std::pmr::new_delete_resource());
        require(query.query != nullptr);
        const auto report = query.query->advance(CREDITS);
        require(report.status == rgn::SearchStatus::found && report.pathSize >= 3
                && report.cost >= 10);
    }
    require(provider.calls > 0 && rgnVolumeDestroy(volume) == rgnReady);
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2);
        const std::string mode = argv[1];
        if (mode == "values")
            values();
        else if (mode == "contracts")
            contracts();
        else if (mode == "resources")
            resources();
        else if (mode == "ownership")
            ownership();
        else if (mode == "consumers")
            consumers();
        else
            return 2;
        std::cout << "PASS host volume " << mode << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
