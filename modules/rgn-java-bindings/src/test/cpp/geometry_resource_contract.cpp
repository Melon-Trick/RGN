// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../../main/cpp/transport/geometry/resources.h"
#include "../c/geometry_resource_fixture.h"
#include <cstring>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <thread>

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
    const auto& native = *original->value_;
    const auto vertices = native.vertices();
    const auto polygons = native.polygons();
    const auto corners = native.corners();
    require(vertices.size() >= 4 && !polygons.empty() && corners.size() >= 3
            && native.frame().up == rgn::GroundUpAxis::positiveY
            && native.revision().identity == ground.revision.identity
            && native.settings().bodyHeight == ground.bodyHeight
            && native.settings().cellSize == ground.cellSize);
    for (const auto& polygon : polygons)
        require(polygon.cornerCount >= 3
                && polygon.firstCorner + polygon.cornerCount <= corners.size());
    for (const auto& corner : corners)
        require(corner.vertex < vertices.size()
                && (!corner.neighbor || *corner.neighbor < polygons.size()));
    for (const auto& vertex : vertices)
        require(vertex.x >= 0 && vertex.x <= 8 && vertex.z >= 0 && vertex.z <= 8);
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
    require(reused->statistics_.topologyReused
            && reused->value_->frame().origin.x == shifted.origin.x
            && reused->value_->revision().revision == shifted.revision.revision);
    require(reused->value_->vertices().data() == vertices.data());
    const auto firstVertex = vertices.front();
    require(rgnGroundMeshDestroy(original) == rgnReady);
    require(reused->value_->vertices().front() == firstVertex);
    require(rgnGroundMeshDestroy(reused) == rgnReady);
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
}
RgnStatus sample(void*, uint32_t, const RgnVec3*, RgnState*, uint64_t, uint64_t*) {
    return rgnAbsent;
}
void ownership() {
    auto* m = mesh();
    std::weak_ptr<const rgn::GroundMesh> retained = m->value_;
    RgnStatus destruction{};
    std::thread other([&] { destruction = rgnGroundMeshDestroy(m); });
    other.join();
    require(destruction == rgnWrongThread);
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

int main(int argc, char** argv) {
    require(argc == 2);
    if (!std::strcmp(argv[1], "topology"))
        topology();
    else if (!std::strcmp(argv[1], "resources"))
        resources();
    else if (!std::strcmp(argv[1], "ownership"))
        ownership();
    else
        require(false);
    std::cout << "PASS geometry " << argv[1] << '\n';
}
