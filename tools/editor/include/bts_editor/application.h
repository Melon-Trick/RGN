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
};
struct Application {
    Document document;
    Runner runner;
    Camera camera;
    Camera terrainCamera;
    Vec3 boxSize{2, 2, 2};
    std::array<char, 1024> filePath{};
    std::string error;
    bool playing{}, viewportHovered{};
    float speed{1}, brushRadius{3}, brushStrength{1};
    int tool{};
    double accumulator{};
    std::size_t renderedVertices{}, hiddenPrimitives{};
    void changed();
    void rebuild();
    void open(const std::string& path);
};
void drawPanels(Application& app);
void drawViewport(Application& app, bool terrainEditor = false);
void initializeRenderer();
void shutdownRenderer();
} // namespace bts_editor
