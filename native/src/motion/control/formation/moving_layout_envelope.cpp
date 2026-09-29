#include <beyond_the_stars/motion/control/moving_formation_modes.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/control/moving_layout_envelope.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
namespace beyond_the_stars::moving_formation_detail {
LayoutEnvelope layoutEnvelope(Work& work, float radius) {
    LayoutEnvelope envelope;
    for (const auto& frame : work.result.frames) {
        work.check();
        auto config = work.settings.formation;
        config.corridorWidth =
            widthMode(work.settings.mode)(config.corridorWidth, frame.measuredWidth);
        const auto lease = work.scratch(work.agents.size(), sizeof(NavigationFormationSlot));
        const auto layout =
            generateFormationLayout(work.agents.size(), radius, {}, config, work.execution);
        if (layout.status != PathStatus::success)
            work.fail(layout.status, Reason::terrain);
        for (const auto& slot : layout.slots) {
            work.check();
            envelope.extend(slot.position);
        }
    }
    return envelope;
}
} // namespace beyond_the_stars::moving_formation_detail
