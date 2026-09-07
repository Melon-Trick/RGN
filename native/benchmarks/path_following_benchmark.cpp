#include <beyond_the_stars/motion/following/navigation_path_follower.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <ratio>

#include "allocation_probe.h"

int main() {
    using namespace beyond_the_stars;
    using namespace allocation_probe;
    constexpr std::size_t pointCount = 10'000;
    constexpr std::size_t preparations = 1'000;
    auto source = std::make_shared<Path>();
    source->points.resize(pointCount);
    for (std::size_t index = 0; index < pointCount; ++index)
        source->points[index].position = {static_cast<float>(index), 0, 0};
    const std::shared_ptr<const Path> path = source;
    source.reset(); // No mutable alias during following.
    NavigationPathFollower follower;
    bool valid = true;
    measuring = true;
    const auto prepareStart = std::chrono::steady_clock::now();
    for (std::size_t iteration = 0; iteration < preparations; ++iteration)
        valid &= follower.setSharedPath(path);
    const auto prepareTime = std::chrono::steady_clock::now() - prepareStart;
    measuring = false;
    std::cout << "points=" << pointCount << '\n'
              << "prepare_iterations=" << preparations << '\n'
              << "prepare_allocations=" << allocations << '\n'
              << "prepare_bytes=" << allocatedBytes << '\n'
              << "prepare_mean_us="
              << std::chrono::duration<double, std::micro>(prepareTime).count()
                     / static_cast<double>(preparations)
              << '\n';
    valid &= &follower.path() == path.get();
    allocations = 0;
    allocatedBytes = 0;
    double checksum{};
    measuring = true;
    const auto followStart = std::chrono::steady_clock::now();
    for (std::size_t index = 0; index < pointCount; ++index) {
        const auto command = follower.follow(path->points[index].position, {}, 0.05F);
        valid &= command.valid && command.reachedPathEnd == (index + 1 == pointCount);
        checksum += static_cast<double>(command.remainingDistance);
    }
    const auto followTime = std::chrono::steady_clock::now() - followStart;
    measuring = false;
    std::cout << "follow_updates=" << pointCount << '\n'
              << "follow_allocations=" << allocations << '\n'
              << "follow_bytes=" << allocatedBytes << '\n'
              << "follow_mean_us="
              << std::chrono::duration<double, std::micro>(followTime).count()
                     / static_cast<double>(pointCount)
              << '\n'
              << "remaining_checksum=" << static_cast<std::size_t>(checksum) << '\n';
    valid &= checksum == static_cast<double>(pointCount * (pointCount - 1)) / 2.0;
    return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}
