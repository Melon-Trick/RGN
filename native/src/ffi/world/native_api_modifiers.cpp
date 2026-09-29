#include <beyond_the_stars/engine/world/navigation_modifier_system.h>
#include <beyond_the_stars/ffi/engine/world_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsModifierSnapshot {
    std::shared_ptr<const NavigationModifierSnapshot> value;
};
namespace {
std::optional<NavigationModifierVolume> readModifier(const BtsModifierVolume* in) {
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
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifiers_create(uint64_t maximum_history, BtsNavigationModifiers** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null modifier output");
    *output = nullptr;
    if (maximum_history > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid history capacity");
    return protect([&] {
        *output = new BtsNavigationModifiers{
            std::make_shared<NavigationModifierSystem>(static_cast<std::size_t>(maximum_history))};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_modifiers_destroy(BtsNavigationModifiers* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifiers_add(BtsNavigationModifiers* value,
                                                                 const BtsModifierVolume* modifier,
                                                                 uint64_t* output) {
    const auto in = readModifier(modifier);
    if (!value || !in || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid modifier addition");
    return protect([&]() -> BtsNavigationStatus {
        const auto id = value->value->add(*in);
        if (!id)
            return fail(BTS_NAVIGATION_NOT_READY, "modifier identity exhausted");
        *output = *id;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifiers_update(BtsNavigationModifiers* value, const BtsModifierVolume* modifier) {
    const auto in = readModifier(modifier);
    if (!value || !in)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid modifier update");
    return protect([&]() -> BtsNavigationStatus {
        return value->value->update(*in) ? BTS_NAVIGATION_SUCCESS
                                         : fail(BTS_NAVIGATION_NOT_READY, "modifier not found");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifiers_remove(BtsNavigationModifiers* value,
                                                                    uint64_t id) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null modifiers");
    return protect([&]() -> BtsNavigationStatus {
        return value->value->remove(id) ? BTS_NAVIGATION_SUCCESS
                                        : fail(BTS_NAVIGATION_NOT_READY, "modifier not found");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifiers_clear(BtsNavigationModifiers* value) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null modifiers");
    return protect([&] {
        value->value->clear();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifiers_revision(const BtsNavigationModifiers* value, uint64_t* output) {
    if (!value || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid revision output");
    *output = value->value->revision();
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifiers_path_affected(const BtsNavigationModifiers* value,
                                       const BtsNavigationPath* path,
                                       uint64_t since_revision,
                                       uint32_t* output) {
    if (!value || !path || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path invalidation request");
    return protect([&] {
        *output = value->value->pathAffected(path->value, since_revision) ? 1U : 0U;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifiers_snapshot(
    const BtsNavigationModifiers* value, BtsModifierSnapshot** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null modifier snapshot output");
    *output = nullptr;
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null modifiers");
    return protect([&] {
        *output = new BtsModifierSnapshot{value->value->snapshot()};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_modifier_snapshot_destroy(BtsModifierSnapshot* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifier_snapshot_info(
    const BtsModifierSnapshot* value, BtsModifierSnapshotInfo* output) {
    if (!value || !value->value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid modifier snapshot info");
    output->revision = value->value->revision();
    output->count = value->value->volumes().size();
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifier_snapshot_volume(
    const BtsModifierSnapshot* value, uint64_t index, BtsModifierVolume* output) {
    if (!value || !value->value || !validStructure(output, sizeof(*output))
        || index >= value->value->volumes().size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid modifier index");
    const auto& in = value->value->volumes()[static_cast<std::size_t>(index)];
    *output = BtsModifierVolume BTS_MODIFIER_VOLUME_INIT;
    output->id = in.id;
    output->bounds = {convert(in.bounds.min), convert(in.bounds.max)};
    output->cost_multiplier = in.costMultiplier;
    output->usage_flags = in.usageFlags;
    output->enabled = in.enabled ? 1U : 0U;
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifier_snapshot_sample(
    const BtsModifierSnapshot* value, const BtsVec3* point, uint32_t* usage, float* cost) {
    if (!value || !value->value || !point || !convert(*point).finite() || !usage || !cost)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid modifier sample");
    *usage = value->value->usageAt(convert(*point));
    *cost = value->value->costMultiplierAt(convert(*point));
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifier_snapshot_policy(const BtsModifierSnapshot* value,
                                        const BtsUsagePolicy* policy,
                                        BtsNavigationQueryPolicy** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null modifier policy output");
    *output = nullptr;
    if (!value || !value->value || !validStructure(policy, sizeof(*policy)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid modifier policy");
    const NavigationUsagePolicy usage{policy->allowed, policy->required, policy->blocked};
    if (!usage.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "conflicting usage policy");
    return protect([&] {
        *output = new BtsNavigationQueryPolicy{
            std::make_shared<NavigationModifierQueryFilter>(value->value, usage)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
}
