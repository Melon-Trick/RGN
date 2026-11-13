// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "input.h"
#include "../program_source.h"
#include "../../../movement/values.h"

namespace rgn_java::jni::navigation::following {
Input readInput(JNIEnv& env,
                const rgn::NavigationConfiguration& configuration,
                const rgn::MovementSequence* sequence,
                const std::shared_ptr<steering::RegistryState>& state,
                Record& values,
                Record& limits,
                rgn::WorkBudget& work,
                std::pmr::memory_resource& conversion,
                std::pmr::memory_resource& retained) {
    Input result(conversion);
    result.registry = {state, &state->value};
    result.sequence =
        movement::readRevision(env, values.object("sequence", "Lrgn/support/Revision;"));
    result.permissions =
        movement::readRevision(env, values.object("permissions", "Lrgn/support/Revision;"));
    result.policy = movement::readRevision(env, values.object("policy", "Lrgn/support/Revision;"));
    // Preserve native authority/not-ready precedence after sequence transfer;
    // no reconstruction, phase lookup or callback acquisition without a guide.
    if (!sequence)
        return result;
    const auto& config = configuration.values();
    if (!config.following || !config.steering)
        throw detail::PermissionRefusal{rgn::NavigationIssue::unsupported,
                                        rgn::MovementStatus::unsupported};
    if (sequence->revision() != result.sequence)
        throw detail::PermissionRefusal{rgn::NavigationIssue::invalidInput,
                                        rgn::MovementStatus::invalidInput};
    const auto& selection = config.following->selection;
    result.selection = detail::readPermissions(env,
                                               *sequence,
                                               values.object("modelPhases", "Ljava/util/List;"),
                                               values.object("fixedJunctions", "Ljava/util/List;"),
                                               selection.maximumModels,
                                               selection.maximumFixedJunctions,
                                               work,
                                               conversion);
    if (const auto callback = optionalValue(env, values.object("source", "Ljava/util/Optional;"))) {
        const auto expected = checked(
            env, env.FindClass("rgn/internal/jni/navigation/following/NativeFollowing$Source"));
        requireInstance(env, callback, expected);
        env.DeleteLocalRef(expected);
        // O(1) actual shared-control allocation under the owner's retained PMR.
        // Model/key payload and per-query conversion/host work are separate.
        result.source = std::allocate_shared<ProgramSource>(
            std::pmr::polymorphic_allocator<ProgramSource>{&retained},
            env,
            callback,
            *config.steering,
            size(limits.wide("maximumSourceBytes")),
            selection.maximumKeyBytes);
    }
    return result;
}
}
