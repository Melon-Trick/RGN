#pragma once
#include <array>
#include <string>

#include <rgn_editor/file_dialog.h>
#include <rgn_editor/jobs/scene_job.h>
#include <rgn_editor/presentation/camera.h>
#include <rgn_editor/rendering/viewport_renderer.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/editing/scene_edit.h>

namespace rgn_editor {

namespace selection {
struct PointerInput;
}
struct Application {
    std::unique_ptr<rendering::IViewportRenderer> renderer;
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
    /// Render/timeline observation of raw points, topology and query diagnostics. Raw corridor
    /// samples may be released after execution preparation; this is not a new query input.
    [[nodiscard]] const rgn::PathResult& actorRoute(std::size_t index) const;
    [[nodiscard]] const TimelineFrame* timelineFrame() const;
    [[nodiscard]] ActorDefinition* selectedActor();
};
void drawPanels(Application& app);
void drawTimeline(Application& app);
void drawRunnerControls(Application& app);
void drawFormationControls(Application& app);
void drawAvoidanceMotionControls(Application& app);
void drawArrivalPlacementControls(Application& app);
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
void sceneViewportInput(Application& app, const selection::PointerInput& input);
void sceneViewportInput(Application& app, Vec3 origin, Vec3 direction, std::optional<Vec3> hit);
void drawActorContext(Application& app);
} // namespace rgn_editor
