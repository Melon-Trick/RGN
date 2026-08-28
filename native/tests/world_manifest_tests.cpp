#include <BeyondTheStars/Navigation/Navigation.h>

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <thread>
#include <vector>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}
}

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    const auto coarse = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}},
        {2.0F, 0.0F, 4'096});
    const auto fine = Volume::empty(
        {{2.0F, 2.0F, 2.0F}, {6.0F, 6.0F, 6.0F}},
        {1.0F, 0.0F, 4'096});
    if (!coarse || !fine) return EXIT_FAILURE;

    VolumeRegistry registry;
    ok &= require(registry.generation() == 1,
                  "an empty registry must start at generation one");
    ok &= require(registry.registerVolume(coarse.volume) &&
                      registry.generation() == 2,
                  "publishing a volume must advance exactly one generation");
    ok &= require(registry.registerVolume(coarse.volume) &&
                      registry.generation() == 2,
                  "registering the same volume must be idempotent");
    ok &= require(registry.registerVolume(fine.volume) &&
                      registry.generation() == 3,
                  "a second volume must publish one new generation");
    ok &= require(registry.volumeAt({3.0F, 3.0F, 3.0F}) == fine.volume,
                  "the spatial index must select the finest overlapping volume");

    const auto frozen = registry.captureSnapshot();
    ok &= require(frozen && frozen->generation() == registry.generation() &&
                      frozen->volumeCount() == frozen->manifest().size(),
                  "snapshot data and metadata must share one generation");
    ok &= require(frozen->volume(coarse.volume->id()).has_value() &&
                      !frozen->volume(0).has_value() &&
                      frozen->volumeAt({3.0F, 3.0F, 3.0F}) == fine.volume->id(),
                  "snapshot ID and spatial indexes must match its manifest");

    ok &= require(registry.unregisterVolume(fine.volume->id()) &&
                      registry.generation() == 4 &&
                      registry.volumeAt({3.0F, 3.0F, 3.0F}) == coarse.volume,
                  "removal must publish a complete replacement manifest");
    ok &= require(frozen->volumeCount() == 2 &&
                      frozen->volumeAt({3.0F, 3.0F, 3.0F}) == fine.volume->id(),
                  "an older immutable manifest must survive later publication");

    constexpr int publicationCount = 500;
    std::atomic_bool start{};
    std::atomic_bool failed{};
    std::thread reader([&] {
        while (!start.load(std::memory_order_acquire)) {}
        for (int iteration = 0; iteration < publicationCount * 4; ++iteration) {
            const auto snapshot = registry.captureSnapshot();
            const auto generation = snapshot->generation();
            const std::size_t expected = generation % 2 == 0 ? 1U : 2U;
            if (snapshot->volumeCount() != expected ||
                snapshot->manifest().size() != expected ||
                !snapshot->volume(coarse.volume->id())) {
                failed.store(true, std::memory_order_release);
                return;
            }
            const bool containsFine = snapshot->volume(fine.volume->id()).has_value();
            if (containsFine != (expected == 2U)) {
                failed.store(true, std::memory_order_release);
                return;
            }
        }
    });
    start.store(true, std::memory_order_release);
    for (int iteration = 0; iteration < publicationCount; ++iteration) {
        if (!registry.registerVolume(fine.volume) ||
            !registry.unregisterVolume(fine.volume->id())) {
            failed.store(true, std::memory_order_release);
            break;
        }
    }
    reader.join();
    ok &= require(!failed.load(std::memory_order_acquire),
                  "readers must never observe a torn world generation");

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
