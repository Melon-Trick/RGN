#pragma once
#include <rgn/motion/trajectory/smoothing_settings.h>

namespace rgn {
/// Owns a configuration value for the shared smoothing family, without executing it.
/// Curve and optimizer setters preserve the other selection; mode replaces both.
/// Setters do not validate; consumers apply the SmoothingSettings validity contract. Custom strategies
/// retain their immutable callback configuration through shared ownership.
class SmoothingSetup final {
public:
    /// Selects the curve while retaining the currently configured optimizer.
    SmoothingSetup& curve(SmoothingCurve value) {
        value_.mode = smoothingMode(value, smoothingOptimizer(value_.mode));
        return *this;
    }
    /// Selects the optimizer while retaining the currently configured curve.
    SmoothingSetup& optimizer(SmoothingOptimizer value) {
        value_.mode = smoothingMode(smoothingCurve(value_.mode), value);
        return *this;
    }
    /// Replaces the combined built-in curve/optimizer selection.
    SmoothingSetup& mode(SmoothingMode value) {
        value_.mode = value;
        return *this;
    }
    /// Positive maximum knot displacement in world distance units.
    SmoothingSetup& maximumKnotOffset(float value) {
        value_.maximumKnotOffset = value;
        return *this;
    }
    /// Nonnegative soft clearance preference; does not certify collision freedom.
    SmoothingSetup& preferredClearance(float value) {
        value_.preferredClearance = value;
        return *this;
    }
    /// Nonnegative curvature objective weight.
    SmoothingSetup& curvatureWeight(float value) {
        value_.curvatureWeight = value;
        return *this;
    }
    /// Nonnegative clearance objective weight.
    SmoothingSetup& clearanceWeight(float value) {
        value_.clearanceWeight = value;
        return *this;
    }
    /// Sets the bounded optimization iteration count, validated by SmoothingSettings.
    SmoothingSetup& iterations(std::size_t value) {
        value_.iterations = value;
        return *this;
    }

    /// Retains an immutable custom strategy, or clears it when the value is empty.
    SmoothingSetup& strategy(SmoothingStrategy value) {
        value_.strategy =
            value ? std::make_shared<const SmoothingStrategy>(std::move(value)) : nullptr;
        return *this;
    }

private:
    friend class NavigationAgentSetup;
    explicit SmoothingSetup(SmoothingSettings value) : value_(std::move(value)) {}
    SmoothingSettings value_;
};
} // namespace rgn
