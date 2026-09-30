#include <beyond_the_stars/navigation/foundation/math_constants.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "bts_editor/rendering/scene_renderer.h"
#include "bts_editor/view/layer_catalog.h"
#include "bts_editor/view/view_options.h"
#include "draw_context.h"
namespace bts_editor::rendering {
void DrawContext::color(Layer layer) {
    const auto& c = layerDefinitions[static_cast<std::size_t>(layer)].color;
    sink.color(c[0], c[1], c[2]);
}
void DrawContext::line(Vec3 a, Vec3 b) {
    vertex(a);
    vertex(b);
}
void DrawContext::triangleEdges(const Triangle& triangle, Vec3 offset) {
    line(triangle.a + offset, triangle.b + offset);
    line(triangle.b + offset, triangle.c + offset);
    line(triangle.c + offset, triangle.a + offset);
}
void DrawContext::box(Aabb bounds) {
    const auto a = bounds.min, b = bounds.max;
    const std::array<Vec3, 8> corners{{a,
                                       {b.x, a.y, a.z},
                                       {b.x, b.y, a.z},
                                       {a.x, b.y, a.z},
                                       {a.x, a.y, b.z},
                                       {b.x, a.y, b.z},
                                       b,
                                       {a.x, b.y, b.z}}};
    for (std::size_t i = 0; i < 4; ++i) {
        line(corners[i], corners[(i + 1) % 4]);
        line(corners[i + 4], corners[(i + 1) % 4 + 4]);
        line(corners[i], corners[i + 4]);
    }
}
void DrawContext::ring(Vec3 p, float radius) {
    for (int i = 0; i < 32; ++i) {
        const float a = beyond_the_stars::math::tau * static_cast<float>(i) / 32.F;
        const float b = beyond_the_stars::math::tau * static_cast<float>(i + 1) / 32.F;
        line(p + Vec3{std::cos(a) * radius, std::sin(a) * radius, 0},
             p + Vec3{std::cos(b) * radius, std::sin(b) * radius, 0});
    }
}
void DrawContext::actorColor(std::size_t i, float brightness) {
    const auto hue = std::fmod(static_cast<float>(i) * .618034F + .1F, 1.F);
    sink.hsvColor(hue, .75F, brightness);
}
void DrawContext::regionColor(std::uint32_t region, const beyond_the_stars::Triangle& triangle) {
    const auto hue = std::fmod(static_cast<float>(region) * .618034F + .1F, 1.F);
    const float light =
        .55F + .3F * std::abs(beyond_the_stars::dot(triangle.normal(), Vec3{.3F, -.4F, .866F}));
    sink.hsvColor(hue, .38F, light);
}
} // namespace bts_editor::rendering
