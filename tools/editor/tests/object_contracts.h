#pragma once
#include <bts_editor/scene/scene_io.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <set>
#include <stdexcept>

#include <bts_editor/scene/document.h>
#include <bts_editor/runner.h>
#include <nlohmann/json.hpp>

#include "inspection_contracts.h"

namespace editor_tests {
inline void objectContracts(const std::filesystem::path& output = {}) {
    using namespace bts_editor;
    const auto check = [](bool value) {
        if (!value)
            throw std::runtime_error("Persistent object contract failed");
    };
    Document document;
    document.procedural.terrain.amplitude = 0;
    document.generate();
    const auto baseCount = document.triangles.size();
    for (std::size_t i = 0; i < objectPresets.size(); ++i) {
        const std::size_t row = i / 4;
        auto object = makeObject(
            static_cast<ObjectKind>(i),
            {static_cast<float>(i % 4) * 7 - 10.5F, static_cast<float>(row) * 11 - 5.5F, 0});
        if (object.kind == ObjectKind::column)
            object.segments = 16;
        const auto geometry = objectGeometry(object);
        check(object.valid() && !geometry.empty());
        for (const auto& triangle : geometry)
            check(triangle.normal().finite() && triangle.normal().length() > .99F);
        document.addObject(object);
    }
    check(document.objects().size() == 8 && document.baseGeometry().size() == baseCount);
    auto object = document.objects().front();
    const auto original = object.transform;
    // A drag has several updates but exactly one undo checkpoint.
    object.transform[12] = 0;
    object.transform[13] = 0;
    document.updateObject(0, object);
    object.transform[14] = 3;
    document.updateObject(0, object, false);
    check(document.pickObject({0, 0, 20}, {0, 0, -1}) == 0);
    check(std::abs(document.pick({0, 0, 20}, {0, 0, -1})->z - 5) < 1.e-5F);
    check(document.undo() && document.objects().front().transform == original);
    check(document.redo() && document.objects().front().transform == object.transform);
    // Rotate a non-square box 90 degrees about Z and retain its world transform.
    object.transform[0] = 0;
    object.transform[1] = 4;
    object.transform[4] = -2;
    object.transform[5] = 0;
    document.updateObject(0, object);
    check(document.pickObject({0, 1.5F, 20}, {0, 0, -1}) == 0);
    check(document.pickObject({1.5F, 0, 20}, {0, 0, -1}) == -1);
    const auto beforeInvalid = document.revision;
    auto invalid = object;
    invalid.transform[0] = std::numeric_limits<float>::quiet_NaN();
    bool rejected = false;
    try {
        document.updateObject(0, invalid);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    check(rejected && document.revision == beforeInvalid
          && document.objects().front().transform == object.transform);
    document.removeObject(0);
    check(document.pickObject({0, 0, 20}, {0, 0, -1}) == -1 && document.undo());
    object.enabled = false;
    document.updateObject(0, object);
    check(document.pickObject({0, 0, 20}, {0, 0, -1}) == -1);
    check(document.undo());
    const auto path = std::filesystem::temp_directory_path() / "bts-editor-objects.json";
    saveDocument(document, path);
    const auto restored = loadDocument(path);
    check(restored.objects().size() == 8 && restored.triangles.size() == document.triangles.size());
    for (std::size_t i = 0; i < 8; ++i) {
        check(restored.objects()[i].transform == document.objects()[i].transform);
        check(restored.objects()[i].kind == document.objects()[i].kind);
    }
    // Original scene format remains readable, with its flattened geometry unchanged.
    auto data = nlohmann::json::parse(std::ifstream(path));
    data["editor_schema"] = 1;
    data.erase("objects");
    {
        std::ofstream file(path);
        file << data;
    }
    const auto legacy = loadDocument(path);
    check(legacy.objects().empty() && legacy.triangles.size() == baseCount);
    std::filesystem::remove(path);
    if (!output.empty())
        saveDocument(document, output / "object-gallery.json");
    // Both directions must traverse the generated slope/steps in the real Ground provider.
    for (const auto kind : {ObjectKind::ramp, ObjectKind::stairs}) {
        Document slope;
        slope.procedural.terrain.amplitude = 0;
        slope.generate();
        slope.addObject(makeObject(kind, {}));
        slope.actors.front().start = {0, -5, 0};
        slope.actors.front().goal = {0, 2.4F, 2};
        Runner runner;
        for (int direction = 0; direction < 2; ++direction) {
            check(runner.rebuild(slope) && runner.actors().front().runnable);
            const auto& points = runner.actors().front().route.path.points;
            check(points.size() > 1
                  && std::abs(points.front().position.z - points.back().position.z) > 1);
            std::swap(slope.actors.front().start, slope.actors.front().goal);
            ++slope.revision;
        }
    }
}
inline void regionContracts(const bts_editor::Runner& runner) {
    std::set<std::uint32_t> regions;
    for (const auto& polygon : runner.groundDebug().polygons)
        regions.insert(polygon.region);
    if (regions.size() < 2 || *regions.rbegin() == 0)
        throw std::runtime_error("External Recast regions were not retained");
    if (regionTriangles(runner).empty())
        throw std::runtime_error("External Recast detail geometry is missing");
    for (const auto& triangle : regionTriangles(runner))
        if (!regions.contains(triangle.region) || !triangle.points[0].finite()
            || !triangle.points[1].finite() || !triangle.points[2].finite())
            throw std::runtime_error("External detail triangles lost their source region");
}
} // namespace editor_tests
