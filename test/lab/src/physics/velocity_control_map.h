#pragma once

#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

namespace rgn::test_lab::physics_detail {
// Caller-owned linear map of the seven declared normalized actuators. Zero
// coefficients disable an actuator. No speeds, vehicle semantics or authority.
// Forward requests preserve the original binary32 addition order.
struct VelocityControlMap {
    std::array<Vec3, 7> coefficients;
    [[nodiscard]] bool valid() const noexcept {
        for (const auto value : coefficients)
            if (!value.finite())
                return false;
        return true;
    }
    [[nodiscard]] Vec3 request(const NavigationMotionControl& control) const noexcept {
        Vec3 result;
        for (std::size_t i = 0; i < fields.size(); ++i)
            result += coefficients[i] * (control.*fields[i]);
        return result;
    }
    // Minimum-norm unconstrained inverse A^T(AA^T)^-1 for full row rank only.
    // This is a request proposal, never an exact physical response certificate.
    // Singular/nonfinite/unrepresentable/out-of-box results return no offer;
    // no epsilon, clipping, regularization, hidden weight or default is chosen.
    // For K=3 spatial axes and D=7 actuators: O(K^2*D+K^3) arithmetic,
    // O(K^2+D) stack, no allocation/retained cache. Provider/replay costs excluded.
    [[nodiscard]] std::optional<NavigationMotionControl> controlFor(Vec3 velocity) const {
        if (!valid() || !velocity.finite())
            return std::nullopt;
        std::array<std::array<double, axes.size() + 1>, axes.size()> gram{};
        for (std::size_t i = 0; i < axes.size(); ++i) {
            for (std::size_t j = 0; j < axes.size(); ++j)
                for (const auto coefficient : coefficients)
                    gram[i][j] += double(coefficient.*axes[i]) * double(coefficient.*axes[j]);
            gram[i][axes.size()] = double(velocity.*axes[i]);
        }
        if (!solve(gram))
            return std::nullopt;
        NavigationMotionControl control;
        for (std::size_t i = 0; i < fields.size(); ++i) {
            double value{};
            for (std::size_t j = 0; j < axes.size(); ++j)
                value += double(coefficients[i].*axes[j]) * gram[j][axes.size()];
            control.*fields[i] = float(value);
        }
        return control.valid() ? std::optional<NavigationMotionControl>{control} : std::nullopt;
    }

private:
    // Structural field order of NavigationMotionControl and spatial Vec3.
    static constexpr std::array fields{&NavigationMotionControl::throttle,
                                       &NavigationMotionControl::brake,
                                       &NavigationMotionControl::steering,
                                       &NavigationMotionControl::pitch,
                                       &NavigationMotionControl::yaw,
                                       &NavigationMotionControl::roll,
                                       &NavigationMotionControl::lift};
    static constexpr std::array axes{&Vec3::x, &Vec3::y, &Vec3::z};
    static bool solve(std::array<std::array<double, axes.size() + 1>, axes.size()>& matrix) {
        for (std::size_t pivot = 0; pivot < axes.size(); ++pivot) {
            auto row = pivot;
            for (auto i = pivot + 1; i < axes.size(); ++i)
                if (std::abs(matrix[i][pivot]) > std::abs(matrix[row][pivot]))
                    row = i;
            if (matrix[row][pivot] == 0 || !std::isfinite(matrix[row][pivot]))
                return false;
            std::swap(matrix[pivot], matrix[row]);
            const double divisor = matrix[pivot][pivot];
            for (auto j = pivot; j <= axes.size(); ++j)
                matrix[pivot][j] /= divisor;
            for (std::size_t i = 0; i < axes.size(); ++i) {
                if (i == pivot)
                    continue;
                const double factor = matrix[i][pivot];
                for (auto j = pivot + 1; j <= axes.size(); ++j)
                    matrix[i][j] -= factor * matrix[pivot][j];
                matrix[i][pivot] = 0;
            }
        }
        return true;
    }
};
} // namespace rgn::test_lab::physics_detail
