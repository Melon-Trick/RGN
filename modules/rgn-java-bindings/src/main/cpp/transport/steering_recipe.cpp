// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "steering_recipe.h"
#include "steering_registry.h"
#include "plan.h"
#include "../motion/steering/builtin_registry.h"
#include <limits>
#include <thread>

struct RgnSteeringRecipe {
    const std::thread::id owner{std::this_thread::get_id()};
    const rgn::SteeringRecipe recipe;
    explicit RgnSteeringRecipe(rgn::SteeringRecipe value) : recipe(std::move(value)) {}
};

namespace rgn_java::steering_wire {
using namespace rgn;
RgnSteeringRecipe* shareRecipe(const SteeringRecipe& value) {
    return new RgnSteeringRecipe(value);
}
RgnStatus borrowRecipe(const RgnSteeringRecipe* handle, const SteeringRecipe*& recipe) noexcept {
    recipe = nullptr;
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle)
        return rgnInvalid;
    if (handle->owner != std::this_thread::get_id())
        return rgnWrongThread;
    recipe = &handle->recipe;
    return rgnReady;
}

RgnStatus copyRecipe(const RgnSteeringRecipe* handle,
                     std::optional<SteeringRecipe>& output) noexcept {
    if (!handle)
        return rgnInvalid;
    if (handle->owner != std::this_thread::get_id())
        return rgnWrongThread;
    output = handle->recipe;
    return rgnReady;
}

RgnStatus copyRecipe(const RgnSteeringRecipe* handle,
                     std::optional<SteeringChoice>& output) noexcept {
    std::optional<SteeringRecipe> recipe;
    const auto status = copyRecipe(handle, recipe);
    if (status == rgnReady)
        output = *recipe;
    return status;
}
const SteeringRecipe* fixedRecipe(const std::optional<SteeringChoice>& choice) noexcept {
    return choice ? std::get_if<SteeringRecipe>(&*choice) : nullptr;
}
SteeringStatus decodeRecipeComposition(const SteeringRecipe& recipe,
                                       const RgnSteeringInput& input,
                                       const RgnSteeringExtendedComposition* value,
                                       WorkBudget& work,
                                       CompositionStorage& storage,
                                       SteeringComposition& decoded) noexcept {
    if (!value)
        return SteeringStatus::invalidInput;
    // Six axes and at most three wire blocks: O(1) temporary storage and
    // overlay time, no heap allocation. Only canonical absence inherits a key;
    // malformed/contradictory explicit keys still reach the existing decoder
    // and binder. O(B) decode/comparison credits share the original grant.
    const auto axes = recipe.axes();
    auto overlay = *value;
    const auto inherit = [](RgnSteeringKey& key, std::optional<std::string_view> selected) {
        if (!key.data && !key.bytes && selected)
            key = {selected->data(), selected->size()};
    };
    inherit(overlay.axes.radial, axes.radial);
    inherit(overlay.axes.tangential, axes.tangential);
    inherit(overlay.linear, axes.linear);
    std::optional<RgnSteeringFacing> facing;
    std::optional<RgnSteeringPlaneCorrection> normal;
    std::optional<RgnSteeringDrive> drive;
    if (overlay.axes.facing) {
        facing = *overlay.axes.facing;
        inherit(facing->strategy, axes.facing);
        overlay.axes.facing = &*facing;
    }
    if (overlay.normal) {
        normal = *overlay.normal;
        inherit(normal->strategy, axes.normal);
        overlay.normal = &*normal;
    }
    if (overlay.drive) {
        drive = *overlay.drive;
        inherit(drive->strategy, axes.drive);
        overlay.drive = &*drive;
    }
    return decodeComposition(input, &overlay.axes, &overlay, work, storage, decoded);
}

SteeringRecipeBinding bindRecipe(const SteeringRecipe& recipe,
                                 const RgnSteeringInput& input,
                                 const RgnSteeringExtendedComposition* value,
                                 WorkBudget& work) noexcept {
    const auto before = work.used();
    if (!value)
        return {SteeringStatus::invalidInput, {}, 0};
    CompositionStorage storage;
    SteeringComposition decoded{};
    const auto status = decodeRecipeComposition(recipe, input, value, work, storage, decoded);
    if (status != SteeringStatus::ready)
        return {status, {}, work.used() - before};
    auto bound = recipe.bind(decoded, work);
    bound.work = work.used() - before;
    return bound;
}
} // namespace rgn_java::steering_wire

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;
RgnSteeringKey inspected(std::optional<std::string_view> key) noexcept {
    return key ? RgnSteeringKey{key->data(), key->size()} : RgnSteeringKey{};
}
}

RgnSteeringRecipeInfo rgn_java::steering_wire::recipeInfo(const SteeringRecipe& recipe) noexcept {
    const auto axes = recipe.axes();
    return {inspected(axes.radial),
            inspected(axes.tangential),
            inspected(axes.linear),
            inspected(axes.normal),
            inspected(axes.facing),
            inspected(axes.drive),
            axes.normalVelocity,
            0};
}

extern "C" RgnStatus rgnSteeringRecipeCreate(const RgnSteeringRecipeInput* input,
                                             RgnSteeringRecipe** handle,
                                             RgnSteeringRecipeReport* output) {
    return rgnSteeringRecipeCreateWithRegistry(input, nullptr, handle, output);
}

extern "C" RgnStatus rgnSteeringRecipeCreateWithRegistry(const RgnSteeringRecipeInput* input,
                                                         const RgnSteeringRegistry* registryHandle,
                                                         RgnSteeringRecipe** handle,
                                                         RgnSteeringRecipeReport* output) {
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    output->handleBytes = sizeof(RgnSteeringRecipe);
    if (CallGuard::busy())
        return rgnReentrant;
    const SteeringRegistry* registry{};
    if (registryHandle)
        if (const auto status = borrowRegistry(registryHandle, registry); status != rgnReady)
            return status;
    if (!input || input->normalVelocity > 1 || input->reserved
        || input->maximumBytes > std::numeric_limits<std::size_t>::max()
        || input->maximumKeyBytes > std::numeric_limits<std::ptrdiff_t>::max())
        return reportStatus(SteeringStatus::invalidInput, output->issue);
    WorkBudget work(input->work);
    struct UsedWork {
        WorkBudget& work;
        RgnSteeringRecipeReport& report;
        ~UsedWork() {
            report.work = work.used();
        }
    } used{work, *output};
    if (!work.consume(1))
        return rgnWorkLimit;
    const CallGuard call;
    try {
        // Fixed six-key preflight does not scan key contents or allocate.
        // Total characters and all key copies are charged by the native builder.
        const RgnSteeringKey* keys[]{input->radial,
                                     input->tangential,
                                     input->linear,
                                     input->normal,
                                     input->facing,
                                     input->drive};
        for (const auto* key : keys)
            if (key
                && (!key->data || !key->bytes || key->bytes > input->maximumKeyBytes
                    || key->bytes > static_cast<uint64_t>(PTRDIFF_MAX)))
                return reportStatus(SteeringStatus::invalidInput, output->issue);
        SteeringRecipeBuilder builder({static_cast<std::size_t>(input->maximumKeyBytes),
                                       static_cast<std::size_t>(input->maximumBytes)},
                                      work,
                                      *std::pmr::new_delete_resource());
        using Setter = SteeringRecipeBuilder& (SteeringRecipeBuilder::*)(std::string_view) noexcept;
        const Setter setters[]{&SteeringRecipeBuilder::radial,
                               &SteeringRecipeBuilder::tangential,
                               &SteeringRecipeBuilder::linear,
                               &SteeringRecipeBuilder::normal,
                               &SteeringRecipeBuilder::facing,
                               &SteeringRecipeBuilder::drive};
        for (std::size_t index = 0; index < std::size(keys); ++index)
            if (const auto* key = keys[index])
                (builder.*setters[index])({key->data, static_cast<std::size_t>(key->bytes)});
        if (input->normalVelocity)
            builder.normalVelocity();
        auto built = builder.build(registry ? *registry : rgn_java::steering::builtinRegistry());
        const auto& stats = built.statistics;
        output->keyBytes = stats.keyBytes;
        output->residentBytes = built.recipe ? stats.residentBytes : 0;
        output->peakBytes = stats.peakBytes;
        output->quotaControlBytes = stats.quotaControlBytes;
        const auto status = reportStatus(built.status, output->issue);
        if (!built.recipe)
            return status;
        auto result = std::make_unique<RgnSteeringRecipe>(std::move(*built.recipe));
        *handle = result.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        output->residentBytes = 0;
        return rgnAllocationFailure;
    } catch (...) {
        output->residentBytes = 0;
        return rgnNativeFailure;
    }
}

extern "C" RgnStatus rgnSteeringRecipeInspect(const RgnSteeringRecipe* handle,
                                              RgnSteeringRecipeInfo* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const SteeringRecipe* recipe{};
    if (const auto status = borrowRecipe(handle, recipe); status != rgnReady)
        return status;
    const CallGuard call;
    *output = recipeInfo(*recipe);
    return rgnReady;
}

extern "C" RgnStatus rgnSteeringRecipeDestroy(RgnSteeringRecipe* handle) {
    const SteeringRecipe* recipe{};
    if (const auto status = borrowRecipe(handle, recipe); status != rgnReady)
        return status;
    const CallGuard call;
    delete handle;
    return rgnReady;
}

extern "C" RgnStatus rgnSteeringRecipeShare(const RgnSteeringRecipe* handle,
                                            RgnSteeringRecipe** output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = nullptr;
    const SteeringRecipe* recipe{};
    if (const auto status = borrowRecipe(handle, recipe); status != rgnReady)
        return status;
    const CallGuard call;
    try {
        // O(1) sharing of immutable keys; one fixed handle. Allocator/refcount,
        // upstream lifetime and last-owner retirement costs remain separate.
        *output = shareRecipe(*recipe);
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
