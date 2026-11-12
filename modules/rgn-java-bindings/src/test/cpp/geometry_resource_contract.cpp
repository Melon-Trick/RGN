// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../../main/cpp/transport/geometry/resources.h"
#include "../c/geometry_resource_fixture.h"
#include <cstring>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
void require(bool value, std::source_location location = std::source_location::current()) {
    if (!value)
        throw std::runtime_error("geometry resource contract line "
                                 + std::to_string(location.line()));
}
struct Classifier {
    uint32_t region = rgnGeometryFree;
    uint64_t calls{};
    RgnStatus status = rgnReady;
};
RgnStatus
classify(void* user, const RgnBounds*, uint32_t* region, uint64_t available, uint64_t* work) {
    auto& state = *static_cast<Classifier*>(user);
    ++state.calls;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    if (state.status != rgnReady)
        return state.status;
    *region = state.region;
    return rgnReady;
}
RgnGroundMesh* mesh(bool reuse = false,
                    const RgnGroundMesh* resident = nullptr,
                    const RgnGroundGeometryInput* settings = &ground,
                    const RgnTriangle* source = triangles) {
    RgnGroundMeshBuildInput input{
        settings, source, 2, CREDITS, sizeof(triangles), resident, reuse ? 1U : 0U, 0};
    RgnGroundMesh* result{};
    RgnGroundMeshBuildReport report{};
    require(rgnGroundMeshBuild(&input, &result, &report) == rgnReady && result
            && report.status == rgnReady && report.detail == rgnMeshBuilt
            && report.work >= report.statistics.work);
    return result;
}
RgnVolume* tree(Classifier& classifier) {
    RgnVolumeBuildInput input{
        {70, 1 + classifier.region}, {}, volume.localBounds, 2, 0, 1 << 20, 1 << 20, 1024, CREDITS};
    RgnVolume* result{};
    RgnVolumeBuildReport report{};
    require(rgnVolumeBuild(&input, classify, &classifier, &result, &report) == rgnReady && result
            && report.detail == rgnVolumeReady && report.work == report.statistics.work);
    return result;
}
void topology() {
    auto* original = mesh(true);
    RgnGroundMeshInfo info{};
    require(rgnGroundMeshInspect(original, &info) == rgnReady);
    require(info.vertices >= 4 && info.polygons && info.corners >= 3 && info.up == rgnPositiveY
            && info.revision.identity == ground.revision.identity
            && info.settings.bodyHeight == ground.bodyHeight
            && info.settings.cellSize == ground.cellSize);
    std::vector<RgnVec3> vertices(info.vertices);
    std::vector<RgnGroundPolygon> polygons(info.polygons);
    std::vector<RgnGroundCorner> corners(info.corners);
    uint64_t count{};
    require(rgnGroundMeshVertices(
                original, 0, vertices.data(), vertices.size(), vertices.size(), &count)
                == rgnReady
            && count == vertices.size());
    require(rgnGroundMeshPolygons(
                original, 0, polygons.data(), polygons.size(), polygons.size(), &count)
                == rgnReady
            && count == polygons.size());
    require(
        rgnGroundMeshCorners(original, 0, corners.data(), corners.size(), corners.size(), &count)
            == rgnReady
        && count == corners.size());
    for (const auto& p : polygons)
        require(p.cornerCount >= 3 && p.firstCorner + p.cornerCount <= corners.size());
    for (const auto& c : corners)
        require(c.vertex < vertices.size() && (!c.hasNeighbor || c.neighbor < polygons.size()));
    for (const auto& v : vertices)
        require(v.x >= 0 && v.x <= 8 && v.z >= 0 && v.z <= 8);
    RgnVec3 sentinel{77, 78, 79};
    count = 99;
    require(rgnGroundMeshVertices(original, 0, &sentinel, 1, 0, &count) == rgnWorkLimit
            && count == 0 && sentinel.x == 77);
    require(rgnGroundMeshVertices(original, info.vertices, nullptr, 0, 0, &count) == rgnReady
            && !count);
    require(rgnGroundMeshVertices(original, info.vertices + 1, nullptr, 0, 0, &count) == rgnInvalid
            && !count);
    require(rgnGroundMeshVertices(original, 1, &sentinel, 1, 1, &count) == rgnReady && count == 1
            && sentinel.x == vertices[1].x && sentinel.z == vertices[1].z);
    auto shifted = ground;
    shifted.origin = {1e9, 0, 1e9};
    ++shifted.revision.revision;
    RgnTriangle translated[2];
    std::memcpy(translated, triangles, sizeof(translated));
    for (auto& t : translated)
        for (auto* v : {&t.a, &t.b, &t.c}) {
            v->x += 1e9;
            v->z += 1e9;
        }
    auto* reused = mesh(true, original, &shifted, translated);
    require(rgnGroundMeshInspect(reused, &info) == rgnReady && info.statistics.topologyReused
            && info.origin.x == 1e9 && info.revision.revision == shifted.revision.revision);
    require(reused->value_->vertices().data() == original->value_->vertices().data());
    require(rgnGroundMeshDestroy(original) == rgnReady);
    require(rgnGroundMeshVertices(reused, 0, &sentinel, 1, 1, &count) == rgnReady
            && sentinel.x < 9);
    require(rgnGroundMeshDestroy(reused) == rgnReady);
}
struct Visit {
    RgnVolume* volume{};
    uint64_t offered{};
    RgnStatus returned = rgnReady;
    bool overdraw{};
};
RgnStatus offer(void* user, const RgnVolumeCell* cell, uint64_t available, uint64_t* work) {
    auto& state = *static_cast<Visit*>(user);
    ++state.offered;
    require(cell->leaf && cell->reference.revision.identity == 70);
    RgnVolumeInfo info{};
    require(rgnVolumeInspect(state.volume, &info) == rgnReentrant
            && rgnVolumeDestroy(state.volume) == rgnReentrant);
    *work = state.overdraw ? available + 1 : 1;
    return state.returned;
}
void volumeQueries() {
    const RgnVolumeQueryLimits caps{10000, 1 << 16};
    for (uint32_t mode = 0; mode < 5; ++mode) {
        Classifier classifier{mode};
        auto* v = tree(classifier);
        const auto calls = classifier.calls;
        RgnVolumeInfo info{};
        require(rgnVolumeInspect(v, &info) == rgnReady && info.maximumDepth == 2);
        require(bool(info.fullyKnown) == (mode < 3));
        RgnVolumeCellResult found{};
        require(rgnVolumeLocate(v, {1, 1, 1}, &caps, &found) == rgnReady && found.hasCell
                && found.cell.reference.revision.identity == info.revision.identity
                && found.cell.leaf);
        require(found.cell.region == (mode == rgnGeometryMixedUnknown ? rgnGeometryUnknown : mode));
        require(rgnVolumeCellRead(v, &found.cell.reference, &caps, &found) == rgnReady
                && found.hasCell); // input/result alias is a valid in-place inspection
        auto reference = found.cell.reference;
        require(rgnVolumeCellRead(v, &reference, &caps, &found) == rgnReady && found.hasCell);
        ++reference.revision.revision;
        require(rgnVolumeCellRead(v, &reference, &caps, &found) == rgnStale && !found.hasCell
                && !found.report.work);
        RgnVolumeRegionResult classification{};
        require(rgnVolumeClassifyRegion(v, &volume.localBounds, &caps, &classification) == rgnReady
                && classification.hasRegion
                && classification.region == (mode == 4 ? rgnGeometryUnknown : mode));
        Visit visit{v};
        RgnVolumeQueryReport report{};
        require(rgnVolumeVisit(v, &volume.localBounds, &caps, offer, &visit, &report) == rgnReady
                && visit.offered && report.offeredCells == visit.offered
                && report.callbackStatus == rgnReady);
        visit = {v, 0, rgnCancelled};
        require(rgnVolumeVisit(v, &volume.localBounds, &caps, offer, &visit, &report)
                    == rgnCancelled
                && visit.offered == 1 && report.detail == rgnVolumeStopped);
        require(rgnVolumeLocate(v, {9, 1, 1}, &caps, &found) == rgnInvalid && !found.hasCell
                && found.report.detail == rgnVolumeOutside);
        require(classifier.calls == calls); // retained representation, no query-time classifier
        require(rgnVolumeDestroy(v) == rgnReady);
    }
}
void resources() {
    RgnVolumeBuildInput specification{
        {70, 1}, {}, volume.localBounds, 2, 0, 1 << 20, 1 << 20, 1024, CREDITS};
    for (int mode = 0; mode < 4; ++mode) {
        auto input = specification;
        if (mode == 0)
            input.work = 0;
        if (mode == 1)
            input.temporaryBytes = 0;
        if (mode == 2)
            input.retainedBytes = 0;
        if (mode == 3)
            input.cells = 0;
        Classifier mixed{rgnGeometryMixed};
        RgnVolume* value = nullptr;
        RgnVolumeBuildReport report{};
        const auto status = rgnVolumeBuild(&input, classify, &mixed, &value, &report);
        const uint32_t reasons[] = {rgnVolumeWorkLimit,
                                    rgnVolumeTemporaryMemoryLimit,
                                    rgnVolumeRetainedMemoryLimit,
                                    rgnVolumeCellLimit};
        require(status == (mode == 0 ? rgnWorkLimit : rgnMemoryLimit) && !value
                && report.detail == reasons[mode]);
    }
    Classifier failed;
    failed.status = rgnStale;
    RgnVolume* absent = nullptr;
    RgnVolumeBuildReport failure{};
    require(rgnVolumeBuild(&specification, classify, &failed, &absent, &failure) == rgnStale
            && !absent && failure.detail == rgnVolumeStale);
    RgnGroundMeshBuildInput input{&ground, triangles, 2, 0, sizeof(triangles), nullptr, 0, 0};
    RgnGroundMesh* m = reinterpret_cast<RgnGroundMesh*>(1);
    RgnGroundMeshBuildReport built{};
    require(rgnGroundMeshBuild(&input, &m, &built) == rgnWorkLimit && !m);
    input.work = CREDITS;
    input.inputBytes = sizeof(triangles) - 1;
    require(rgnGroundMeshBuild(&input, &m, &built) == rgnMemoryLimit && !m);
    input.inputBytes = sizeof(triangles);
    auto settings = ground;
    settings.retainedBytes = 0;
    input.geometry = &settings;
    require(rgnGroundMeshBuild(&input, &m, &built) == rgnMemoryLimit && !m
            && built.detail == rgnMeshRetainedMemoryLimit);
    input.geometry = &ground;
    input.topologyReuse = 2;
    require(rgnGroundMeshBuild(&input, &m, &built) == rgnInvalid && !m);
    Classifier classifier;
    auto* v = tree(classifier);
    RgnVolumeQueryLimits caps{0, 1 << 16};
    RgnVolumeCellResult found{};
    require(rgnVolumeLocate(v, {1, 1, 1}, &caps, &found) == rgnWorkLimit && !found.hasCell
            && found.report.detail == rgnVolumeWorkLimit);
    caps = {10000, 1 << 16};
    Visit visit{v, 0, rgnReady, true};
    RgnVolumeQueryReport report{};
    require(rgnVolumeVisit(v, &volume.localBounds, &caps, offer, &visit, &report) == rgnWorkLimit);
    visit = {v, 0, rgnWorkLimit};
    require(rgnVolumeVisit(v, &volume.localBounds, &caps, offer, &visit, &report) == rgnWorkLimit
            && report.callbackStatus == rgnWorkLimit && report.detail == rgnVolumeStopped);
    visit = {v, 0, rgnInvalid};
    require(rgnVolumeVisit(v, &volume.localBounds, &caps, offer, &visit, &report)
                == rgnCallbackFailure
            && report.callbackStatus == rgnInvalid && report.detail == rgnVolumeStopped);
    require(rgnVolumeVisit(v, nullptr, &caps, offer, &visit, &report) == rgnInvalid
            && report.detail == rgnVolumeInvalidInput);
    require(rgnVolumeDestroy(v) == rgnReady);
    classifier.region = rgnGeometryMixed;
    v = tree(classifier);
    require(rgnVolumeLocate(v, {1, 1, 1}, &caps, &found) == rgnReady && found.hasCell);
    const auto reference = found.cell.reference;
    caps.scratchBytes = 0;
    require(rgnVolumeCellRead(v, &reference, &caps, &found) == rgnMemoryLimit && !found.hasCell
            && found.report.detail == rgnVolumeTemporaryMemoryLimit);
    visit = {v};
    require(rgnVolumeVisit(v, &volume.localBounds, &caps, offer, &visit, &report) == rgnMemoryLimit
            && !visit.offered && report.detail == rgnVolumeTemporaryMemoryLimit);
    RgnVolumeRegionResult classification{};
    require(rgnVolumeClassifyRegion(v, &volume.localBounds, &caps, &classification)
                == rgnMemoryLimit
            && !classification.hasRegion
            && classification.report.detail == rgnVolumeTemporaryMemoryLimit);
    require(rgnVolumeDestroy(v) == rgnReady);
}
RgnStatus sample(void*, uint32_t, const RgnVec3*, RgnState*, uint64_t, uint64_t*) {
    return rgnAbsent;
}
void ownership() {
    auto* m = mesh();
    std::weak_ptr<const rgn::GroundMesh> retained = m->value_;
    RgnStatus wrong{}, destruction{};
    std::thread other([&] {
        RgnGroundMeshInfo info{};
        wrong = rgnGroundMeshInspect(m, &info);
        destruction = rgnGroundMeshDestroy(m);
    });
    other.join();
    require(wrong == rgnWrongThread && destruction == rgnWrongThread);
    RgnNavigationContext* contexts[2]{};
    RgnNavigationContextReport report{};
    for (auto& c : contexts)
        require(rgnNavigationContextGroundMesh(
                    m, &groundSource, sample, nullptr, nullptr, &limits, &c, &report)
                == rgnReady);
    require(retained.use_count() >= 3 && rgnGroundMeshDestroy(m) == rgnReady
            && !retained.expired());
    for (auto* c : contexts) {
        RgnAgentRequest* request{};
        require(rgnNavigationContextAgent(c, 42, &request) == rgnReady);
        require(rgnNavigationContextDestroy(c) == rgnAuthorityUnresolved);
        require(rgnAgentRequestDestroy(request) == rgnReady
                && rgnNavigationContextDestroy(c) == rgnReady);
    }
    require(retained.expired());
    Classifier classifier;
    auto* v = tree(classifier);
    std::weak_ptr<const rgn::Volume> volumeOwner = v->value_;
    const RgnVolumeSourceLimits source{1 << 20, 1 << 16, 8};
    const auto calls = classifier.calls;
    for (auto& c : contexts)
        require(rgnNavigationContextVolumeResource(
                    v, &source, &variant, 1, nullptr, &limits, &c, &report)
                == rgnReady);
    require(volumeOwner.use_count() >= 3 && classifier.calls == calls
            && rgnVolumeDestroy(v) == rgnReady && !volumeOwner.expired());
    for (auto* c : contexts)
        require(rgnNavigationContextDestroy(c) == rgnReady);
    require(volumeOwner.expired());
}
}
struct ImportedInput {
    RgnVec3 vertices[4]{{0, 0, 0}, {0, 0, 2}, {2, 0, 2}, {2, 0, 0}};
    RgnGroundPolygon polygons[1]{{0, 4, {1, 0, 1}}};
    RgnGroundCorner corners[4]{{0, 0, 0, 0}, {1, 0, 0, 0}, {2, 0, 0, 0}, {3, 0, 0, 0}};
    RgnGroundMeshSettings settings{.5, .25, 1, .2, .5, 1e-5, 45, 1.3F, 12, 0, 0, 6};
    RgnGroundMeshImportInput source() const {
        return {{71, 1},
                {},
                rgnPositiveY,
                0,
                &settings,
                vertices,
                polygons,
                corners,
                4,
                1,
                4,
                CREDITS,
                4096,
                4096,
                4,
                1,
                4};
    }
};
RgnGroundMesh* importData(ImportedInput& data, RgnGroundMeshImportReport& report) {
    auto input = data.source();
    RgnGroundMesh* mesh{};
    require(rgnGroundMeshImport(&input, &mesh, &report) == rgnReady && mesh
            && report.detail == rgnMeshImportImported && report.issue == rgnMeshImportIssueNone);
    return mesh;
}
void importedData() {
    ImportedInput data;
    RgnGroundMeshImportReport report{};
    auto* mesh = importData(data, report);
    require(report.work && report.retainedBytes && report.conversionBytes && report.controlBytes);
    data.vertices[0].x = 99;
    RgnVec3 vertex{};
    uint64_t copied{};
    require(rgnGroundMeshVertices(mesh, 0, &vertex, 1, 1, &copied) == rgnReady && copied == 1
            && vertex.x == 0);
    RgnGroundMeshInfo info{};
    require(rgnGroundMeshInspect(mesh, &info) == rgnReady && info.vertices == 4
            && info.polygons == 1 && info.statistics.cellsX == 0 && !info.statistics.topologyReused
            && info.statistics.retainedBytes == report.retainedBytes);
    require(rgnGroundMeshDestroy(mesh) == rgnReady);
}
void importedContracts() {
    ImportedInput data;
    RgnGroundMeshImportReport report{};
    auto* mesh = importData(data, report);
    const auto full = report;
    require(rgnGroundMeshDestroy(mesh) == rgnReady);
    for (int fault = 0; fault < 8; ++fault) {
        auto input = data.source();
        mesh = nullptr;
        if (fault == 0)
            input.work = full.work - 1;
        if (fault == 1)
            input.inputBytes = full.conversionBytes - 1;
        if (fault == 2)
            input.retainedBytes = full.peakRetainedBytes - 1;
        if (fault == 3)
            input.maximumVertices = 3;
        if (fault == 4)
            input.maximumPolygons = 0;
        if (fault == 5)
            input.maximumCorners = 3;
        if (fault == 6)
            input.reserved = 1;
        if (fault == 7)
            data.corners[0].neighbor = 1; // inactive C branch must not be ignored
        const auto status = rgnGroundMeshImport(&input, &mesh, &report);
        require(!mesh
                && status
                       == (fault == 0   ? rgnWorkLimit
                           : fault >= 6 ? rgnInvalid
                                        : rgnMemoryLimit));
        if (fault == 7)
            require(report.issue == rgnMeshImportIssueCorner && report.hasElement
                    && report.element == 0);
    }
    data.corners[0].neighbor = 0;
    auto exact = data.source();
    exact.work = full.work;
    exact.inputBytes = full.conversionBytes;
    exact.retainedBytes = full.peakRetainedBytes;
    require(rgnGroundMeshImport(&exact, &mesh, &report) == rgnReady && mesh);
    require(rgnGroundMeshDestroy(mesh) == rgnReady);
}
void importedOwners() {
    ImportedInput data;
    RgnGroundMeshImportReport report{};
    auto* mesh = importData(data, report);
    std::weak_ptr<const rgn::GroundMesh> native = mesh->value_;
    RgnStatus wrong{};
    std::thread other([&] {
        RgnGroundMeshInfo info{};
        wrong = rgnGroundMeshInspect(mesh, &info);
    });
    other.join();
    require(wrong == rgnWrongThread);
    const RgnNavigationContextLimits limits{0, 0, 0, 65536, CREDITS, 4096};
    RgnNavigationContext* contexts[2]{};
    RgnNavigationContextReport captured{};
    for (auto& context : contexts)
        require(rgnNavigationContextGroundMesh(
                    mesh, &groundSource, sample, nullptr, nullptr, &limits, &context, &captured)
                == rgnReady);
    require(native.use_count() >= 3 && rgnGroundMeshDestroy(mesh) == rgnReady && !native.expired());
    for (auto* context : contexts)
        require(rgnNavigationContextDestroy(context) == rgnReady);
    require(native.expired());
}

int main(int argc, char** argv) {
    require(argc == 2);
    if (!std::strcmp(argv[1], "import-data")) {
        importedData();
        return 0;
    }
    if (!std::strcmp(argv[1], "import-contracts")) {
        importedContracts();
        return 0;
    }
    if (!std::strcmp(argv[1], "import-owners")) {
        importedOwners();
        return 0;
    }
    if (!std::strcmp(argv[1], "topology"))
        topology();
    else if (!std::strcmp(argv[1], "volume"))
        volumeQueries();
    else if (!std::strcmp(argv[1], "resources"))
        resources();
    else if (!std::strcmp(argv[1], "ownership"))
        ownership();
    else
        require(false);
    std::cout << "PASS geometry " << argv[1] << '\n';
}
