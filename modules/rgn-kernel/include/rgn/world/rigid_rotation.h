// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/cardinal_rotation.h>
#include <array>
#include <optional>
#include <variant>

namespace rgn {
// Proper rotation between local and parent axes. Cardinal inputs keep their
// exact component transport. Other inputs cache the rows of a rotation matrix.
class RigidRotation {
public:
    constexpr RigidRotation() noexcept = default;
    constexpr RigidRotation(CardinalRotation rotation) noexcept : rotation_(rotation) {}

    // Finite nonzero quaternion, scalar first. Its scale does not encode a
    // geometric scale. A positive rotation about Y maps +X toward -Z.
    [[nodiscard]] static std::optional<RigidRotation> fromQuaternion(double scalar,
                                                                     Vec3 vector) noexcept;

    [[nodiscard]] constexpr bool isCardinal() const noexcept {
        return std::holds_alternative<CardinalRotation>(rotation_);
    }
    [[nodiscard]] Vec3 rotate(Vec3 vector) const noexcept;
    [[nodiscard]] Vec3 unrotate(Vec3 vector) const noexcept;

private:
    using Matrix = std::array<Vec3, 3>;
    explicit RigidRotation(Matrix rows) noexcept : rotation_(rows) {}
    std::variant<CardinalRotation, Matrix> rotation_;
};
}
