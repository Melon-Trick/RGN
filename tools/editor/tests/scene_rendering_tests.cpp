#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <vector>

#include <bts_editor/rendering/scene_renderer.h>

#include "assertions.h"
#include "beyond_the_stars/navigation/foundation/navigation_inspection.h"
#include "beyond_the_stars/planning/coordination/navigation_congestion.h"
#include "bts_editor/actors/definition.h"
#include "bts_editor/view/view_options.h"

namespace {
using namespace bts_editor;
using namespace bts_editor::rendering;
using namespace beyond_the_stars;
using editor_tests::require;
class RecordingSink final : public IRenderSink {
public:
    std::vector<Vec3> points;
    std::vector<Pipeline> pipelines;
    bool drawing{};
    void pipeline(Pipeline value) override {
        require(!drawing, "pipeline between batches");
        pipelines.push_back(value);
    }
    void begin(Primitive) override {
        require(!drawing, "balanced begin");
        drawing = true;
    }
    void end() override {
        require(drawing, "balanced end");
        drawing = false;
    }
    void color(float r, float g, float b, float a) override {
        require(std::isfinite(r + g + b + a), "finite color");
    }
    void vertex(Vec3 p) override {
        require(drawing && p.finite(), "finite vertex inside batch");
        points.push_back(p);
    }
    void pointSize(float value) override {
        require(value > 0, "positive point size");
    }
    void hsvColor(float h, float s, float v) override {
        require(std::isfinite(h + s + v), "finite HSV");
    }
};
class FixtureView final : public ISceneView {
public:
    std::vector<Triangle> triangles{{{0, 0, 0}, {2, 0, 0}, {2, 2, 0}},
                                    {{0, 0, 0}, {2, 2, 0}, {0, 2, 0}}};
    ViewOptions options;
    NavigationInspection inspection;
    bool valid{};
    mutable unsigned boundsCalls{};
    FixtureView() {
        options.visible.fill(false);
        options.maximumPrimitives = 1000;
    }
    WorldView world() const override {
        return {triangles, {}, {}, options, .2F, .1F, 1, false};
    }
    Aabb bounds() const override {
        ++boundsCalls;
        return {{0, 0, 0}, {2, 2, 2}};
    }
    EditorView editor() const override {
        return {};
    }
    bool current() const override {
        return valid;
    }
    bool live() const override {
        return true;
    }
    double seconds() const override {
        return 0;
    }
    std::size_t simulatedActors() const override {
        return 0;
    }
    int triangleOwner(std::size_t) const override {
        return -1;
    }
    ActorView actor(std::size_t) const override {
        throw std::logic_error("no actors");
    }
    std::vector<const NavigationInspection*> inspections(const ViewOptions&) const override {
        return {&inspection};
    }
    std::vector<NavigationCongestionObservation> traffic() const override {
        return {};
    }
};
void sharedBudget() {
    FixtureView source;
    source.options.visible[static_cast<std::size_t>(Layer::terrain)] = true;
    RecordingSink sink;
    auto result = drawScene(source, sink);
    require(result.vertices == 6 && sink.points.size() == 6 && !sink.drawing,
            "terrain consumes its exact budget");
    require(sink.points.front() == source.triangles.front().a, "geometry unchanged");
    source.options.maximumPrimitives = 1;
    sink = {};
    result = drawScene(source, sink);
    require(result.vertices == 3 && result.hiddenPrimitives == 1 && sink.points.size() == 3,
            "whole primitive refused at shared limit");
    source.options.visible.fill(false);
    sink = {};
    result = drawScene(source, sink);
    require(result.vertices == 0 && sink.points.empty() && !sink.drawing, "all layers disabled");
    require(source.boundsCalls == 0, "hidden bounds do not scan scene geometry");
}
void inspectionFiltering() {
    FixtureView source;
    source.valid = true;
    source.options.visible[static_cast<std::size_t>(Layer::regions)] = true;
    InspectionPrimitive p;
    p.layer = InspectionLayer::regions;
    p.kind = InspectionPrimitiveKind::triangle;
    p.region = 7;
    p.points[0] = {0, 0, 0};
    p.points[1] = {2, 0, 0};
    p.points[2] = {0, 2, 0};
    source.inspection.primitives.push_back(p);
    RecordingSink sink;
    auto result = drawScene(source, sink);
    require(result.vertices == 3 && sink.points.size() == 3, "region surface emitted once");
    source.options.regionFilter = 8;
    sink = {};
    result = drawScene(source, sink);
    require(result.vertices == 0 && sink.points.empty(), "other regions filtered");
    source.options.regionFilter = 7;
    source.valid = false;
    sink = {};
    result = drawScene(source, sink);
    require(result.vertices == 0 && sink.points.empty(), "stale navigation hidden");
}
void primitiveKinds() {
    FixtureView source;
    source.valid = true;
    source.options.visible[static_cast<std::size_t>(Layer::navmesh)] = true;
    for (const auto kind : {InspectionPrimitiveKind::point,
                            InspectionPrimitiveKind::line,
                            InspectionPrimitiveKind::triangle,
                            InspectionPrimitiveKind::box}) {
        InspectionPrimitive primitive;
        primitive.layer = InspectionLayer::surface;
        primitive.kind = kind;
        for (std::size_t corner = 0; corner < 8; ++corner)
            primitive.points[corner] = {static_cast<float>(corner & 1U),
                                        static_cast<float>((corner >> 1U) & 1U),
                                        static_cast<float>((corner >> 2U) & 1U)};
        source.inspection.primitives.push_back(primitive);
    }
    RecordingSink sink;
    const auto result = drawScene(source, sink);
    require(result.vertices == 38 && sink.points.size() == 38 && !sink.drawing,
            "point, line, triangle and xyz-bit box consume whole primitives");
}
} // namespace
int main() {
    try {
        sharedBudget();
        inspectionFiltering();
        primitiveKinds();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
