// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "input.h"
#include "../program_source.h"
#include "../../../movement/values.h"
#include <algorithm>
#include <bit>

namespace rgn_java::jni::navigation::following {
Input readInput(JNIEnv& env,
                const rgn::NavigationConfiguration& configuration,
                const rgn::MovementSequence* sequence,
                const std::shared_ptr<steering::RegistryState>& state,
                Record& values,
                Record& limits,
                rgn::WorkBudget& work,
                std::pmr::memory_resource& conversion,
                std::pmr::memory_resource& retained,
                std::uint64_t episode) {
    Input result(conversion);
    if (state)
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
    if (const auto guide = optionalValue(env, values.object("guide", "Ljava/util/Optional;"))) {
        const auto type = checked(env, env.FindClass("rgn/motion/following/PathFollowing$Guide"));
        requireInstance(env, guide, type);
        env.DeleteLocalRef(type);
        Record actual(env, guide);
        if (movement::readRevision(env, actual.object("revision", "Lrgn/support/Revision;"))
                != sequence->revision()
            || sequence->revision() != result.sequence
            || std::bit_cast<std::uint64_t>(actual.wide("episode")) != episode
            || size(actual.wide("phaseCount")) != sequence->phases().size())
            throw detail::PermissionRefusal{rgn::NavigationIssue::stale,
                                            rgn::MovementStatus::stale};
    }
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
    if (!state) {
        // R fixed integrated strategies: O(R log R) construction/O(R + key
        // bytes) registry storage, independent of graph/path size. The shared
        // control uses the actual owner's retained PMR and lives with its policy.
        // No Java peer, registry copy, setup grant or per-agent graph. Internal
        // map/allocator/VM costs are separate from PMR payload counters.
        result.registry = std::allocate_shared<rgn::SteeringRegistry>(
            std::pmr::polymorphic_allocator<rgn::SteeringRegistry>{&retained});
    }
    const auto publicSource =
        optionalValue(env, values.object("programSource", "Ljava/util/Optional;"));
    const auto nativeSource = optionalValue(env, values.object("source", "Ljava/util/Optional;"));
    if ((publicSource && nativeSource) || (publicSource && !config.following->useSteeringProgram))
        throw detail::PermissionRefusal{rgn::NavigationIssue::invalidInput,
                                        rgn::MovementStatus::invalidInput};
    if (publicSource) {
        const auto type =
            checked(env, env.FindClass("rgn/motion/following/PathFollowing$ProgramSource"));
        requireInstance(env, publicSource, type);
        env.DeleteLocalRef(type);
        Record source(env, publicSource);
        result.source = std::allocate_shared<ProgramSource>(
            std::pmr::polymorphic_allocator<ProgramSource>{&retained},
            env,
            publicSource,
            *config.steering,
            std::min(size(limits.wide("maximumSourceBytes")),
                     size(source.wide("maximumObservationBytes"))),
            selection.maximumKeyBytes,
            true);
    }
    if (const auto callback = nativeSource) {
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
