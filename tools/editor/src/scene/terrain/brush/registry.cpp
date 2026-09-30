#include <beyond_the_stars/framework/dispatch/static_algorithm_table.h>

#include <array>
#include <cstddef>
#include <utility>

#include <bts_editor/scene/terrain/terrain_brush.h>

#include "algorithm.h"

namespace bts_editor::brush_detail {
namespace {
constexpr beyond_the_stars::foundation_detail::
    StaticAlgorithmTable<BrushOperation, Algorithm, static_cast<std::size_t>(BrushOperation::count)>
        algorithms{std::array{std::pair{BrushOperation::elevate, &elevate},
                              std::pair{BrushOperation::flatten, &flatten},
                              std::pair{BrushOperation::smooth, &smooth}}};
}
Algorithm algorithm(BrushOperation operation) noexcept {
    const auto* selected = algorithms.find(operation);
    return selected ? *selected : nullptr;
}
} // namespace bts_editor::brush_detail
