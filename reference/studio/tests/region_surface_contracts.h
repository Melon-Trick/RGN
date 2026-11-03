#pragma once
#include <algorithm>
#include <array>
#include <filesystem>
#include <iostream>
#include <utility>

#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>

#include "assertions.h"
#include "inspection_contracts.h"

namespace editor_tests {
inline float regionHeight(const rgn_editor::Runner& runner) {
    float height = -1000;
    for (const auto& triangle : regionTriangles(runner))
        height =
            std::max({height, triangle.points[0].z, triangle.points[1].z, triangle.points[2].z});
    return height;
}
inline void regionSurfaceContracts(const std::filesystem::path& output = {}) {
    using namespace rgn_editor;
    Document document(InitialScene::empty);
    document.actors.push_back({});
    auto& actor = document.actors.front();
    actor.start = {-12, 0, 0};
    actor.goal = {12, 0, 0};
    Runner runner;
    require(runner.rebuild(document), "flat region build");
    require(regionHeight(runner) < .3F, "initial region is not flat");
    document.sculpt({}, 8, 3);
    require(!runner.current(document), "terrain edit keeps stale navigation current");
    for (int direction = 0; direction < 2; ++direction) {
        require(runner.rebuild(document) && runner.actors().front().runnable, "edited hill route");
        std::size_t fanTriangles{};
        for (const auto& polygon : runner.groundDebug().polygons)
            fanTriangles += polygon.vertexCount - 2;
        std::cout << "Hill direction=" << direction
                  << " rendered=" << regionTriangles(runner).size() << " coarse=" << fanTriangles
                  << " peak=" << regionHeight(runner) << '\n';
        require(regionTriangles(runner).size() > fanTriangles && regionHeight(runner) > 2.5F,
                "region renderer misses detailed summit triangles");
        require(!runner.actors().front().route.path.topology.empty(), "hill route lacks corridor");
        const auto* cached = runner.inspection().primitives.data();
        require(runner.reset(document) && runner.inspection().primitives.data() == cached,
                "reset needlessly replaces cached detail mesh");
        std::swap(actor.start, actor.goal);
        ++document.revision;
    }
    if (!output.empty()) {
        document.view.applyPreset(ViewPreset::regions);
        saveDocument(document, output / "sculpted-regions.json");
        document.view.applyPreset(ViewPreset::navigation);
        saveDocument(document, output / "sculpted-corridor.json");
        document.view.applyPreset(ViewPreset::mesh);
        saveDocument(document, output / "sculpted-mesh.json");
    }
    require(document.undo() && runner.rebuild(document) && regionHeight(runner) < .3F,
            "undo does not restore flat region geometry");
}
} // namespace editor_tests
