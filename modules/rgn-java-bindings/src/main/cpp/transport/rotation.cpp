// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "rotation.h"
#include "plan.h"
namespace {
std::optional<rgn::CardinalAxis> axis(uint32_t value) noexcept {
    using rgn::CardinalAxis;
    switch (value) {
        case rgnAxisPositiveX:
            return CardinalAxis::positiveX;
        case rgnAxisNegativeX:
            return CardinalAxis::negativeX;
        case rgnAxisPositiveY:
            return CardinalAxis::positiveY;
        case rgnAxisNegativeY:
            return CardinalAxis::negativeY;
        case rgnAxisPositiveZ:
            return CardinalAxis::positiveZ;
        case rgnAxisNegativeZ:
            return CardinalAxis::negativeZ;
        default:
            return {};
    }
}
}
std::optional<rgn::RigidRotation> rgn_java::decodeRotation(const RgnRotationInput& value) noexcept {
    // Fixed descriptor: O(1) time/stack, no heap, handle, cache or history.
    // Direct quaternion calls rebuild the small native matrix; placements decode
    // once and retain the existing native value. Host/FFM/VM work is separate.
    if (value.kind == rgnRotationCardinal) {
        if (value.scalar != 0 || vector(value.vector) != rgn::Vec3{})
            return {};
        const auto x = axis(value.x), y = axis(value.y), z = axis(value.z);
        if (!x || !y || !z)
            return {};
        const auto rotation = rgn::CardinalRotation::fromAxes(*x, *y, *z);
        return rotation ? std::optional{rgn::RigidRotation{*rotation}} : std::nullopt;
    }
    if (value.kind == rgnRotationQuaternion && !value.x && !value.y && !value.z)
        return rgn::RigidRotation::fromQuaternion(value.scalar, vector(value.vector));
    return {};
}
extern "C" RgnStatus rgnRotationInspect(const RgnRotationInput* input, uint32_t* cardinal) {
    if (!cardinal)
        return rgnInvalid;
    *cardinal = 0;
    if (!input)
        return rgnInvalid;
    const auto rotation = rgn_java::decodeRotation(*input);
    if (!rotation)
        return rgnInvalid;
    *cardinal = rotation->isCardinal() ? 1 : 0;
    return rgnReady;
}
extern "C" RgnStatus
rgnRotationApply(const RgnRotationInput* input, RgnVec3 point, uint32_t inverse, RgnVec3* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (!input || inverse > 1 || !rgn_java::vector(point).finite())
        return rgnInvalid;
    const auto rotation = rgn_java::decodeRotation(*input);
    if (!rotation)
        return rgnInvalid;
    const auto result = inverse ? rotation->unrotate(rgn_java::vector(point))
                                : rotation->rotate(rgn_java::vector(point));
    if (!result.finite())
        return rgnNumericRange;
    *output = rgn_java::wire(result);
    return rgnReady;
}
