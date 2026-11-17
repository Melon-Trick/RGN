// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "permissions.h"
#include "../../support/sequence.h"
#include <rgn/navigation/detail/smoothing_permissions.h>

namespace rgn_java::jni::navigation::detail {
ModelPermissions readPermissions(JNIEnv& env,
                                 const rgn::MovementSequence& sequence,
                                 jobject modelsInput,
                                 jobject fixedInput,
                                 std::size_t maximumModels,
                                 std::size_t maximumFixed,
                                 rgn::WorkBudget& work,
                                 std::pmr::memory_resource& memory,
                                 std::span<const rgn::MovementSourceLink> transfers) {
    Sequence list(env);
    const auto modelCount = list.count(modelsInput), fixedCount = list.count(fixedInput);
    if (modelCount < 0 || fixedCount < 0)
        throw PermissionRefusal{rgn::NavigationIssue::invalidInput,
                                rgn::MovementStatus::invalidInput};
    if (static_cast<std::size_t>(modelCount) > maximumModels
        || static_cast<std::size_t>(fixedCount) > maximumFixed)
        throw PermissionRefusal{rgn::NavigationIssue::memoryLimit,
                                rgn::MovementStatus::memoryLimit};
    if (!work.consume(static_cast<std::uint64_t>(modelCount) + fixedCount))
        throw PermissionRefusal{rgn::NavigationIssue::workLimit, rgn::MovementStatus::workLimit};
    // M selected models/F boundaries: O(M+F) conversion and exact temporary
    // PMR payload, O(1) borrowed List metadata. No model/graph/trajectory copies.
    // Sorting, model eligibility and physical checks remain native consumers;
    // VM/allocator/host costs excluded. Erased elements are checked before JNI.
    ModelPermissions result(memory);
    result.models.reserve(modelCount);
    result.fixed.reserve(fixedCount);
    const auto type = checked(env, env.FindClass("java/lang/Long"));
    const auto unbox = checked(env, env.GetMethodID(type, "longValue", "()J"));
    const auto index = [&](jobject source, jint i) {
        LocalFrame frame(env, 16);
        if (!frame.valid())
            throw JavaException{};
        const auto item = list.at(source, i);
        requireInstance(env, item, type);
        const auto value = env.CallLongMethod(item, unbox);
        pending(env);
        return size(value);
    };
    const auto require = [](rgn::MovementStatus status) {
        if (status == rgn::MovementStatus::ready)
            return;
        const auto issue =
            status == rgn::MovementStatus::workLimit     ? rgn::NavigationIssue::workLimit
            : status == rgn::MovementStatus::memoryLimit ? rgn::NavigationIssue::memoryLimit
            : status == rgn::MovementStatus::refused     ? rgn::NavigationIssue::movement
                                                         : rgn::NavigationIssue::invalidInput;
        throw PermissionRefusal{issue, status};
    };
    for (jint i = 0; i < modelCount; ++i) {
        const auto position = index(modelsInput, i);
        if (position >= sequence.phases().size())
            throw PermissionRefusal{rgn::NavigationIssue::invalidInput,
                                    rgn::MovementStatus::invalidInput};
        const auto& model = sequence.phases()[position].model;
        require(rgn::navigation_detail::transferSmoothingModel(model.get(), transfers, work));
        result.models.push_back(model);
    }
    require(rgn::navigation_detail::mergeSmoothingJunctions(
        sequence.phases(),
        transfers,
        static_cast<std::size_t>(fixedCount),
        [&](std::size_t ordinal) { return index(fixedInput, static_cast<jint>(ordinal)); },
        maximumFixed,
        work,
        result.fixed));
    env.DeleteLocalRef(type);
    return result;
}
}
