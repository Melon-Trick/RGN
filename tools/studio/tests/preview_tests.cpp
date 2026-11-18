// Original RGN code; see modules/LICENSE.
#include "scene/preview.h"
#include "scene/box_geometry.h"
#include "application/settings.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio;
const SparseVolumeBuilder volumeBuilder;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
template <class F>
void refuses(F fn) {
    bool refused = false;
    try {
        fn();
    } catch (const std::exception&) {
        refused = true;
    }
    require(refused, "invalid preview refused");
}
std::array<double, 4> transform(const Matrix& matrix, std::array<double, 4> v) {
    std::array<double, 4> result{};
    for (std::size_t row = 0; row < 4; ++row)
        for (std::size_t col = 0; col < 4; ++col)
            result[row] += matrix[col * 4 + row] * v[col];
    return result;
}
void geometry() {
    RecastGroundBuilder builder;
    auto definition = defaultPreview();
    PreviewScene scene(
        definition, {builder, volumeBuilder}, {40, 1}, *std::pmr::new_delete_resource());
    require(scene.triangles().size()
                == 12 * (definition.platforms.size() + definition.obstacles.size()),
            "owned box topology");
    require(scene.ground().status == GroundBuildStatus::built
                && !scene.ground().mesh->polygons().empty(),
            "real Ground topology");
    const auto box = *Aabb::fromCorners({-1, -2, -3}, {1, 2, 3});
    std::size_t faces = 0;
    double volume = 0;
    forBoxTriangle(box, {}, [&](const Triangle& t) {
        ++faces;
        const auto normal = cross(t.b - t.a, t.c - t.a);
        require(dot(normal, (t.a + t.b + t.c) / 3 - box.center()) > 0, "outward winding");
        volume += dot(t.a, cross(t.b, t.c)) / 6;
    });
    require(faces == 12 && std::abs(volume - 48) < 1e-12, "closed box volume");
}
void camera() {
    const auto bounds = *Aabb::fromCorners({0, -1, -3}, {17, 2, 3});
    for (const auto aspect : {.5, 1., 2.}) {
        Camera camera(defaultSettings().camera);
        require(camera.frame(bounds, aspect), "frame camera for actual aspect");
        const auto matrices = camera.matrices(aspect);
        require(bool(matrices), "finite matrices");
        const auto center =
            transform(matrices->projection, transform(matrices->view, {0, 0, 0, 1}));
        require(std::abs(center[0] / center[3]) < 1e-7 && std::abs(center[1] / center[3]) < 1e-7,
                "target projects to center");
        const auto a = bounds.minimum(), b = bounds.maximum();
        for (auto x : {a.x, b.x})
            for (auto y : {a.y, b.y})
                for (auto z : {a.z, b.z}) {
                    const auto p = renderPosition({x, y, z}, matrices->origin);
                    require(bool(p), "local corner");
                    const auto clip =
                        transform(matrices->projection,
                                  transform(matrices->view, {(*p)[0], (*p)[1], (*p)[2], 1}));
                    require(clip[3] > 0 && std::abs(clip[0]) <= clip[3]
                                && std::abs(clip[1]) <= clip[3] && std::abs(clip[2]) <= clip[3],
                            "all corners inside frustum");
                }
    }
}
void precision() {
    const Vec3 origin{1e12, -1e12, 1e12};
    const auto p = renderPosition(origin + Vec3{.25, .5, -.25}, origin);
    require(p && (*p)[0] == .25F && (*p)[1] == .5F && (*p)[2] == -.25F,
            "subtract double origin before float");
    require(static_cast<float>(origin.x + .25) == static_cast<float>(origin.x),
            "absolute float would lose local offset");
    require(!renderPosition({std::numeric_limits<double>::max(), 0, 0}, {}),
            "render overflow refused");
    Camera camera(defaultSettings().camera);
    require(camera.frame(*Aabb::fromCorners(origin - Vec3{2, 2, 2}, origin + Vec3{2, 2, 2}), 1),
            "translated camera frame");
    const auto matrices = camera.matrices(1);
    require(matrices && matrices->origin == origin, "world origin preserved separately");
}
void admission() {
    Camera camera(defaultSettings().camera);
    require(!camera.setAngles(0, std::numbers::pi / 2), "camera pole refused");
    require(!camera.setAngles(std::numeric_limits<double>::quiet_NaN(), 0),
            "nonfinite yaw refused");
    require(!camera.matrices(1) && !camera.frame(*Aabb::fromCorners({0, 0, 0}, {1, 1, 1}), 0),
            "unframed/invalid aspect refused");
    auto bad = defaultSettings();
    bad.camera.nearPlane = bad.camera.farPlane;
    require(!bad.valid(), "invalid clip range");
    RecastGroundBuilder builder;
    auto definition = defaultPreview();
    definition.platforms.clear();
    refuses([&] {
        PreviewScene candidate(
            definition, {builder, volumeBuilder}, {40, 1}, *std::pmr::new_delete_resource());
    });
    definition = defaultPreview();
    definition.obstacles.push_back(*Aabb::fromCorners({100, 0, 0}, {101, 1, 1}));
    refuses([&] {
        PreviewScene candidate(
            definition, {builder, volumeBuilder}, {40, 1}, *std::pmr::new_delete_resource());
    });
    struct RefusingBuilder final : GroundBuilder {
        mutable int calls{};
        GroundBuildResult build(const GroundBuildInput&,
                                const GroundSettings&,
                                GroundBuildLimits,
                                WorkBudget&,
                                std::pmr::memory_resource&) const override {
            ++calls;
            return {GroundBuildStatus::backendFailure, {}, {}};
        }
    } alternate;
    refuses([&] {
        PreviewScene candidate(defaultPreview(),
                               {alternate, volumeBuilder},
                               {40, 1},
                               *std::pmr::new_delete_resource());
    });
    require(alternate.calls == 1, "substitutable builder refusal propagated");
}
void compoundBody() {
    RecastGroundBuilder builder;
    auto d = defaultPreview();
    require(d.body.parts().size() == 1 && d.body.retainedBytes() == 0,
            "legacy catalog normalizes to one inline box");
    d.origin = {1000, 0, -1000};
    const auto lateral = *Aabb::fromCorners({-.125, -.5, 4.5}, {.125, .25, 5});
    const std::array parts{d.body.parts().front(), lateral};
    d.body = simulation::BodyBoxes(parts, d.maximumGeometryBytes);
    const auto construct = [&] {
        return PreviewScene(d, {builder, volumeBuilder}, {41, 1}, *std::pmr::new_delete_resource());
    };
    const auto scene = construct();
    require(scene.definition().body.parts().data() == d.body.parts().data()
                && scene.bounds().maximum().z == d.origin.z + d.spawn.z + 5
                && scene.definition().body.bottomOffset() == .5,
            "offset geometry shares shape storage and contributes to world framing");
    const auto quota = d.maximumGeometryBytes;
    d.maximumGeometryBytes = d.body.retainedBytes() - 1;
    refuses([&] { construct(); });
    d.maximumGeometryBytes = quota;
    d.body = simulation::BodyBoxes(std::span(&lateral, 1), quota);
    refuses([&] { construct(); });
}

void resources() {
    ViewportLimits limits{100, 1000, 8, 80000};
    require(admitViewport(100, 100, limits)->bytes == 80000, "exact two-attachment payload cap");
    --limits.maximumTargetBytes;
    require(!admitViewport(100, 100, limits), "one byte below cap refuses");
    require(!admitViewport(101, 1, limits) && !admitViewport(0, 1, limits), "dimension limits");
    limits.maximumDimension = std::numeric_limits<int>::max();
    limits.maximumTargetBytes = std::numeric_limits<std::size_t>::max();
    require(
        !admitViewport(std::numeric_limits<int>::max(), std::numeric_limits<int>::max(), limits),
        "product overflow refused");
    RecastGroundBuilder builder;
    auto d = defaultPreview();
    d.maximumGeometryBytes = 0;
    refuses([&] {
        PreviewScene candidate(
            d, {builder, volumeBuilder}, {40, 1}, *std::pmr::new_delete_resource());
    });
    d = defaultPreview();
    d.maximumBuildWork = 0;
    refuses([&] {
        PreviewScene candidate(
            d, {builder, volumeBuilder}, {40, 1}, *std::pmr::new_delete_resource());
    });
    d = defaultPreview();
    d.groundLimits.maximumTemporaryBytes = 0;
    refuses([&] {
        PreviewScene candidate(
            d, {builder, volumeBuilder}, {40, 1}, *std::pmr::new_delete_resource());
    });
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "preview category");
        const std::string_view category = argv[1];
        if (category == "geometry")
            geometry();
        else if (category == "camera")
            camera();
        else if (category == "precision")
            precision();
        else if (category == "admission")
            admission();
        else if (category == "resources")
            resources();
        else if (category == "compound-body")
            compoundBody();
        else
            throw std::runtime_error("unknown preview category");
        std::printf("preview %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "preview: %s\n", e.what());
        return 1;
    }
}
