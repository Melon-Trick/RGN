#include <memory>

#include <bts_editor/avoidance/runtime.h>

#include "beyond_the_stars/motion/avoidance/avoidance_settings.h"
#include "beyond_the_stars/motion/avoidance/local_avoidance.h"
#include "beyond_the_stars/world/volume/volume.h"

namespace bts_editor {
namespace {
class OrcaRuntime final : public IAvoidanceRuntime {
public:
    explicit OrcaRuntime(const beyond_the_stars::AvoidanceSettings& settings) : solver_(settings) {}
    [[nodiscard]] beyond_the_stars::ILocalAvoidance& solver() noexcept override {
        return solver_;
    }
    [[nodiscard]] bool step(const beyond_the_stars::Volume* volume) override {
        return volume ? solver_.step(*volume) : solver_.step();
    }

private:
    beyond_the_stars::LocalAvoidanceSystem solver_;
};
} // namespace
std::unique_ptr<IAvoidanceRuntime>
createOrcaRuntime(const beyond_the_stars::AvoidanceSettings& settings) {
    return std::make_unique<OrcaRuntime>(settings);
}
} // namespace bts_editor
