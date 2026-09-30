#include "bts_editor/rendering/scene_renderer.h"

#include <algorithm>
#include <cstddef>

#include "bts_editor/view/view_options.h"
#include "draw_context.h"
namespace bts_editor::rendering {
DrawContext::DrawContext(const ISceneView& source, IRenderSink& output)
    : scene(source), sink(output), d(source.world()), editor(source.editor()), view(d.view),
      lift{0, 0, std::max(.003F, d.cellHeight * .12F)}, terrainEditor(editor.terrain) {
    if (terrainEditor) {
        view.visible.fill(false);
        view.visible[static_cast<std::size_t>(Layer::terrain)] = true;
        view.visible[static_cast<std::size_t>(Layer::actors)] = true;
        view.visible[static_cast<std::size_t>(Layer::program)] = true;
        view.visible[static_cast<std::size_t>(Layer::wireframe)] = editor.wireframe;
    }
}
bool DrawContext::budget(std::size_t vertices) {
    if (statistics.vertices + vertices > view.maximumPrimitives * 3) {
        ++statistics.hiddenPrimitives;
        return false;
    }
    statistics.vertices += vertices;
    return true;
}
void DrawContext::draw() {
    sink.pipeline(Pipeline::opaque);
    terrain();
    regions();
    corridors();
    sink.pipeline(Pipeline::opaque);
    bodies();
    if (view.xray)
        sink.pipeline(Pipeline::overlay);
    sink.begin(Primitive::lines);
    editorLines();
    traffic();
    brush();
    reservations();
    preview();
    flow();
    programs();
    inspection();
    routes();
    sink.end();
    vertices();
}
RenderStatistics drawScene(const ISceneView& scene, IRenderSink& sink) {
    DrawContext context(scene, sink);
    context.draw();
    return context.statistics;
}
} // namespace bts_editor::rendering
