// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/geometry.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace rgn {
enum class CardinalAxis : std::uint8_t {
    positiveX,
    negativeX,
    positiveY,
    negativeY,
    positiveZ,
    negativeZ
};

// One of the 24 direct signed permutations. Each named axis gives the parent
// direction of the corresponding positive local axis. No scaling or origin.
class CardinalRotation {
public:
    constexpr CardinalRotation() noexcept = default;

    [[nodiscard]] static constexpr std::optional<CardinalRotation>
    fromAxes(CardinalAxis x, CardinalAxis y, CardinalAxis z) noexcept {
        if (component(x) >= 3 || component(y) >= 3 || component(z) >= 3
            || component(x) == component(y) || component(x) == component(z)
            || component(y) == component(z))
            return std::nullopt;
        const CardinalRotation rotation({x, y, z});
        if (cross(rotation.rotate({1, 0, 0}), rotation.rotate({0, 1, 0}))
            != rotation.rotate({0, 0, 1}))
            return std::nullopt;
        return rotation;
    }

    // Exact component selection and sign change for finite vectors. Fixed
    // three-component work and scratch, with no matrix or allocation.
    [[nodiscard]] constexpr Vec3 rotate(Vec3 vector) const noexcept {
        const std::array input{vector.x, vector.y, vector.z};
        std::array<double, 3> output{};
        for (std::size_t i = 0; i < axes_.size(); ++i)
            output[component(axes_[i])] = oriented(axes_[i], input[i]);
        return {output[0], output[1], output[2]};
    }

    [[nodiscard]] constexpr Vec3 unrotate(Vec3 vector) const noexcept {
        const std::array input{vector.x, vector.y, vector.z};
        return {oriented(axes_[0], input[component(axes_[0])]),
                oriented(axes_[1], input[component(axes_[1])]),
                oriented(axes_[2], input[component(axes_[2])])};
    }

private:
    constexpr explicit CardinalRotation(std::array<CardinalAxis, 3> axes) noexcept : axes_(axes) {}

    // The enum lists positive/negative pairs in coordinate order.
    static constexpr std::size_t component(CardinalAxis axis) noexcept {
        return static_cast<std::uint8_t>(axis) / 2;
    }

    static constexpr double oriented(CardinalAxis axis, double value) noexcept {
        return static_cast<std::uint8_t>(axis) % 2 == 0 ? value : -value;
    }

    std::array<CardinalAxis, 3> axes_{
        CardinalAxis::positiveX, CardinalAxis::positiveY, CardinalAxis::positiveZ};
};
} // namespace rgn
