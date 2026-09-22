#pragma once
#include <beyond_the_stars/motion/trajectory/smoothing_settings.h>

namespace beyond_the_stars {
class SmoothingSetup final {
public:
    SmoothingSetup& curve(SmoothingCurve value) {
        value_.mode = smoothingMode(value, smoothingOptimizer(value_.mode));
        return *this;
    }
    SmoothingSetup& optimizer(SmoothingOptimizer value) {
        value_.mode = smoothingMode(smoothingCurve(value_.mode), value);
        return *this;
    }
    SmoothingSetup& mode(SmoothingMode value) {
        value_.mode = value;
        return *this;
    }
    SmoothingSetup& maximumKnotOffset(float value) {
        value_.maximumKnotOffset = value;
        return *this;
    }
    SmoothingSetup& preferredClearance(float value) {
        value_.preferredClearance = value;
        return *this;
    }
    SmoothingSetup& curvatureWeight(float value) {
        value_.curvatureWeight = value;
        return *this;
    }
    SmoothingSetup& clearanceWeight(float value) {
        value_.clearanceWeight = value;
        return *this;
    }
    SmoothingSetup& iterations(std::size_t value) {
        value_.iterations = value;
        return *this;
    }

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
} // namespace beyond_the_stars
