#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory_tracker.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <ratio>

int main() {
    using namespace beyond_the_stars;
    const auto volume = Volume::empty({{0, 0, 0}, {8, 8, 4}}, {0.5F, 0, 32'768});
    if (!volume)
        return EXIT_FAILURE;
    Path path;
    path.points = {{{1, 1, 1}}, {{6, 1, 1}}};
    constexpr std::size_t cycles = 1'000;
    std::size_t updates{}, retargeted{}, refused{}, current{}, failures{};
    double microseconds{};
    for (std::size_t cycle = 0; cycle < cycles; ++cycle) {
        auto built = NavigationTrajectory::build(path, *volume.volume);
        if (!built)
            return EXIT_FAILURE;
        auto& trajectory = *built.trajectory;
        NavigationTrajectoryTracker tracker;
        const auto observe =
            [&](Vec3 target, NavigationTrajectoryTrackingStatus expected, Vec3 endpoint) {
                const auto started = std::chrono::steady_clock::now();
                const auto status = tracker.update(trajectory, *volume.volume, {1, 1, 1}, target);
                microseconds += std::chrono::duration<double, std::micro>(
                                    std::chrono::steady_clock::now() - started)
                                    .count();
                ++updates;
                retargeted += status == NavigationTrajectoryTrackingStatus::retargeted ? 1U : 0U;
                refused += status == NavigationTrajectoryTrackingStatus::replanRequired ? 1U : 0U;
                current += status == NavigationTrajectoryTrackingStatus::current ? 1U : 0U;
                const auto actualEndpoint = trajectory.sampleNormalized(1);
                failures += status != expected || !actualEndpoint
                                    || distance(actualEndpoint->position, endpoint) > 0.0001F
                                    || !trajectory.validFor(*volume.volume)
                                ? 1U
                                : 0U;
            };
        observe({6, 1, 1}, NavigationTrajectoryTrackingStatus::retargeted, {6, 1, 1});
        for (int attempt = 0; attempt < 3; ++attempt)
            observe({10, 1, 1}, NavigationTrajectoryTrackingStatus::replanRequired, {6, 1, 1});
        observe({6, 1.1F, 1}, NavigationTrajectoryTrackingStatus::current, {6, 1, 1});
        observe({6, 1.2F, 1}, NavigationTrajectoryTrackingStatus::current, {6, 1, 1});
        observe({6, 1.3F, 1}, NavigationTrajectoryTrackingStatus::retargeted, {6, 1.3F, 1});
        observe({6, 1.3F, 1}, NavigationTrajectoryTrackingStatus::current, {6, 1.3F, 1});
        if (trajectory.retarget(*volume.volume, {6, 4, 1})
            != NavigationTrajectoryBuildStatus::success)
            return EXIT_FAILURE;
        observe({6, 1.3F, 1}, NavigationTrajectoryTrackingStatus::retargeted, {6, 1.3F, 1});
        observe({6, 1.3F, 1}, NavigationTrajectoryTrackingStatus::current, {6, 1.3F, 1});
    }
    std::cout << "retarget_updates=" << updates << '\n'
              << "retargeted=" << retargeted << '\n'
              << "replan_required=" << refused << '\n'
              << "current=" << current << '\n'
              << "failures=" << failures << '\n'
              << "mean_update_us=" << microseconds / static_cast<double>(updates) << '\n';
    return failures == 0 && updates == cycles * 10 ? EXIT_SUCCESS : EXIT_FAILURE;
}
