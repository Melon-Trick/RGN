// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../navigation_context.h"
#include <rgn/world/planar_controls.h>
#include <cstring>

using namespace rgn_java;
namespace {
rgn::GroundSettings groundSettings(const RgnGroundMeshSettings& s) noexcept {
    return {s.cellSize,
            s.cellHeight,
            s.bodyHeight,
            s.bodyRadius,
            s.climb,
            s.slopeDegrees,
            s.contourErrorCells,
            s.edgeLengthCells,
            s.minimumRegionCells,
            s.mergeRegionCells,
            s.verticesPerPolygon,
            s.inputError};
}
bool zero(RgnVec3 v) noexcept {
    return vector(v) == rgn::Vec3{};
}
void publish(RgnBoundsResult& out, const std::optional<rgn::Aabb>& box) noexcept {
    if (box) {
        out.hasValue = 1;
        out.bounds = {wire(box->minimum()), wire(box->maximum())};
    }
}
}
// All entry points have a fixed number of scalar operands: O(1) time and stack,
// no temporary/retained heap or cache. Native constant-size math is included;
// FFM allocation/VM costs and any subsequent navigation are excluded.
extern "C" RgnStatus rgnVectorEvaluate(
    uint32_t operation, RgnVec3 a, RgnVec3 b, double scalar, RgnVectorResult* output) {
    if (!output)
        return rgnInvalid;
    std::memset(output, 0, sizeof(*output));
    const bool binary = operation == rgnVecEqual || operation == rgnVecAdd
                        || operation == rgnVecSubtract || operation == rgnVecDot
                        || operation == rgnVecCross;
    const bool scaled = operation == rgnVecMultiply || operation == rgnVecDivide;
    if (operation > rgnVecCross || (!binary && !zero(b)) || (!scaled && scalar != 0))
        return rgnInvalid;
    const auto v = vector(a), w = vector(b);
    output->hasValue = 1;
    switch (operation) {
        case rgnVecFinite:
            output->value = v.finite();
            break;
        case rgnVecLength:
            output->scalar = v.length();
            break;
        case rgnVecUnit: {
            const auto unit = v.unit();
            output->hasValue = unit.has_value();
            if (unit)
                output->vector = wire(*unit);
            break;
        }
        case rgnVecEqual:
            output->value = v == w;
            break;
        case rgnVecAdd:
            output->vector = wire(v + w);
            break;
        case rgnVecSubtract:
            output->vector = wire(v - w);
            break;
        case rgnVecMultiply:
            output->vector = wire(v * scalar);
            break;
        case rgnVecDivide:
            output->vector = wire(v / scalar);
            break;
        case rgnVecDot:
            output->scalar = rgn::dot(v, w);
            break;
        case rgnVecCross:
            output->vector = wire(rgn::cross(v, w));
            break;
    }
    return rgnReady;
}
extern "C" RgnStatus rgnBoundsEvaluate(uint32_t operation,
                                       const RgnBounds* first,
                                       const RgnBounds* second,
                                       const RgnTriangle* triangle,
                                       RgnVec3 point,
                                       RgnBoundsResult* output) {
    if (!output)
        return rgnInvalid;
    const bool isTriangle = operation == rgnBoxTriangle;
    const bool binary = operation == rgnBoxOverlaps || operation == rgnBoxMerged;
    if (operation > rgnBoxMerged || (isTriangle ? first || !triangle : !first || triangle)
        || (binary ? !second : second != nullptr)
        || (operation != rgnBoxClassify && !zero(point))) {
        std::memset(output, 0, sizeof(*output));
        return rgnInvalid;
    }
    // Copy active values before resetting output, including valid aliasing calls.
    const auto a = first ? *first : RgnBounds{};
    const auto b = second ? *second : RgnBounds{};
    const auto t = triangle ? *triangle : RgnTriangle{};
    std::memset(output, 0, sizeof(*output));
    if (isTriangle) {
        publish(*output, rgn::Aabb::fromTriangle({vector(t.a), vector(t.b), vector(t.c)}));
        return rgnReady;
    }
    const auto box = rgn::Aabb::fromCorners(vector(a.minimum), vector(a.maximum));
    if (operation == rgnBoxCorners) {
        publish(*output, box);
        return rgnReady;
    }
    if (!box)
        return rgnInvalid;
    const auto other =
        binary ? rgn::Aabb::fromCorners(vector(b.minimum), vector(b.maximum)) : std::nullopt;
    if (binary && !other)
        return rgnInvalid;
    output->hasValue = 1;
    switch (operation) {
        case rgnBoxCenter:
            output->point = wire(box->center());
            break;
        case rgnBoxClassify:
            switch (box->classify(vector(point))) {
                case rgn::PointRelation::inside:
                    output->value = rgnPointInside;
                    break;
                case rgn::PointRelation::outside:
                    output->value = rgnPointOutside;
                    break;
                case rgn::PointRelation::invalid:
                    output->value = rgnPointInvalid;
                    break;
            }
            break;
        case rgnBoxOverlaps:
            output->value = box->overlaps(*other);
            break;
        case rgnBoxMerged:
            publish(*output, box->merged(*other));
            break;
    }
    return rgnReady;
}
extern "C" RgnStatus rgnGroundFrameApply(
    RgnVec3 origin, uint32_t up, RgnVec3 point, uint32_t inverse, RgnVectorResult* output) {
    if (!output)
        return rgnInvalid;
    std::memset(output, 0, sizeof(*output));
    const auto axis = groundUpAxis(up);
    if (!axis || inverse > 1)
        return rgnInvalid;
    const rgn::GroundFrame frame{vector(origin), *axis};
    const auto value = inverse ? frame.toLocal(vector(point)) : frame.toWorld(vector(point));
    output->hasValue = value.has_value();
    if (value)
        output->vector = wire(*value);
    return rgnReady;
}
extern "C" RgnStatus rgnGroundSettingsValid(const RgnGroundMeshSettings* input, uint32_t* output) {
    if (!output)
        return rgnInvalid;
    const auto captured = input ? *input : RgnGroundMeshSettings{};
    *output = 0;
    if (!input)
        return rgnInvalid;
    *output = groundSettings(captured).valid();
    return rgnReady;
}
extern "C" RgnStatus rgnPlanarSettingsValid(const RgnPlanarControlInput* input, uint32_t* output) {
    if (!output)
        return rgnInvalid;
    const auto v = input ? *input : RgnPlanarControlInput{};
    *output = 0;
    if (!input || v.diagonal > 1 || v.reserved || !zero(v.desired) || !zero(v.viewForward))
        return rgnInvalid;
    *output =
        rgn::PlanarControlSettings{
            vector(v.up), v.minimumPlanarFraction, v.tieTolerance, v.diagonal != 0}
            .valid();
    return rgnReady;
}
extern "C" RgnStatus rgnPlanarFrameDirection(
    RgnVec3 forward, RgnVec3 right, int32_t longitudinal, int32_t lateral, RgnVec3* output) {
    if (!output)
        return rgnInvalid;
    *output = wire(
        rgn::PlanarControlFrame{vector(forward), vector(right)}.direction({longitudinal, lateral}));
    return rgnReady;
}
