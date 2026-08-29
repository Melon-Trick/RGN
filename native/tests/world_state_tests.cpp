#include <beyond_the_stars/navigation/navigation.h>

#include <array>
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
    const auto auxiliary = Volume::empty(
        {{16.0F, 0.0F, 0.0F}, {20.0F, 4.0F, 4.0F}},
        {1.0F, 0.0F, 4'096});
    if (!coarse || !fine || !auxiliary) return EXIT_FAILURE;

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
                  "snapshot ID and spatial indexes must match its world state");

    ok &= require(registry.unregisterVolume(fine.volume->id()) &&
                      registry.generation() == 4 &&
                      registry.volumeAt({3.0F, 3.0F, 3.0F}) == coarse.volume,
                  "removal must publish a complete replacement world state");
    ok &= require(frozen->volumeCount() == 2 &&
                      frozen->volumeAt({3.0F, 3.0F, 3.0F}) == fine.volume->id(),
                  "an older immutable world state must survive later publication");

    const std::array<std::shared_ptr<Volume>, 2> invalidBatch{
        fine.volume, nullptr};
    const std::uint64_t generationBeforeInvalidBatch = registry.generation();
    ok &= require(!registry.registerVolumes(invalidBatch) &&
                      registry.generation() == generationBeforeInvalidBatch &&
                      !registry.volume(fine.volume->id()),
                  "a rejected batch must not publish a partial world state");

    const std::array<std::shared_ptr<Volume>, 2> publishedVolumes{
        fine.volume, auxiliary.volume};
    const std::array<VolumeId, 2> publishedIds{
        fine.volume->id(), auxiliary.volume->id()};
    constexpr int publicationCount = 500;
    std::atomic_bool start{};
    std::atomic_bool failed{};
    std::thread reader([&] {
        while (!start.load(std::memory_order_acquire)) {}
        for (int iteration = 0; iteration < publicationCount * 4; ++iteration) {
            const auto snapshot = registry.captureSnapshot();
            const auto generation = snapshot->generation();
            const std::size_t expected = generation % 2 == 0 ? 1U : 3U;
            if (snapshot->volumeCount() != expected ||
                snapshot->manifest().size() != expected ||
                !snapshot->volume(coarse.volume->id())) {
                failed.store(true, std::memory_order_release);
                return;
            }
            const bool containsFine =
                snapshot->volume(fine.volume->id()).has_value();
            const bool containsAuxiliary =
                snapshot->volume(auxiliary.volume->id()).has_value();
            if (containsFine != (expected == 3U) ||
                containsAuxiliary != containsFine) {
                failed.store(true, std::memory_order_release);
                return;
            }
        }
    });
    start.store(true, std::memory_order_release);
    for (int iteration = 0; iteration < publicationCount; ++iteration) {
        if (!registry.registerVolumes(publishedVolumes) ||
            !registry.unregisterVolumes(publishedIds)) {
            failed.store(true, std::memory_order_release);
            break;
        }
    }
    reader.join();
    ok &= require(!failed.load(std::memory_order_acquire),
                  "readers must never observe a partial multi-volume generation");

    NavigationStreamingSystem streaming({4, 4'096});
    auto streamedChunk = std::make_shared<NavigationChunk>();
    ok &= require(streamedChunk->addVolume(fine.volume) &&
                      streamedChunk->addVolume(auxiliary.volume) &&
                      streaming.registerChunk(
                          {1,
                           {{2.0F, 0.0F, 0.0F}, {20.0F, 6.0F, 6.0F}},
                           [streamedChunk] { return streamedChunk; }, 512}),
                  "a multi-volume streaming fixture must register");
    const auto invoker = streaming.addInvoker(
        {4.0F, 4.0F, 4.0F}, 0.0F, 0.0F);
    ok &= require(invoker && streaming.update() &&
                      streaming.registry().generation() == 2 &&
                      streaming.registry().volumeIds().size() == 2,
                  "loading one chunk must publish all its volumes in one generation");
    ok &= require(streaming.removeInvoker(*invoker) && streaming.update() &&
                      streaming.registry().generation() == 3 &&
                      streaming.registry().volumeIds().empty(),
                  "unloading one chunk must remove all its volumes in one generation");

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
