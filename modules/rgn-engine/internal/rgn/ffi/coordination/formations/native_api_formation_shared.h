#pragma once
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/coordination/navigation_formation.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace rgn::ffi_detail {
inline bool validFormationSettings(const RgnFormationSettings* value) {
    return validStructure(value, offsetof(RgnFormationSettings, maximum_assignments))
           && (value->struct_size == offsetof(RgnFormationSettings, maximum_assignments)
               || value->struct_size >= sizeof(RgnFormationSettings));
}
inline std::optional<NavigationFormationSettings>
formationSettings(const RgnFormationSettings& settings) {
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
        settings.struct_size >= sizeof(RgnFormationSettings)
            ? static_cast<std::size_t>(settings.maximum_assignments)
            : 1};
    if (!config.valid() || config.maximumAgents != settings.maximum_agents
        || config.maximumSlots != settings.maximum_slots
        || config.maximumEvaluations != settings.maximum_evaluations
        || config.columns != settings.columns
        || (settings.struct_size >= sizeof(RgnFormationSettings)
            && config.maximumAssignments != settings.maximum_assignments))
        return std::nullopt;
    return config;
}
inline RgnFormationAssignment formationAssignment(const NavigationFormationAssignment& assignment) {
    return {assignment.agent, assignment.slot, convert(assignment.position), 0, assignment.cost};
}
inline RgnFormationInfo formationInfo(const NavigationFormationResult& result) {
    return {sizeof(RgnFormationInfo),
            RGN_NATIVE_STRUCT_VERSION_1,
            static_cast<uint32_t>(result.status),
            static_cast<uint32_t>(result.shape),
            result.narrowed ? 1U : 0U,
            0,
            result.columns,
            result.evaluations,
            result.assignments.size(),
            result.totalCost};
}
inline std::vector<NavigationFormationSlot> formationSlots(const RgnFormationSlot* slots,
                                                           std::size_t count) {
    std::vector<NavigationFormationSlot> converted;
    converted.reserve(count);
    for (std::size_t i = 0; i < count; ++i)
        converted.push_back({slots[i].id, convert(slots[i].position), slots[i].clearance});
    return converted;
}
} // namespace rgn::ffi_detail
