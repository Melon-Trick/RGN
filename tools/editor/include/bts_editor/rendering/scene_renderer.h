#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <array>
#include <optional>
#include <span>
#include <vector>

#include <bts_editor/actors/definition.h>
#include <bts_editor/actors/dynamics.h>
#include <bts_editor/geometry/scene_object.h>
#include <bts_editor/motion_preview.h>
#include <bts_editor/view/view_options.h>

namespace bts_editor::rendering {
using beyond_the_stars::Aabb;
using beyond_the_stars::Triangle;
using beyond_the_stars::Vec3;
enum class Pipeline {
    opaque,
    overlay,
    translucent,
    translucentOverlay
};
enum class Primitive {
    triangles,
    lines,
    points
};
/// Immediate command sink. begin/end are balanced; inputs are borrowed only
/// during each call. Backend owns resources and context/thread admission.
class IRenderSink {
public:
    IRenderSink() = default;
    IRenderSink(const IRenderSink&) = default;
    IRenderSink& operator=(const IRenderSink&) = default;
    IRenderSink(IRenderSink&&) = default;
    IRenderSink& operator=(IRenderSink&&) = default;
    virtual ~IRenderSink() = default;
    virtual void pipeline(Pipeline value) = 0;
    virtual void begin(Primitive value) = 0;
    virtual void end() = 0;
    virtual void color(float r, float g, float b, float a = 1) = 0;
    virtual void vertex(Vec3 point) = 0;
    virtual void hsvColor(float hue, float saturation, float value) = 0;
    virtual void pointSize(float value) = 0;
};
struct WorldView {
    std::span<const Triangle> triangles;
    std::span<const ActorDefinition> actors;
    std::span<const SceneObject> objects;
    ViewOptions view;
    float cellSize{}, cellHeight{}, voxelSize{};
    bool formation{};
};
struct EditorView {
    bool terrain{}, wireframe{}, grid{}, selectedObjectEdges{}, selectedAgent{};
    int selectedObject{-1};
    float gridSize{1}, brushRadius{};
    Vec3 gridCenter{};
    std::optional<Vec3> brushHit;
    const SceneObject* preview{};
};
struct FlowView {
    const void* identity{}; // shared routing identity, never dereferenced by drawing
    const beyond_the_stars::NavigationFlowField* field{};
    beyond_the_stars::NavDomain domain;
};
struct ActorView {
    Vec3 position{}, velocity{};
    const DynamicsFrame* dynamics{};
    const beyond_the_stars::PathResult* route{};
    const MotionPreview* preview{};
    std::span<const std::vector<Vec3>> guides;
    std::span<const Vec3> trail;
    std::span<const beyond_the_stars::NavigationTimedPoint> reservedPoints;
    FlowView flow;
};
/// Owner-thread, read-only view; borrowed storage remains valid for one draw.
/// Consumers supply live or historical actors without exposing Runner/Application.
class ISceneView {
public:
    ISceneView() = default;
    ISceneView(const ISceneView&) = default;
    ISceneView& operator=(const ISceneView&) = default;
    ISceneView(ISceneView&&) = default;
    ISceneView& operator=(ISceneView&&) = default;
    virtual ~ISceneView() = default;
    virtual WorldView world() const = 0;
    virtual Aabb bounds() const = 0;
    virtual EditorView editor() const = 0;
    virtual bool current() const = 0;
    virtual bool live() const = 0;
    virtual double seconds() const = 0;
    virtual std::size_t simulatedActors() const = 0;
    virtual int triangleOwner(std::size_t index) const = 0;
    virtual ActorView actor(std::size_t index) const = 0;
    virtual std::vector<const beyond_the_stars::NavigationInspection*>
    inspections(const ViewOptions& view) const = 0;
    virtual std::vector<beyond_the_stars::NavigationCongestionObservation> traffic() const = 0;
};
struct RenderStatistics {
    std::size_t vertices{}, hiddenPrimitives{};
};
/// Preserves layer order and shared vertex budget, without modifying the source.
[[nodiscard]] RenderStatistics drawScene(const ISceneView& scene, IRenderSink& sink);
} // namespace bts_editor::rendering
