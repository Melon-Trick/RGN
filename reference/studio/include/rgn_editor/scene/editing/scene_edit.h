#pragma once
#include <optional>

#include <rgn_editor/scene/document.h>

namespace rgn_editor {
enum class EditTool {
    select,
    object,
    raise,
    lower,
    flatten,
    smooth,
    agent,
    start,
    goal,
    waypoint,
    center
};
enum class EditTarget {
    none,
    object,
    agent
};
struct SceneDrag {
    EditTarget target{EditTarget::none};
    std::size_t index{};
    Vec3 anchor{}, grab{};
    bool recorded{};
    [[nodiscard]] bool
    begin(EditTarget kind, std::size_t selected, Vec3 position, Vec3 origin, Vec3 direction);
    [[nodiscard]] bool update(Document& document, Vec3 origin, Vec3 direction, float snap);
};
[[nodiscard]] std::optional<Vec3> planeHit(Vec3 origin, Vec3 direction, float height);
} // namespace rgn_editor
