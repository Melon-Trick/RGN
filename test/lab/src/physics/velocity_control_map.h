#pragma once

#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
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

    // Explicit speed-bounded preference, not an actual-response certificate.
    // A binary32 direction multiplied by a binary32 speed can have a double
    // norm above that declared speed. Keep the original offer when within the
    // caller's finite bound; otherwise select the greatest binary32 scale in
    // [0,1] whose rounded vector satisfies the SAME double-hypot comparison.
    // Positive IEEE float encodings are ordered. Monotone component magnitudes
    // make this a finite lattice search, with zero as its mathematical lower
    // endpoint, not an emergency stop or a source/application permission.
    // For D=3 components and U=bit_cast<uint32_t>(1.F)+1 possible scales:
    // O(D log U) arithmetic (at most 30 iterations), O(D) stack, no allocation,
    // callback, model evaluation or retained state. The existing inverse costs
    // remain separate. No epsilon, user-setting override or CPU gain is claimed.
    // A noninvertible/out-of-box/inexact map still refuses; this does not search
    // a different actuator policy. The real integrated response is admitted later.
    [[nodiscard]] std::optional<NavigationMotionControl>
    controlForSpeedPreference(Vec3 velocity, float maximumSpeed) const {
        static_assert(
            std::numeric_limits<float>::is_iec559 && std::numeric_limits<float>::radix == 2
            && std::numeric_limits<float>::digits == 24 && sizeof(float) == sizeof(std::uint32_t));
        if (!velocity.finite() || !std::isfinite(maximumSpeed) || maximumSpeed < 0)
            return std::nullopt;
        const auto magnitude = [](Vec3 value) {
            return std::hypot(double(value.x), double(value.y), double(value.z));
        };
        if (magnitude(velocity) > double(maximumSpeed)) {
            std::uint32_t lower = 0, upper = std::bit_cast<std::uint32_t>(1.F);
            while (lower < upper) {
                const auto middle = lower + (upper - lower + 1) / 2;
                if (magnitude(velocity * std::bit_cast<float>(middle)) <= double(maximumSpeed))
                    lower = middle;
                else
                    upper = middle - 1;
            }
            velocity *= std::bit_cast<float>(lower);
        }
        const auto control = controlFor(velocity);
        if (!control || request(*control) != velocity
            || magnitude(request(*control)) > double(maximumSpeed))
            return std::nullopt;
        return control;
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
