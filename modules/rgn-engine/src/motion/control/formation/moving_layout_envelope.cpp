#include <rgn/motion/control/formation/moving/modes.h>
#include <rgn/motion/control/formation/moving/work.h>
#include <rgn/motion/control/formation/moving/layout_envelope.h>
#include <rgn/planning/coordination/navigation_formation.h>
#include <rgn/planning/core/navigation_pathing_types.h>
namespace rgn::moving_formation_detail {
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
} // namespace rgn::moving_formation_detail
