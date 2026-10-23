#pragma once
#include <filesystem>
#include <vector>

#include <rgn_editor/scene/editing/scene_edit.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/terrain/terrain_brush.h>

#include "assertions.h"
#include "layer_persistence_contracts.h"

namespace editor_tests {
inline void sceneEditContracts() {
    using namespace rgn_editor;
    Document document;
    document.procedural.terrain.amplitude = 0;
    document.generate();
    document.addObject(makeObject(ObjectKind::ramp, {2, 3, 1}));
    const auto original = document.objects().front();
    SceneDrag drag;
    require(drag.begin(EditTarget::object, 0, {2, 3, 1}, {2.3F, 3.2F, 10}, {0, 0, -1}),
            "object drag start");
    require(!drag.update(document, {2.3F, 3.2F, 10}, {0, 0, -1}, 1),
            "object jumps on initial grab");
    require(drag.update(document, {4.8F, 4.2F, 10}, {0, 0, -1}, 1), "object drag");
    require(drag.update(document, {6.8F, 5.2F, 10}, {0, 0, -1}, 1), "continuous object drag");
    require(document.objects().front().transform[14] == 1, "horizontal drag changes altitude");
    require(document.undo() && document.objects().front().transform == original.transform,
            "drag creates multiple undo checkpoints");
    require(document.redo() && document.objects().front().transform[12] == 7, "snapped drag redo");
    const auto goal = document.actors.front().goal;
    require(drag.begin(EditTarget::agent, 0, {1, 2, 3}, {1.2F, 2.1F, 10}, {0, 0, -1}),
            "agent drag start");
    require(drag.update(document, {3.2F, 4.1F, 10}, {0, 0, -1}, 0), "agent drag");
    require((document.actors.front().start - Vec3{3, 4, 3}).length() < 1.e-5F
                && document.actors.front().goal == goal,
            "agent drag loses grab offset or moves goal");
    require(!planeHit({0, 0, 2}, {1, 0, 0}, 0) && !planeHit({0, 0, 2}, {0, 0, 1}, 0),
            "invalid plane ray accepted");
    const auto before = document.baseGeometry().front();
    document.sculpt({0, 0, 0}, 100, 1, true);
    document.sculpt({0, 0, 0}, 100, 1, false);
    require(document.undo() && document.baseGeometry().front().a == before.a,
            "continuous brush does not undo as one gesture");
    document.sculpt({0, 0, 0}, 100, 1, true, 4);
    require(document.baseGeometry().front().a.z > 0 && document.baseGeometry().front().a.z <= 4,
            "flatten brush overshoots altitude");
    require(document.objects().front().transform[14] == 1, "brush deforms parametric objects");
    std::vector<rgn::Triangle> peak{{{0, 0, 3}, {1, 0, 0}, {0, 1, 0}},
                                    {{0, 0, 3}, {0, -1, 0}, {1, 0, 0}}};
    applyTerrainBrush(peak, {}, {2, 1, 0, BrushOperation::smooth});
    require(peak[0].a.z == 0 && peak[0].a == peak[1].a && peak[0].b == peak[1].c,
            "smoothing fails to reduce a peak or cracks shared vertices");
    document.procedural.terrain.baseHeight = 3;
    document.procedural.terrain.frequency = .12F;
    document.procedural.terrain.octaves = 6;
    document.procedural.terrain.persistence = .7F;
    document.procedural.seed = 123456;
    const auto path = std::filesystem::temp_directory_path() / "rgn-editor-relief.json";
    saveDocument(document, path);
    const auto loaded = loadDocument(path);
    std::filesystem::remove(path);
    require(loaded.procedural.terrain.baseHeight == 3 && loaded.procedural.terrain.frequency == .12F
                && loaded.procedural.terrain.octaves == 6
                && loaded.procedural.terrain.persistence == .7F && loaded.procedural.seed == 123456,
            "relief parameters lost on save");
    layerPersistenceContracts(document);
}
} // namespace editor_tests
