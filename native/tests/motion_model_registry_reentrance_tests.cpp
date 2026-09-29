#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>

#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct ReleaseProbe {
    NavigationMotionModelRegistry& registry;
    std::size_t expectedSize{};
    std::size_t calls{};
    bool correct{true};
    void released() noexcept {
        try {
            const auto sentinel = NavigationMotionModelId::fromValue(999);
            correct = correct && registry.ids().size() == expectedSize;
            correct =
                correct
                && registry.registerModel(sentinel, std::make_shared<GroundVehicleMotionModel>());
            correct = correct && static_cast<bool>(registry.resolve(sentinel));
            correct = correct && registry.unregisterModel(sentinel);
            ++calls;
        } catch (...) {
            correct = false;
        }
    }
    std::shared_ptr<const INavigationMotionModel> model() {
        return {new GroundVehicleMotionModel(), [this](const INavigationMotionModel* value) {
                    released();
                    delete value;
                }};
    }
};
void run(std::string_view operation) {
    NavigationMotionModelRegistry registry;
    ReleaseProbe probe{registry};
    const auto id = NavigationMotionModelId::fromValue(1);
    if (operation == "duplicate") {
        require(registry.registerModel(id, std::make_shared<GroundVehicleMotionModel>()),
                "initial registration");
        probe.expectedSize = 1;
        require(!registry.registerModel(id, probe.model()), "duplicate refused");
        require(probe.calls == 1 && probe.correct,
                "duplicate release can reenter reads and writes");
    } else if (operation == "unregister") {
        require(registry.registerModel(id, probe.model()), "host registration");
        require(registry.unregisterModel(id), "registration removed");
        require(probe.calls == 1 && probe.correct, "unregister release observes committed removal");
    } else if (operation == "clear") {
        require(registry.registerModel(id, probe.model()), "first host registration");
        require(registry.registerModel(NavigationMotionModelId::fromValue(2), probe.model()),
                "second host registration");
        registry.clear();
        require(probe.calls == 2 && probe.correct, "clear release observes the empty registry");
    } else {
        throw std::runtime_error("expected duplicate, unregister or clear");
    }
    std::cout << operation << " reentrant release passed\n";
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
