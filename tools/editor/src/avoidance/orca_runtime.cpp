#include <memory>

#include <rgn_editor/avoidance/runtime.h>

#include "rgn/motion/avoidance/avoidance_settings.h"
#include "rgn/motion/avoidance/local_avoidance.h"
#include "rgn/world/volume/volume.h"

namespace rgn_editor {
namespace {
class OrcaRuntime final : public IAvoidanceRuntime {
public:
    explicit OrcaRuntime(const rgn::AvoidanceSettings& settings) : solver_(settings) {}
    [[nodiscard]] rgn::ILocalAvoidance& solver() noexcept override {
        return solver_;
    }
    [[nodiscard]] bool step(const rgn::Volume* volume) override {
        return volume ? solver_.step(*volume) : solver_.step();
    }

private:
    rgn::LocalAvoidanceSystem solver_;
};
} // namespace
std::unique_ptr<IAvoidanceRuntime> createOrcaRuntime(const rgn::AvoidanceSettings& settings) {
    return std::make_unique<OrcaRuntime>(settings);
}
} // namespace rgn_editor
