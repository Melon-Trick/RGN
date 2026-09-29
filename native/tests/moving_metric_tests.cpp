#include <beyond_the_stars/motion/control/moving_formation_metric.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
using namespace beyond_the_stars;
using namespace beyond_the_stars::moving_formation_detail;
namespace {
void require(bool ok, const char* why) {
    if (!ok)
        throw std::runtime_error(why);
}
template <class F>
void refused(F&& fn) {
    bool failed = false;
    try {
        fn();
    } catch (const query_detail::QueryFailure&) {
        failed = true;
    }
    require(failed, "invalid metric request explicitly refused");
}
void contracts() {
    NavigationMovingFormationSettings settings;
    settings.maximumChecks = 1000000;
    auto budget = std::make_shared<RetainedMemoryBudget>(4096);
    QueryControl control;
    control.memoryBudget = budget;
    Work work{settings,
              control,
              {},
              NavigationMovingFormationResult{budget.get()},
              SharedBudgetVector<TrajectoryConstraintStamp>{
                  SharedBudgetAllocator<TrajectoryConstraintStamp>{budget.get()}}};
    const std::array uniform{1., 1., 1., 1.};
    {
        LocalMetric metric(work, uniform);
        require(metric.length(3) == 3, "identity metric preserves length");
        for (int i = 0; i <= 10000; ++i) {
            const float phase = static_cast<float>(i) / 10000.F;
            require(metric.phase(phase) == phase,
                    "uniform metric reproduces original parameter exactly");
        }
        require(budget->used() == uniform.size() * sizeof(double), "prefix allocation is charged");
    }
    require(budget->used() == 0, "metric prefix releases budget");
    const std::array varied{1., 9., 9., 1.};
    {
        LocalMetric metric(work, varied);
        require(metric.length(3) == 19, "positive density integral gives progress length");
        float previous = -1;
        for (int i = 0; i <= 100000; ++i) {
            const float phase = metric.phase(static_cast<float>(i) / 100000.F);
            require(phase >= previous && phase >= 0 && phase <= 1, "bounded inverse is monotone");
            previous = phase;
        }
        require(metric.phase(0) == 0 && metric.phase(1) == 1, "exact endpoints retained");
        for (std::size_t k = 0; k < varied.size(); ++k)
            require(std::abs(metric.phase(metric.frameParameter(k)) - static_cast<float>(k) / 3.F)
                        < 2e-7F,
                    "same geometric knot reached after reparameterization");
        for (std::size_t k = 1; k + 1 < varied.size(); ++k) {
            const float t = metric.frameParameter(k), h = .001F;
            const double p = double(metric.phase(t));
            const double left = (p - double(metric.phase(t - h))) / double(h);
            const double right = (double(metric.phase(t + h)) - p) / double(h);
            require(std::abs(left - right) < .0003, "inverse derivative continuous at knots");
            const float h2 = .01F;
            const double second =
                (double(metric.phase(t + h2)) - 2 * p + double(metric.phase(t - h2)))
                / double(h2 * h2);
            require(std::abs(second) < .03,
                    "inverse second derivative vanishes continuously at knots");
        }
        refused([&] { static_cast<void>(metric.phase(std::numeric_limits<float>::quiet_NaN())); });
        refused([&] { static_cast<void>(metric.phase(-1)); });
        refused([&] { static_cast<void>(metric.length(0)); });
        refused([&] { static_cast<void>(metric.length(-1)); });
        refused([&] { static_cast<void>(metric.phase(2)); });
        refused([&] { static_cast<void>(metric.frameParameter(varied.size())); });
    }
    refused([&] { LocalMetric metric(work, {}); });
    const std::array shortDensity{1.};
    refused([&] { LocalMetric metric(work, shortDensity); });
    const std::array negative{1., -1.};
    refused([&] { LocalMetric metric(work, negative); });
    const std::array nonfinite{1., std::numeric_limits<double>::infinity()};
    refused([&] { LocalMetric metric(work, nonfinite); });
    const std::array huge{1e300, 1e300};
    refused([&] {
        LocalMetric metric(work, huge);
        static_cast<void>(metric.length(3));
    });
    require(budget->used() == 0, "all refused constructions release storage");
    std::cout << "metric identity, monotonic inverse, endpoints, knots, invalid input and ledger "
                 "PASS checks="
              << work.result.checks << '\n';
}
} // namespace
int main() {
    try {
        contracts();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
