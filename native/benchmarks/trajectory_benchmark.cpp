#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <ratio>

int main() {
    using namespace beyond_the_stars;
    const auto volume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {64.0F, 64.0F, 8.0F}}, {0.5F, 0.0F, 4'000'000});
    if (!volume)
        return EXIT_FAILURE;

    Path path;
    for (int index = 0; index < 16; ++index) {
        path.points.push_back(
            {{1.0F + static_cast<float>(index) * 4.0F, index % 2 == 0 ? 16.0F : 48.0F, 4.0F}});
    }
    NavigationTrajectorySettings settings;
    settings.agentRadius = 0.4F;
    settings.maximumChordLength = 0.5F;
    settings.maximumCurveDeviation = 0.025F;

    constexpr std::size_t iterationCount = 100;
    std::size_t sampleCount{};
    float checksum{};
    const auto begin = std::chrono::steady_clock::now();
    for (std::size_t iteration = 0; iteration < iterationCount; ++iteration) {
        auto trajectory = NavigationTrajectory::build(path, *volume.volume, settings);
        if (!trajectory)
            return EXIT_FAILURE;
        sampleCount += trajectory.trajectory->sampleCount();
        for (std::size_t sample = 0; sample < 64; ++sample) {
            const auto selected =
                trajectory.trajectory->sampleNormalized(static_cast<float>(sample) / 63.0F);
            if (selected)
                checksum += selected->position.x + selected->curvature;
        }
    }
    const auto elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin);
    std::cout << "iterations=" << iterationCount << '\n'
              << "build_and_sample_ms=" << elapsed.count() << '\n'
              << "mean_samples=" << static_cast<double>(sampleCount) / iterationCount << '\n'
              << "checksum=" << checksum << '\n';
    return sampleCount != 0 && checksum != 0.0F ? EXIT_SUCCESS : EXIT_FAILURE;
}
