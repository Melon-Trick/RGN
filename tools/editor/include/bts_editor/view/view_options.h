#pragma once
#include <array>
#include <cstddef>

namespace bts_editor {
enum class Layer : std::size_t {
    terrain,
    wireframe,
    vertices,
    navmesh,
    corridor,
    tiles,
    links,
    path,
    actors,
    velocity,
    avoidance,
    trails,
    bounds,
    voxels,
    regions,
    program,
    corridorDetails,
    curve,
    dynamics,
    traffic,
    reservations,
    flowField,
    count
};
enum class ViewPreset {
    navigation,
    regions,
    mesh
};

struct ViewOptions {
    std::array<bool, static_cast<std::size_t>(Layer::count)> visible{};
    bool selectedActorOnly{true};
    bool xray{};
    int regionFilter{-1};
    int selectedActor{};
    std::size_t maximumPrimitives{200'000};
    int maximumFlowArrows{256};
    ViewOptions();
    void applyPreset(ViewPreset preset);
    [[nodiscard]] bool show(Layer layer) const;
};
} // namespace bts_editor
