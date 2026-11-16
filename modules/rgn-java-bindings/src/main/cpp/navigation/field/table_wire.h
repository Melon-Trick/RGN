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
// Compatibility widths are measured from the C records. The typed consumers
// account for their wire footprint without passing any C records or handles.
TableWireLayout tableWireLayout() noexcept;
struct PhysicalWireLayout {
    std::size_t ground, triangle, move, volume, variant, volumeMove, state, observation, follow;
};
PhysicalWireLayout physicalWireLayout() noexcept;
}
