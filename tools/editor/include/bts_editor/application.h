#pragma once
#include <array>
#include <string>

#include <bts_editor/document.h>
#include <bts_editor/runner.h>

namespace bts_editor {
struct Camera {
    Vec3 target{};
    float distance{60}, yaw{-.8F}, pitch{.8F};
    void frame(Aabb bounds);
    [[nodiscard]] Vec3 eye() const;
    void matrices(float aspect, Matrix& view, Matrix& projection) const;
};
struct Application {
    Document document;
    Runner runner;
    Camera camera;
    Camera terrainCamera;
    std::array<char, 1024> filePath{};
    std::string error;
    bool playing{}, viewportHovered{};
    float speed{1}, brushRadius{3}, brushStrength{1};
    int tool{};
    int selectedObject{-1}, objectKind{}, gizmoOperation{}, requestedTab{-1};
    bool terrainWorkspace{}, gizmoEditing{}, inspectorEditing{}, snapEnabled{true}, localAxes{},
        grid{true};
    float gridSize{1};
    bool terrainWireframe{};
    std::optional<SceneObject> preview;
    double accumulator{};
    std::size_t renderedVertices{}, hiddenPrimitives{};
    void changed();
    void rebuild();
    void open(const std::string& path);
};
void drawPanels(Application& app);
void drawViewport(Application& app);
void drawObjectPalette(Application& app);
void drawObjectInspector(Application& app);
void initializeRenderer();
void shutdownRenderer();
} // namespace bts_editor
