#pragma once
#include <algorithm>
#include <array>
#include <filesystem>
#include <iostream>
#include <utility>

#include <bts_editor/document.h>
#include <bts_editor/runner.h>

#include "assertions.h"

namespace editor_tests {
inline float regionHeight(const bts_editor::Runner& runner) {
    float height = -1000;
    for (const auto& triangle : runner.regions())
        height =
            std::max({height, triangle.geometry.a.z, triangle.geometry.b.z, triangle.geometry.c.z});
    return height;
}
inline void regionSurfaceContracts(const std::filesystem::path& output = {}) {
    using namespace bts_editor;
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
        std::cout << "Hill direction=" << direction << " rendered=" << runner.regions().size()
                  << " coarse=" << fanTriangles << " peak=" << regionHeight(runner) << '\n';
        require(runner.regions().size() > fanTriangles && regionHeight(runner) > 2.5F,
                "region renderer misses detailed summit triangles");
        require(!runner.actors().front().route.path.topology.empty(), "hill route lacks corridor");
        const auto* cached = runner.regions().data();
        require(runner.reset(document) && runner.regions().data() == cached,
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
