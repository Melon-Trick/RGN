#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>
#include <variant>

#include "context.h"

namespace rgn::test_lab::physics_detail {
enum class PhysicsApplicationPermission {
    denied,
    permitted
};
enum class PhysicsApplicationRefusal {
    permissionDenied,
    alreadyAttempted
};

// Source/operation refusals have no backend receipt. An invoked application
// preserves its complete owned receipt, even on completed failure. An exception
// is propagated unchanged and can follow physical effects; no rollback inferred.
template <class Receipt>
using PhysicsApplicationResult =
    std::variant<PhysicsApplicationRefusal, PhysicsBranchFailure, Receipt>;

template <class Validation>
concept PhysicsApplicationValidation = requires(Validation& validation) {
    { std::invoke(validation) } -> std::same_as<PhysicsBranchFailure>;
};
template <class Apply>
concept PhysicsApplicationOperation =
    std::invocable<Apply&> && !std::is_void_v<std::invoke_result_t<Apply&>>
    && !std::is_reference_v<std::invoke_result_t<Apply&>>;

// Existing owner supplies its terminal flag, original ledger and explicit host
// permission. The validation port owns its source-read credit; reaching that
// port does not create new work or refresh the captured read-set. Serialize all
// participating source/configuration/permission owners through application;
// callbacks may not reenter, escape borrowed data or mutate during validation.
// Validate the WHOLE admitted candidate before any application write. Apply is
// invoked at most once, after consumption, including pre-update refusal/throw.
// No navigation, publication, source restore, implicit retry or authority transfer.
// O(1) own ordering/state/stack; no allocation or new retained field. Validation,
// command staging, backend work, callbacks/refcounts/reclamation keep their own
// costs and quotas. This shares semantics, not a claimed CPU improvement.
template <PhysicsApplicationValidation Validation, PhysicsApplicationOperation Apply>
[[nodiscard]] auto applyPhysicsAttempt(bool& consumed,
                                       PhysicsBranchWork& work,
                                       PhysicsApplicationPermission permission,
                                       Validation&& validate,
                                       Apply&& apply)
    -> PhysicsApplicationResult<std::invoke_result_t<Apply&>> {
    if (!work.admit()) {
        consumed = true;
        return PhysicsBranchFailure::workLimit;
    }
    if (std::exchange(consumed, true))
        return PhysicsApplicationRefusal::alreadyAttempted;
    if (permission != PhysicsApplicationPermission::permitted)
        return PhysicsApplicationRefusal::permissionDenied;
    const auto checked = std::invoke(validate);
    if (checked != PhysicsBranchFailure::none)
        return checked;
    return std::invoke(apply);
}
} // namespace rgn::test_lab::physics_detail
