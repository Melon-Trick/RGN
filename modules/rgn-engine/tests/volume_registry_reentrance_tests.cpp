#include <rgn/engine/world/volume_registry.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>

using namespace rgn;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
std::shared_ptr<Volume> emptyVolume(float offset = 0) {
    auto built = Volume::empty({{offset, 0, 0}, {offset + 2, 2, 2}}, {1, 0, 64});
    require(static_cast<bool>(built), "volume fixture builds");
    return std::move(built.volume);
}
struct ReleaseProbe {
    VolumeRegistry& registry;
    std::size_t expectedSize{};
    std::size_t calls{};
    bool correct{true};
    void released() noexcept {
        try {
            const auto generation = registry.generation();
            correct = correct && registry.volumeIds().size() == expectedSize;
            auto sentinel = emptyVolume(100);
            const auto id = sentinel->id();
            correct = correct && registry.registerVolume(sentinel);
            correct = correct && registry.volume(id) == sentinel;
            correct = correct && registry.unregisterVolume(id);
            correct = correct && registry.generation() == generation + 2;
            ++calls;
        } catch (...) {
            correct = false;
        }
    }
    std::shared_ptr<Volume> volume(float offset = 0) {
        auto retained = emptyVolume(offset);
        auto* pointer = retained.get();
        return {pointer, [this, retained = std::move(retained)](Volume*) mutable {
                    released();
                    retained.reset();
                }};
    }
};
void run(std::string_view operation) {
    VolumeRegistry registry;
    ReleaseProbe probe{registry};
    auto first = probe.volume();
    const auto id = first->id();
    require(registry.registerVolume(first), "register host owner");
    first.reset();
    if (operation == "remove") {
        require(registry.unregisterVolume(id), "remove host owner");
    } else if (operation == "clear") {
        require(registry.registerVolume(probe.volume(10)), "register second host owner");
        registry.clear();
    } else if (operation == "publish") {
        const std::array replacements{emptyVolume(20)};
        probe.expectedSize = 1;
        require(registry.publishWorld(replacements, {}), "publish replacement world");
    } else if (operation == "retained") {
        auto retained = registry.volume(id);
        require(registry.unregisterVolume(id), "remove externally retained owner");
        require(probe.calls == 0, "retained owner delays final release");
        retained.reset();
    } else if (operation == "refused") {
        const std::array invalid{id, VolumeId{0}};
        const auto generation = registry.generation();
        require(!registry.unregisterVolumes(invalid), "mixed invalid removal refused atomically");
        require(probe.calls == 0 && registry.generation() == generation && registry.volume(id),
                "refusal preserves ownership and generation");
        require(registry.unregisterVolume(id), "valid cleanup after refused removal");
    } else {
        throw std::runtime_error("expected remove, clear, publish, retained or refused");
    }
    require(probe.calls == (operation == "clear" ? 2U : 1U) && probe.correct,
            "host release reenters reads and writes after atomic publication");
    std::cout << operation << " reentrant volume ownership passed\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one process per bounded reentrance case");
        run(argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
