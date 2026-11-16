// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>

namespace rgn_java::destination {
struct GraphWireLayout {
    std::size_t revision, graph, callback, presence, bound, arcs, arc;
};
struct TableWireLayout {
    GraphWireLayout graph;
    std::size_t input, pointer, report, lookup;
};
// Logical compatibility widths combine fixed field sizes and shared input layouts.
// Typed consumers account for their wire footprint before invoking native owners.
TableWireLayout tableWireLayout() noexcept;
struct PhysicalWireLayout {
    std::size_t ground, triangle, move, volume, variant, volumeMove, state, observation, follow;
};
PhysicalWireLayout physicalWireLayout() noexcept;
}
