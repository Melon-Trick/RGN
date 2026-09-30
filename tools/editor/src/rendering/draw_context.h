#pragma once
#include <bts_editor/rendering/scene_renderer.h>
#include <bts_editor/view/layer_catalog.h>
namespace bts_editor::rendering {
struct DrawContext {
    const ISceneView& scene;
    IRenderSink& sink;
    WorldView d;
    EditorView editor;
    ViewOptions view;
    Vec3 lift;
    bool terrainEditor;
    RenderStatistics statistics;
    DrawContext(const ISceneView& source, IRenderSink& output);
    bool budget(std::size_t vertices);
    void vertex(Vec3 p) {
        sink.vertex(p);
    }
    void color(Layer layer);
    void line(Vec3 a, Vec3 b);
    void triangleEdges(const Triangle& triangle, Vec3 offset);
    void box(Aabb bounds);
    void ring(Vec3 point, float radius);
    void actorColor(std::size_t index, float brightness = 1);
    void regionColor(std::uint32_t region, const Triangle& triangle);
    void terrain();
    void regions();
    void corridors();
    void bodies();
    void editorLines();
    void traffic();
    void brush();
    void reservations();
    void preview();
    void flow();
    void programs();
    void vertices();
    void inspection();
    void routes();
    void routePath(const ActorView& a);
    void routeLinks(const ActorView& a);
    void routeCurve(const ActorView& a, std::size_t i);
    void routeTrail(const ActorView& a);
    void routeVelocity(const ActorView& a);
    void routeAvoidance(const ActorView& a);
    void routeCorridorEdges(const ActorView& a);
    void program(std::size_t i);
    void dynamics(std::size_t i);
    void corridorSurface(const beyond_the_stars::PathResult& route);
    std::optional<Layer>
    inspectionLayer(const beyond_the_stars::InspectionPrimitive& primitive) const;
    void inspectionPrimitive(const beyond_the_stars::InspectionPrimitive& primitive);
    void flowEntries(const FlowView& entry);
    void draw();
};
} // namespace bts_editor::rendering
