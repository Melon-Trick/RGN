#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/providers/volume_navigation_provider.h>
#include <rgn/planning/core/query_capabilities.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <vector>

#include <rgn_editor/runner.h>

#include "rgn/navigation/foundation/navigation_inspection.h"

namespace rgn_editor {
rgn::QueryCapabilities Runner::queryCapabilities(std::size_t actor) const {
    if (actor >= actors_.size())
        return {};
    if (actors_[actor].groundProvider)
        return actors_[actor].groundProvider->queryCapabilities();
    return navigation_.volume
               ? rgn::VolumeNavigationProvider(navigation_.volume).queryCapabilities()
               : rgn::QueryCapabilities{};
}
const rgn::NavigationInspection& Runner::inspection(int actor) const {
    if (actor >= 0 && static_cast<std::size_t>(actor) < actors_.size()
        && !actors_[static_cast<std::size_t>(actor)].groundProvider)
        return navigation_.volumeInspection;
    if (actor >= 0 && static_cast<std::size_t>(actor) < navigation_.agentGround.size()
        && navigation_.agentGround[static_cast<std::size_t>(actor)])
        return navigation_.agentGround[static_cast<std::size_t>(actor)]->inspection;
    return navigation_.ground ? navigation_.groundInspection : navigation_.volumeInspection;
}
std::vector<const rgn::NavigationInspection*> Runner::inspections() const {
    std::vector<const rgn::NavigationInspection*> result;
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
const rgn::GroundDebugSnapshot& Runner::groundDebug(int actor) const {
    if (actor >= 0 && static_cast<std::size_t>(actor) < actors_.size()
        && !actors_[static_cast<std::size_t>(actor)].groundProvider) {
        static const rgn::GroundDebugSnapshot empty;
        return empty;
    }
    if (actor >= 0 && static_cast<std::size_t>(actor) < navigation_.agentGround.size()
        && navigation_.agentGround[static_cast<std::size_t>(actor)])
        return navigation_.agentGround[static_cast<std::size_t>(actor)]->debug;
    return navigation_.debug;
}
} // namespace rgn_editor
