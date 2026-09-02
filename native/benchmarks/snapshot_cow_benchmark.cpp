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

    const auto built =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {64.0F, 64.0F, 16.0F}}, {1.0F, 0.0F, 1'000'000});
    if (!built)
        return EXIT_FAILURE;

    std::vector<Int3> occupied;
    occupied.reserve(8'192);
    for (int z = 0; z < 16; z += 2)
        for (int y = 0; y < 64; y += 2)
            for (int x = 0; x < 64; x += 2)
                occupied.push_back({x, y, z});
    built.volume->replaceOccupied(built.volume->volumeBounds(), occupied);

    constexpr std::size_t captureCount = 20'000;
    std::vector<std::shared_ptr<const Volume>> snapshots;
    snapshots.reserve(captureCount);
    const auto captureStart = Clock::now();
    for (std::size_t index = 0; index < captureCount; ++index)
        snapshots.push_back(built.volume->immutableSnapshot());
    const auto captureElapsed = Clock::now() - captureStart;

    const auto revisionBeforeMutation = snapshots.front()->revision();
    const Int3 detachedWrite{1, 1, 1};
    const auto detachStart = Clock::now();
    const bool changed = built.volume->setOccupied(detachedWrite, true);
    const auto detachElapsed = Clock::now() - detachStart;
    if (!changed || snapshots.front()->occupied(detachedWrite)
        || built.volume->revision() <= revisionBeforeMutation)
        return EXIT_FAILURE;

    const Int3 dynamicWrite{2, 1, 1};
    const auto beforeDynamic = built.volume->immutableSnapshot();
    NavigationDynamicOcclusion dynamicOcclusion{built.volume};
    const auto dynamicDetachStart = Clock::now();
    const bool dynamicChanged = dynamicOcclusion.update({dynamicWrite});
    const auto dynamicDetachElapsed = Clock::now() - dynamicDetachStart;
    if (!dynamicChanged || beforeDynamic->occupied(dynamicWrite)
        || !built.volume->occupied(dynamicWrite))
        return EXIT_FAILURE;

    const double captureAverageNs = std::chrono::duration<double, std::nano>(captureElapsed).count()
                                    / static_cast<double>(captureCount);
    const double firstDetachUs = std::chrono::duration<double, std::micro>(detachElapsed).count();
    const double firstDynamicDetachUs =
        std::chrono::duration<double, std::micro>(dynamicDetachElapsed).count();

    std::uint64_t checksum{};
    for (const auto& snapshot : snapshots)
        checksum += snapshot->revision();

    std::cout << "occupied_voxels=" << occupied.size() << '\n'
              << "snapshot_count=" << captureCount << '\n'
              << "snapshot_capture_average_ns=" << captureAverageNs << '\n'
              << "first_detach_and_write_us=" << firstDetachUs << '\n'
              << "first_dynamic_detach_and_write_us=" << firstDynamicDetachUs << '\n'
              << "revision_checksum=" << checksum << '\n';
    return snapshots.size() == captureCount && checksum != 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
