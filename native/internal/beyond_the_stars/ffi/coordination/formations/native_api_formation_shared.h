#pragma once
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace beyond_the_stars::ffi_detail {
inline bool validFormationSettings(const BtsFormationSettings* value) {
    return validStructure(value, offsetof(BtsFormationSettings, maximum_assignments))
           && (value->struct_size == offsetof(BtsFormationSettings, maximum_assignments)
               || value->struct_size >= sizeof(BtsFormationSettings));
}
inline std::optional<NavigationFormationSettings>
formationSettings(const BtsFormationSettings& settings) {
    const NavigationFormationSettings config{
        static_cast<std::size_t>(settings.maximum_agents),
        static_cast<std::size_t>(settings.maximum_slots),
        static_cast<std::size_t>(settings.maximum_evaluations),
        static_cast<NavigationFormationShape>(settings.shape),
        static_cast<std::size_t>(settings.columns),
        settings.spacing,
        settings.corridor_width,
        settings.clearance_margin,
        settings.switch_penalty,
        settings.struct_size >= sizeof(BtsFormationSettings)
            ? static_cast<std::size_t>(settings.maximum_assignments)
            : 1};
    if (!config.valid() || config.maximumAgents != settings.maximum_agents
        || config.maximumSlots != settings.maximum_slots
        || config.maximumEvaluations != settings.maximum_evaluations
        || config.columns != settings.columns
        || (settings.struct_size >= sizeof(BtsFormationSettings)
            && config.maximumAssignments != settings.maximum_assignments))
        return std::nullopt;
    return config;
}
inline BtsFormationAssignment formationAssignment(const NavigationFormationAssignment& assignment) {
    return {assignment.agent, assignment.slot, convert(assignment.position), 0, assignment.cost};
}
inline BtsFormationInfo formationInfo(const NavigationFormationResult& result) {
    return {sizeof(BtsFormationInfo),
            BTS_NATIVE_STRUCT_VERSION_1,
            static_cast<uint32_t>(result.status),
            static_cast<uint32_t>(result.shape),
            result.narrowed ? 1U : 0U,
            0,
            result.columns,
            result.evaluations,
            result.assignments.size(),
            result.totalCost};
}
inline std::vector<NavigationFormationSlot> formationSlots(const BtsFormationSlot* slots,
                                                           std::size_t count) {
    std::vector<NavigationFormationSlot> converted;
    converted.reserve(count);
    for (std::size_t i = 0; i < count; ++i)
        converted.push_back({slots[i].id, convert(slots[i].position), slots[i].clearance});
    return converted;
}
} // namespace beyond_the_stars::ffi_detail
