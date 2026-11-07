// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/rigid_rotation.h>
#include <algorithm>
#include <cmath>

namespace rgn {
namespace {
double product(Vec3 row, Vec3 vector) noexcept {
    return std::fma(row.x, vector.x, std::fma(row.y, vector.y, row.z * vector.z));
}
}

std::optional<RigidRotation> RigidRotation::fromQuaternion(double scalar, Vec3 vector) noexcept {
    if (!std::isfinite(scalar) || !vector.finite())
        return {};
    const auto scale =
        std::max({std::abs(scalar), std::abs(vector.x), std::abs(vector.y), std::abs(vector.z)});
    if (scale == 0)
        return {};
    // Scale first so the squared norm stays in [1,4], even at the ends
    // of binary64 range. O(1) construction and storage, no inverse at use time.
    const auto w = scalar / scale, x = vector.x / scale, y = vector.y / scale, z = vector.z / scale;
    const auto factor = 2 / std::fma(w, w, std::fma(x, x, std::fma(y, y, z * z)));
    const auto xx = factor * x * x, yy = factor * y * y, zz = factor * z * z;
    const auto xy = factor * x * y, xz = factor * x * z, yz = factor * y * z;
    const auto wx = factor * w * x, wy = factor * w * y, wz = factor * w * z;
    return RigidRotation(Matrix{Vec3{1 - (yy + zz), xy - wz, xz + wy},
                                Vec3{xy + wz, 1 - (xx + zz), yz - wx},
                                Vec3{xz - wy, yz + wx, 1 - (xx + yy)}});
}

Vec3 RigidRotation::rotate(Vec3 vector) const noexcept {
    if (const auto* cardinal = std::get_if<CardinalRotation>(&rotation_))
        return cardinal->rotate(vector);
    const auto& [x, y, z] = std::get<Matrix>(rotation_);
    // Three dot products in O(1) time and scratch. The cached matrix is
    // shared by every transformed state of a source view, with no heap.
    return {product(x, vector), product(y, vector), product(z, vector)};
}

Vec3 RigidRotation::unrotate(Vec3 vector) const noexcept {
    if (const auto* cardinal = std::get_if<CardinalRotation>(&rotation_))
        return cardinal->unrotate(vector);
    const auto& [x, y, z] = std::get<Matrix>(rotation_);
    return {product({x.x, y.x, z.x}, vector),
            product({x.y, y.y, z.y}, vector),
            product({x.z, y.z, z.z}, vector)};
}
}
