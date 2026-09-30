#include <beyond_the_stars/engine/session/execution/step_context.h>

#include <utility>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/movement_controller.h"

namespace beyond_the_stars {
NavigationServiceOutput
NavigationService::Implementation::StepContext::finish(MovementCommand command) const {
    auto result = service.output(handle, &target, std::move(command));
    result.driven = driven;
    return result;
}
} // namespace beyond_the_stars
