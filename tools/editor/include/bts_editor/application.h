#pragma once
#include <array>
#include <string>

#include <bts_editor/scene/document.h>
#include <bts_editor/file_dialog.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/editing/scene_edit.h>
#include <bts_editor/jobs/scene_job.h>

namespace bts_editor {
struct Camera {
    Vec3 target{};
    float distance{60}, yaw{-.8F}, pitch{.8F};
    void frame(Aabb bounds);
    [[nodiscard]] Vec3 eye() const;
    void matrices(float aspect, Matrix& view, Matrix& projection) const;
};
struct Application {
    Document document{InitialScene::empty};
    Runner runner;
    SceneJob job;
    bool playAfterBuild{};
    double importMs{};
    FileDialog fileDialog;
    Camera camera;
    Camera terrainCamera;
    std::array<char, 1024> filePath{};
    std::string error;
    bool playing{}, viewportHovered{};
    bool pauseOnFailure{true};
    int timelineIndex{-1};
    bool replaying{};
    double replayAccumulator{};
    float speed{1}, brushRadius{3}, brushStrength{1};
    EditTool tool{EditTool::select};
    EditTarget selection{EditTarget::none}, popup{EditTarget::none};
    SceneDrag drag;
    int pointToPlace{-1};
    int selectedObject{-1}, objectKind{}, gizmoOperation{}, requestedTab{-1};
    bool terrainWorkspace{}, gizmoEditing{}, inspectorEditing{}, snapEnabled{true}, localAxes{},
        grid{true};
    float gridSize{1};
    float rotationSnap{15};
    bool terrainWireframe{};
    bool brushEditing{};
    float brushHeight{};
    std::optional<Vec3> brushHit;
    std::optional<SceneObject> preview;
    bool rightOrbit{};
    double accumulator{};
    std::size_t renderedVertices{}, hiddenPrimitives{};
    void changed();
    void rebuild(bool play = false, bool continueFromObservations = false);
    void open(const std::string& path);
    void pollJob();
    [[nodiscard]] Vec3 actorPosition(std::size_t index) const;
    [[nodiscard]] const DynamicsFrame* actorDynamics(std::size_t index) const;
    [[nodiscard]] Vec3 actorVelocity(std::size_t index) const;
    [[nodiscard]] const beyond_the_stars::PathResult& actorRoute(std::size_t index) const;
    [[nodiscard]] const TimelineFrame* timelineFrame() const;
    [[nodiscard]] ActorDefinition* selectedActor();
};
void drawPanels(Application& app);
void drawTimeline(Application& app);
void drawRunnerControls(Application& app);
void drawFormationControls(Application& app);
void drawAvoidanceMotionControls(Application& app);
void drawRunnerReport(Application& app);
void drawRunnerMetrics(const Application& app);
void drawViewport(Application& app);
void drawObjectPalette(Application& app);
void drawObjectInspector(Application& app);
void drawObjectProperties(Application& app);
void drawScenePopups(Application& app);
void drawActorList(Application& app);
void drawActorInspector(Application& app);
void drawActorDynamics(Application& app, ActorDefinition& actor);
void drawAgentCapabilities(Application& app, ActorDefinition& actor);
void sceneViewportInput(Application& app, Vec3 origin, Vec3 direction, std::optional<Vec3> hit);
void drawActorContext(Application& app);
void initializeRenderer();
void shutdownRenderer();
} // namespace bts_editor
