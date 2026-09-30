#pragma once
#include <beyond_the_stars/world/spatial/spatial_math.h>

#include <optional>

namespace bts_editor {
using beyond_the_stars::Vec3;
struct Application;
namespace selection {
// One borrowed viewport observation. No global UI state is read by commands.
// Drag processing takes precedence over selection and placement.
struct PointerInput {
    Vec3 origin, direction;
    std::optional<Vec3> hit;
    bool leftClicked{}, leftDragging{}, leftReleased{}, rightReleased{};
};
void apply(Application& app, const PointerInput& input);
} // namespace selection
} // namespace bts_editor
