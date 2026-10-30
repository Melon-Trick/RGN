#include <rgn/ffi/coordination/formations/native_api_formation_shared.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/coordination/navigation_formation.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string_view>

using namespace rgn;
using namespace rgn::ffi_detail;

struct RgnNavigationFormation {
    explicit RgnNavigationFormation(const NavigationFormationSettings& settings)
        : value(settings), maximumSlots(settings.maximumSlots),
          maximumCosts(settings.maximumAgents * settings.maximumSlots) {}
    NavigationFormation value;
    // Transport admission precedes copying C arrays into typed native values.
    const std::size_t maximumSlots, maximumCosts;
};

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_layout(const RgnFormationSettings* settings,
                                const RgnPluginTransform* frame,
                                uint64_t count,
                                float radius,
                                RgnFormationLayoutInfo* output,
                                RgnFormationSlot* slots,
                                uint64_t capacity) {
    if (!validFormationSettings(settings) || !frame || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid formation layout input");
    const auto config = formationSettings(*settings);
    if (!config || count > config->maximumAgents || count > config->maximumSlots || count > capacity
        || !validBuffer(slots, count))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid formation layout capacity");
    return protect([&] {
        const auto result = generateFormationLayout(
            static_cast<std::size_t>(count),
            radius,
            {convert(frame->translation), convert(frame->forward), convert(frame->up)},
            *config);
        *output = {sizeof(*output),
                   RGN_NATIVE_STRUCT_VERSION_1,
                   static_cast<uint32_t>(result.status),
                   static_cast<uint32_t>(result.shape),
                   result.narrowed ? 1U : 0U,
                   0,
                   result.columns,
                   result.evaluations,
                   result.slots.size()};
        for (std::size_t i = 0; i < result.slots.size(); ++i) {
            const auto& slot = result.slots[i];
            slots[i] = {slot.id, convert(slot.position), slot.clearance};
        }
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_formation_create(
    const RgnFormationSettings* settings, RgnNavigationFormation** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null formation output");
    *output = nullptr;
    if (!validFormationSettings(settings))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid formation settings");
    const auto config = formationSettings(*settings);
    if (!config)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid formation limits");
    return protect([&] {
        *output = std::make_unique<RgnNavigationFormation>(*config).release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_formation_destroy(RgnNavigationFormation* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_frame(RgnNavigationFormation* value, const RgnPluginTransform* frame) {
    if (!value || !frame)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null formation frame");
    return value->value.frame(
               {convert(frame->translation), convert(frame->forward), convert(frame->up)})
               ? RGN_NAVIGATION_SUCCESS
               : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "formation frame rejected");
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_formation_add(RgnNavigationFormation* value,
                                                                 const RgnFormationAgent* agent) {
    if (!value || !agent)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null formation agent");
    return protect([&] {
        return value->value.add({agent->id,
                                 convert(agent->position),
                                 agent->radius,
                                 agent->maximum_speed,
                                 agent->previous_slot})
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "formation agent rejected");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_formation_slots(RgnNavigationFormation* value,
                                                                   const RgnFormationSlot* slots,
                                                                   uint64_t count) {
    if (!value || !validBuffer(slots, count) || count > value->maximumSlots)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid formation slot array");
    return protect([&] {
        const auto converted = formationSlots(slots, static_cast<std::size_t>(count));
        return value->value.slots(converted)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "formation slots rejected");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_formation_costs(RgnNavigationFormation* value,
                                                                   const double* costs,
                                                                   uint64_t count) {
    if (!value || !validBuffer(costs, count) || count > value->maximumCosts)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid formation cost array");
    return protect([&] {
        return value->value.costs({costs, static_cast<std::size_t>(count)})
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "formation costs rejected");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_formation_execute(RgnNavigationFormation* value,
                                                                     double timeoutSeconds) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null formation job");
    return protect([&] {
        return value->value.execute(timeoutSeconds)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "formation execution rejected");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_formation_next(RgnNavigationFormation* value) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null formation job");
    return protect([&] {
        return value->value.next()
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "formation ranking unavailable");
    });
}
void RGN_NATIVE_CALL rgn_navigation_formation_cancel(RgnNavigationFormation* value) {
    if (value)
        value->value.cancel();
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_info(const RgnNavigationFormation* value, RgnFormationInfo* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid formation info output");
    const auto* result = value->value.result();
    if (!result)
        return fail(RGN_NAVIGATION_NOT_READY, "formation not completed");
    *output = formationInfo(*result);
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_copy_assignments(const RgnNavigationFormation* value,
                                          uint64_t first,
                                          uint64_t count,
                                          RgnFormationAssignment* output) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null formation job");
    const auto* result = value->value.result();
    if (!result)
        return fail(RGN_NAVIGATION_NOT_READY, "formation not completed");
    return protect([&] {
        return copyRange(std::span(result->assignments), first, count, output, formationAssignment);
    });
}
}
