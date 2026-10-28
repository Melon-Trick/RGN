#pragma once

#include <rgn/navigation/configuration/navigation_defaults.h>

#include <cstddef>

namespace rgn_editor {
/// Host policy for existing Studio arcs/rails. Native services own lifecycle and
/// continuous curve sampling; these values neither certify contact nor change a model.
/// Point budgets count stored points including endpoints. Zero remains a valid
/// budget that refuses actions needing storage, never a switch disabling preflight.
struct ActorActionSettings {
    float timeoutSeconds{rgn::configuration::defaults::runtime::studioActions::timeoutSeconds};
    float gravityAcceleration{
        rgn::configuration::defaults::runtime::studioActions::gravityAcceleration};
    float sampleSeconds{rgn::configuration::defaults::runtime::studioActions::sampleSeconds};
    std::size_t maximumActionPoints{
        rgn::configuration::defaults::runtime::studioActions::maximumActionPoints};
    std::size_t maximumPlanPoints{
        rgn::configuration::defaults::runtime::studioActions::maximumPlanPoints};
    float upperEdgeClearance{
        rgn::configuration::defaults::runtime::studioActions::upperEdgeClearance};

    [[nodiscard]] bool valid() const noexcept;
    bool operator==(const ActorActionSettings&) const = default;
};
} // namespace rgn_editor
