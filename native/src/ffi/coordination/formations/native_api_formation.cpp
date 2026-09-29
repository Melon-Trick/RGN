#include <beyond_the_stars/ffi/coordination/formations/native_api_formation_shared.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string_view>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

struct BtsNavigationFormation {
    explicit BtsNavigationFormation(const NavigationFormationSettings& settings)
        : value(settings), maximumSlots(settings.maximumSlots),
          maximumCosts(settings.maximumAgents * settings.maximumSlots) {}
    NavigationFormation value;
    // Transport admission precedes copying C arrays into typed native values.
    const std::size_t maximumSlots, maximumCosts;
};

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_formation_layout(const BtsFormationSettings* settings,
                                const BtsPluginTransform* frame,
                                uint64_t count,
                                float radius,
                                BtsFormationLayoutInfo* output,
                                BtsFormationSlot* slots,
                                uint64_t capacity) {
    if (!validFormationSettings(settings) || !frame || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid formation layout input");
    const auto config = formationSettings(*settings);
    if (!config || count > config->maximumAgents || count > config->maximumSlots || count > capacity
        || !validBuffer(slots, count))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid formation layout capacity");
    return protect([&] {
        const auto result = generateFormationLayout(
            static_cast<std::size_t>(count),
            radius,
            {convert(frame->translation), convert(frame->forward), convert(frame->up)},
            *config);
        *output = {sizeof(*output),
                   BTS_NATIVE_STRUCT_VERSION_1,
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
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_create(
    const BtsFormationSettings* settings, BtsNavigationFormation** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null formation output");
    *output = nullptr;
    if (!validFormationSettings(settings))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid formation settings");
    const auto config = formationSettings(*settings);
    if (!config)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid formation limits");
    return protect([&] {
        *output = std::make_unique<BtsNavigationFormation>(*config).release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_formation_destroy(BtsNavigationFormation* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_formation_frame(BtsNavigationFormation* value, const BtsPluginTransform* frame) {
    if (!value || !frame)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null formation frame");
    return value->value.frame(
               {convert(frame->translation), convert(frame->forward), convert(frame->up)})
               ? BTS_NAVIGATION_SUCCESS
               : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "formation frame rejected");
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_add(BtsNavigationFormation* value,
                                                                 const BtsFormationAgent* agent) {
    if (!value || !agent)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null formation agent");
    return protect([&] {
        return value->value.add({agent->id,
                                 convert(agent->position),
                                 agent->radius,
                                 agent->maximum_speed,
                                 agent->previous_slot})
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "formation agent rejected");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_slots(BtsNavigationFormation* value,
                                                                   const BtsFormationSlot* slots,
                                                                   uint64_t count) {
    if (!value || !validBuffer(slots, count) || count > value->maximumSlots)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid formation slot array");
    return protect([&] {
        const auto converted = formationSlots(slots, static_cast<std::size_t>(count));
        return value->value.slots(converted)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "formation slots rejected");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_costs(BtsNavigationFormation* value,
                                                                   const double* costs,
                                                                   uint64_t count) {
    if (!value || !validBuffer(costs, count) || count > value->maximumCosts)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid formation cost array");
    return protect([&] {
        return value->value.costs({costs, static_cast<std::size_t>(count)})
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "formation costs rejected");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_execute(BtsNavigationFormation* value,
                                                                     double timeoutSeconds) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null formation job");
    return protect([&] {
        return value->value.execute(timeoutSeconds)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "formation execution rejected");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_next(BtsNavigationFormation* value) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null formation job");
    return protect([&] {
        return value->value.next()
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "formation ranking unavailable");
    });
}
void BTS_NATIVE_CALL bts_navigation_formation_cancel(BtsNavigationFormation* value) {
    if (value)
        value->value.cancel();
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_formation_info(const BtsNavigationFormation* value, BtsFormationInfo* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid formation info output");
    const auto* result = value->value.result();
    if (!result)
        return fail(BTS_NAVIGATION_NOT_READY, "formation not completed");
    *output = formationInfo(*result);
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_formation_copy_assignments(const BtsNavigationFormation* value,
                                          uint64_t first,
                                          uint64_t count,
                                          BtsFormationAssignment* output) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null formation job");
    const auto* result = value->value.result();
    if (!result)
        return fail(BTS_NAVIGATION_NOT_READY, "formation not completed");
    return protect([&] {
        return copyRange(std::span(result->assignments), first, count, output, formationAssignment);
    });
}
}
