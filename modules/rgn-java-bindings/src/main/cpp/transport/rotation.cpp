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
    // Placements decode once and retain the native value. Host work is separate.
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
