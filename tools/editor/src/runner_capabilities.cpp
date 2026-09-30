#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <vector>

#include <bts_editor/runner.h>

#include "beyond_the_stars/navigation/foundation/navigation_inspection.h"

namespace bts_editor {
beyond_the_stars::QueryCapabilities Runner::queryCapabilities(std::size_t actor) const {
    if (actor >= actors_.size())
        return {};
    if (actors_[actor].groundProvider)
        return actors_[actor].groundProvider->queryCapabilities();
    return navigation_.volume
               ? beyond_the_stars::VolumeNavigationProvider(navigation_.volume).queryCapabilities()
               : beyond_the_stars::QueryCapabilities{};
}
const beyond_the_stars::NavigationInspection& Runner::inspection(int actor) const {
    if (actor >= 0 && static_cast<std::size_t>(actor) < actors_.size()
        && !actors_[static_cast<std::size_t>(actor)].groundProvider)
        return navigation_.volumeInspection;
    if (actor >= 0 && static_cast<std::size_t>(actor) < navigation_.agentGround.size()
        && navigation_.agentGround[static_cast<std::size_t>(actor)])
        return navigation_.agentGround[static_cast<std::size_t>(actor)]->inspection;
    return navigation_.ground ? navigation_.groundInspection : navigation_.volumeInspection;
}
std::vector<const beyond_the_stars::NavigationInspection*> Runner::inspections() const {
    std::vector<const beyond_the_stars::NavigationInspection*> result;
    if (navigation_.ground)
        result.push_back(&navigation_.groundInspection);
    if (navigation_.volume)
        result.push_back(&navigation_.volumeInspection);
    for (const auto& ground : navigation_.agentGround) {
        if (ground && std::ranges::find(result, &ground->inspection) == result.end())
            result.push_back(&ground->inspection);
    }
    return result;
}
const beyond_the_stars::GroundDebugSnapshot& Runner::groundDebug(int actor) const {
    if (actor >= 0 && static_cast<std::size_t>(actor) < actors_.size()
        && !actors_[static_cast<std::size_t>(actor)].groundProvider) {
        static const beyond_the_stars::GroundDebugSnapshot empty;
        return empty;
    }
    if (actor >= 0 && static_cast<std::size_t>(actor) < navigation_.agentGround.size()
        && navigation_.agentGround[static_cast<std::size_t>(actor)])
        return navigation_.agentGround[static_cast<std::size_t>(actor)]->debug;
    return navigation_.debug;
}
} // namespace bts_editor
