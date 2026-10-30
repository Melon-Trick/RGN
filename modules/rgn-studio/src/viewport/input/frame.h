#pragma once
#include <imgui.h>

#include <rgn_editor/application.h>
namespace rgn_editor::viewport_detail {
/// Owner-thread UI adapter for one immediate frame. Services remain in their
/// scene/camera/renderer contracts; this context owns no navigation or GPU state.
struct ViewportFrame {
    Application& app;
    bool terrainEditor;
    Camera& camera;
    ImVec2 position, size;
    Matrix view{}, projection{};
    explicit ViewportFrame(Application& owner, bool terrain)
        : app(owner), terrainEditor(terrain), camera(terrain ? owner.terrainCamera : owner.camera) {
    }
    void toolbar();
    bool layout();
    void cameraGestures();
    void image() const;
    bool gizmo();
    bool paletteDrop();
    void pointer(bool overGizmo, bool placeDropped);
    void brush(std::optional<Vec3> hit);
    void placeObject(std::optional<Vec3> hit, bool placeDropped);
    void render();
};
[[nodiscard]] Vec3 placement(const Application& app, Vec3 point);
} // namespace rgn_editor::viewport_detail
