#pragma once
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
namespace beyond_the_stars::moving_formation_detail {
// A positive C2 density, integrated analytically. Only the progress coordinate changes.
// Work and the immutable density span are borrowed for the lifetime of this attempt.
class LocalMetric {
    Work& work_;
    std::span<const double> density_;
    SharedBudgetVector<double> prefix_;
    static double primitive(double t) {
        return t * t * t * t * (2.5 + t * (-3 + t));
    }

public:
    LocalMetric(Work& work, std::span<const double> density)
        : work_(work), density_(density), prefix_(work.storage<double>(density.size())) {
        if (density.size() < 2)
            work_.fail(PathStatus::invalidRequest, Reason::invalidInput);
        for (std::size_t i = 1; i < density.size(); ++i) {
            work_.check();
            if (!std::isfinite(density[i - 1]) || density[i - 1] < 1 || !std::isfinite(density[i])
                || density[i] < 1)
                work_.fail(PathStatus::noPath, Reason::dynamics);
            prefix_[i] = prefix_[i - 1] + .5 * (density[i - 1] + density[i]);
            if (!std::isfinite(prefix_[i]) || prefix_[i] <= prefix_[i - 1])
                work_.fail(PathStatus::noPath, Reason::dynamics);
        }
    }
    float length(float original) const {
        if (!std::isfinite(original) || original <= 0)
            work_.fail(PathStatus::noPath, Reason::dynamics);
        const double value = double(original) * prefix_.back() / double(density_.size() - 1);
        if (!std::isfinite(value) || value > double(std::numeric_limits<float>::max()))
            work_.fail(PathStatus::noPath, Reason::dynamics);
        return static_cast<float>(value);
    }
    float frameParameter(std::size_t i) const {
        if (i >= prefix_.size())
            work_.fail(PathStatus::invalidRequest, Reason::invalidInput);
        return static_cast<float>(prefix_[i] / prefix_.back());
    }
    float phase(float parameter) const {
        work_.check(); // Every inverse has a fixed 40-iteration numerical bound.
        if (!std::isfinite(parameter) || parameter < 0 || parameter > 1)
            work_.fail(PathStatus::invalidRequest, Reason::invalidInput);
        if (parameter <= 0)
            return 0;
        if (parameter >= 1)
            return 1;
        const double target = double(parameter) * prefix_.back();
        const auto next = std::upper_bound(prefix_.begin(), prefix_.end(), target);
        const auto span =
            std::min(static_cast<std::size_t>(next - prefix_.begin() - 1), density_.size() - 2);
        const double local = target - prefix_[span], a = density_[span], b = density_[span + 1];
        double lo = 0, hi = 1;
        for (int i = 0; i < 40; ++i) {
            const double mid = (lo + hi) * .5;
            const double value = a * mid + (b - a) * primitive(mid);
            if (value < local)
                lo = mid;
            else
                hi = mid;
        }
        return static_cast<float>((double(span) + (lo + hi) * .5) / double(density_.size() - 1));
    }
};
} // namespace beyond_the_stars::moving_formation_detail
