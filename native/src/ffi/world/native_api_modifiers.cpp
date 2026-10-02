#include <rgn/engine/world/navigation_modifier_system.h>
#include <rgn/ffi/engine/world_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_handle.h>    // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnModifierSnapshot {
    std::shared_ptr<const NavigationModifierSnapshot> value;
};
namespace {
std::optional<NavigationModifierVolume> readModifier(const RgnModifierVolume* in) {
    if (!validStructure(in, sizeof(*in)) || in->enabled > 1 || in->reserved)
        return std::nullopt;
    NavigationModifierVolume out{in->id,
                                 {convert(in->bounds.min), convert(in->bounds.max)},
                                 in->cost_multiplier,
                                 in->usage_flags,
                                 in->enabled != 0};
    return out.valid() ? std::optional{out} : std::nullopt;
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifiers_create(uint64_t maximum_history, RgnNavigationModifiers** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null modifier output");
    *output = nullptr;
    if (maximum_history > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid history capacity");
    return protect([&] {
        *output = new RgnNavigationModifiers{
            std::make_shared<NavigationModifierSystem>(static_cast<std::size_t>(maximum_history))};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_modifiers_destroy(RgnNavigationModifiers* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifiers_add(RgnNavigationModifiers* value,
                                                                 const RgnModifierVolume* modifier,
                                                                 uint64_t* output) {
    const auto in = readModifier(modifier);
    if (!value || !in || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid modifier addition");
    return protect([&]() -> RgnNavigationStatus {
        const auto id = value->value->add(*in);
        if (!id)
            return fail(RGN_NAVIGATION_NOT_READY, "modifier identity exhausted");
        *output = *id;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifiers_update(RgnNavigationModifiers* value, const RgnModifierVolume* modifier) {
    const auto in = readModifier(modifier);
    if (!value || !in)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid modifier update");
    return protect([&]() -> RgnNavigationStatus {
        return value->value->update(*in) ? RGN_NAVIGATION_SUCCESS
                                         : fail(RGN_NAVIGATION_NOT_READY, "modifier not found");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifiers_remove(RgnNavigationModifiers* value,
                                                                    uint64_t id) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null modifiers");
    return protect([&]() -> RgnNavigationStatus {
        return value->value->remove(id) ? RGN_NAVIGATION_SUCCESS
                                        : fail(RGN_NAVIGATION_NOT_READY, "modifier not found");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifiers_clear(RgnNavigationModifiers* value) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null modifiers");
    return protect([&] {
        value->value->clear();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifiers_revision(const RgnNavigationModifiers* value, uint64_t* output) {
    if (!value || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid revision output");
    *output = value->value->revision();
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifiers_path_affected(const RgnNavigationModifiers* value,
                                       const RgnNavigationPath* path,
                                       uint64_t since_revision,
                                       uint32_t* output) {
    if (!value || !path || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid path invalidation request");
    return protect([&] {
        *output = value->value->pathAffected(path->value, since_revision) ? 1U : 0U;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifiers_snapshot(
    const RgnNavigationModifiers* value, RgnModifierSnapshot** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null modifier snapshot output");
    *output = nullptr;
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null modifiers");
    return protect([&] {
        *output = new RgnModifierSnapshot{value->value->snapshot()};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_modifier_snapshot_destroy(RgnModifierSnapshot* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifier_snapshot_info(
    const RgnModifierSnapshot* value, RgnModifierSnapshotInfo* output) {
    if (!value || !value->value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid modifier snapshot info");
    output->revision = value->value->revision();
    output->count = value->value->volumes().size();
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifier_snapshot_volume(
    const RgnModifierSnapshot* value, uint64_t index, RgnModifierVolume* output) {
    if (!value || !value->value || !validStructure(output, sizeof(*output))
        || index >= value->value->volumes().size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid modifier index");
    const auto& in = value->value->volumes()[static_cast<std::size_t>(index)];
    *output = RgnModifierVolume RGN_MODIFIER_VOLUME_INIT;
    output->id = in.id;
    output->bounds = {convert(in.bounds.min), convert(in.bounds.max)};
    output->cost_multiplier = in.costMultiplier;
    output->usage_flags = in.usageFlags;
    output->enabled = in.enabled ? 1U : 0U;
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifier_snapshot_sample(
    const RgnModifierSnapshot* value, const RgnVec3* point, uint32_t* usage, float* cost) {
    if (!value || !value->value || !point || !convert(*point).finite() || !usage || !cost)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid modifier sample");
    *usage = value->value->usageAt(convert(*point));
    *cost = value->value->costMultiplierAt(convert(*point));
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifier_snapshot_policy(const RgnModifierSnapshot* value,
                                        const RgnUsagePolicy* policy,
                                        RgnNavigationQueryPolicy** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null modifier policy output");
    *output = nullptr;
    if (!value || !value->value || !validStructure(policy, sizeof(*policy)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid modifier policy");
    const NavigationUsagePolicy usage{policy->allowed, policy->required, policy->blocked};
    if (!usage.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "conflicting usage policy");
    return protect([&] {
        *output = new RgnNavigationQueryPolicy{
            std::make_shared<NavigationModifierQueryFilter>(value->value, usage)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
}
