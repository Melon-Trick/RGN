#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <ratio>
#include <vector>

int main() {
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;

    constexpr std::size_t volumeCount = 128;
    std::vector<std::shared_ptr<Volume>> volumes;
    volumes.reserve(volumeCount);
    for (std::size_t index = 0; index < volumeCount; ++index) {
        const float x = static_cast<float>(index) * 4.0F;
        const auto built =
            Volume::empty({{x, 0.0F, 0.0F}, {x + 4.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 1'024});
        if (!built)
            return EXIT_FAILURE;
        volumes.push_back(built.volume);
    }

    VolumeRegistry progressive;
    const auto progressiveStart = Clock::now();
    for (const auto& volume : volumes)
        if (!progressive.registerVolume(volume))
            return EXIT_FAILURE;
    const double progressiveUs =
        std::chrono::duration<double, std::micro>(Clock::now() - progressiveStart).count();

    VolumeRegistry registry;
    const auto batchStart = Clock::now();
    if (!registry.registerVolumes(volumes))
        return EXIT_FAILURE;
    const double batchUs =
        std::chrono::duration<double, std::micro>(Clock::now() - batchStart).count();
    if (registry.generation() != 2 || registry.volumeIds().size() != volumeCount)
        return EXIT_FAILURE;

    constexpr std::size_t lookupCount = 200'000;
    std::uint64_t checksum{};
    const auto lookupStart = Clock::now();
    for (std::size_t iteration = 0; iteration < lookupCount; ++iteration) {
        const std::size_t index = iteration % volumeCount;
        const auto found = registry.volumeAt({static_cast<float>(index) * 4.0F + 2.0F, 2.0F, 2.0F});
        if (!found)
            return EXIT_FAILURE;
        checksum ^= found->id();
    }
    const double lookupNs =
        std::chrono::duration<double, std::nano>(Clock::now() - lookupStart).count()
        / static_cast<double>(lookupCount);

    const auto captureStart = Clock::now();
    const auto snapshot = registry.captureSnapshot();
    const double captureUs =
        std::chrono::duration<double, std::micro>(Clock::now() - captureStart).count();
    if (!snapshot || snapshot->volumeCount() != volumeCount)
        return EXIT_FAILURE;

    std::cout << "volumes=" << volumeCount << '\n'
              << "progressive_publish_total_us=" << progressiveUs << '\n'
              << "progressive_publish_mean_us=" << progressiveUs / volumeCount << '\n'
              << "batch_publish_us=" << batchUs << '\n'
              << "spatial_lookup_mean_ns=" << lookupNs << '\n'
              << "snapshot_capture_us=" << captureUs << '\n'
              << "checksum=" << checksum << '\n';
    return EXIT_SUCCESS;
}
