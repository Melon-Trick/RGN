#pragma once

#include <vector>

#include <bts_editor/runner.h>

namespace editor_tests {
// Verification-only selection. Production keeps one owned native inspection buffer.
inline std::vector<beyond_the_stars::InspectionPrimitive>
regionTriangles(const bts_editor::Runner& runner, int actor = 0) {
    std::vector<beyond_the_stars::InspectionPrimitive> result;
    for (const auto& primitive : runner.inspection(actor).primitives)
        if (primitive.layer == beyond_the_stars::InspectionLayer::regions
            && primitive.kind == beyond_the_stars::InspectionPrimitiveKind::triangle)
            result.push_back(primitive);
    return result;
}
} // namespace editor_tests
