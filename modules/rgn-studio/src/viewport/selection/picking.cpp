#include <rgn/world/spatial/spatial_math.h>

#include <cstddef>

#include <rgn_editor/actors/body.h>

#include "commands.h"
#include "rgn_editor/actors/definition.h"
#include "rgn_editor/viewport/selection.h"
namespace rgn_editor::selection {
int pickActor(const SelectionContext& context, Vec3 origin, Vec3 direction, float limit) {
    int selectedActor = -1;
    for (std::size_t i = 0; i < context.document.actors.size(); ++i) {
        const auto& actor = context.document.actors[i];
        if (!actor.enabled)
            continue;
        const auto position = context.host.actorPosition(i);
        const auto hit = rgn::rayBoxIntersection(
            actorBounds(actor.body, position, actor.profile.radius, actor.profile.height),
            origin,
            direction,
            limit);
        if (hit && hit->entryDistance < limit) {
            limit = hit->entryDistance;
            selectedActor = static_cast<int>(i);
        }
    }
    return selectedActor;
}
} // namespace rgn_editor::selection
