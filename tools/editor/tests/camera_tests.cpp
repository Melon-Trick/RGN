#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>

#include <bts_editor/presentation/camera.h>

#include "assertions.h"
#include "bts_editor/geometry/scene_object.h"
namespace {
using namespace bts_editor;
using editor_tests::require;
float component(const Matrix& m, Vec3 p, std::size_t row) {
    return m[row] * p.x + m[4 + row] * p.y + m[8 + row] * p.z + m[12 + row];
}
void scaleContracts() {
    for (float scale : {.001F, 1.F, 1000.F, 100000.F})
        for (float aspect : {.25F, 1.F, 4.F})
            for (float yaw : {-2.F, 0.F, 2.F})
                for (float pitch : {-1.5F, -.2F, .8F, 1.5F}) {
                    Camera camera;
                    camera.frame({{-scale, -scale, -scale}, {scale, scale, scale}});
                    camera.yaw = yaw;
                    camera.pitch = pitch;
                    Matrix view{}, projection{};
                    camera.matrices(aspect, view, projection);
                    require(std::ranges::all_of(view, [](float v) { return std::isfinite(v); })
                                && std::ranges::all_of(projection,
                                                       [](float v) { return std::isfinite(v); }),
                            "finite matrices across scales and aspects");
                    const auto eye = camera.eye();
                    const float tolerance = std::max(.00001F, camera.distance * 1.e-5F);
                    require(std::abs(component(view, eye, 0)) < tolerance
                                && std::abs(component(view, eye, 1)) < tolerance
                                && std::abs(component(view, eye, 2)) < tolerance,
                            "view maps eye to its origin");
                    require(std::abs(component(view, camera.target, 2) + camera.distance)
                                < tolerance,
                            "target remains on camera forward axis");
                    require(std::abs(projection[0] * aspect - projection[5]) < 1.e-5F,
                            "aspect ratio does not distort vertical field of view");
                }
}
} // namespace
int main() {
    try {
        scaleContracts();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
