#pragma once

#include <vector>

#include <rgn_editor/runner.h>

namespace editor_tests {
// Verification-only selection. Production keeps one owned native inspection buffer.
inline std::vector<rgn::InspectionPrimitive> regionTriangles(const rgn_editor::Runner& runner,
                                                             int actor = 0) {
    std::vector<rgn::InspectionPrimitive> result;
    for (const auto& primitive : runner.inspection(actor).primitives)
        if (primitive.layer == rgn::InspectionLayer::regions
            && primitive.kind == rgn::InspectionPrimitiveKind::triangle)
            result.push_back(primitive);
    return result;
}
} // namespace editor_tests
