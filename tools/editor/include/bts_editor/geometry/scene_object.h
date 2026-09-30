#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace bts_editor {
enum class ObjectKind {
    box,
    slab,
    wall,
    ramp,
    stairs,
    ladder,
    column,
    bridge,
    count
};
using Matrix = std::array<float, 16>;
enum class ObjectTraversal {
    none,
    climb,
    ladder
};
inline constexpr Matrix identityMatrix{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
struct ObjectPreset {
    const char* name;
    beyond_the_stars::Vec3 size;
};
inline constexpr std::array<ObjectPreset, 8> objectPresets{{{"Bloc", {2, 2, 2}},
                                                            {"Dalle", {4, 4, .3F}},
                                                            {"Mur", {5, .4F, 3}},
                                                            {"Rampe", {3, 6, 2}},
                                                            {"Escalier", {3, 6, 2}},
                                                            {"Echelle", {1, .3F, 4}},
                                                            {"Colonne", {1.5F, 1.5F, 4}},
                                                            {"Passerelle", {3, 8, 2}}}};
struct SceneObject {
    ObjectKind kind{ObjectKind::box};
    std::string name{"Bloc"};
    Matrix transform{identityMatrix};
    int segments{8};
    bool enabled{true};
    ObjectTraversal traversal{ObjectTraversal::none};
    // Local anchors follow object transforms; the host validates the swept body.
    beyond_the_stars::Vec3 traversalEntry{0, -3, 0};
    beyond_the_stars::Vec3 traversalExit{0, 3, 1};
    [[nodiscard]] bool valid() const;
};
[[nodiscard]] SceneObject makeObject(ObjectKind kind, beyond_the_stars::Vec3 position);
[[nodiscard]] std::vector<beyond_the_stars::Triangle> objectGeometry(const SceneObject& object);
[[nodiscard]] beyond_the_stars::Vec3 transformPoint(const Matrix& matrix,
                                                    beyond_the_stars::Vec3 point);
} // namespace bts_editor
