#include <rgn/engine/session/execution/step_context.h>

#include <utility>

#include "rgn/engine/session/navigation_service.h"
#include "rgn/motion/control/movement_controller.h"

namespace rgn {
NavigationServiceOutput
NavigationService::Implementation::StepContext::finish(MovementCommand command) const {
    auto result = service.output(handle, &target, std::move(command));
    result.driven = driven;
    if (drivenStamp
        && (!result.driven || !result.movement.valid
            || result.state == NavigationServiceState::failed))
        drivenStamp->reset();
    return result;
}
} // namespace rgn
