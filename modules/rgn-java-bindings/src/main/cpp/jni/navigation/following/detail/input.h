// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../detail/permissions.h"
#include "../../../motion/steering/registry.h"

namespace rgn_java::jni::navigation::following {
// Own conversion payload through one native terminal. Recreate spans after a
// move; they never refer to a former Input object or a Java inspection.
struct Input {
    explicit Input(std::pmr::memory_resource& memory) : selection(memory) {}
    Input(const Input&) = delete;
    Input(Input&&) = default;
    std::shared_ptr<const rgn::SteeringRegistry> registry;
    rgn::SourceRevision permissions, sequence, policy;
    detail::ModelPermissions selection;
    std::shared_ptr<rgn::PathSteeringProgramSource> source;
    rgn::NavigationFollowingInput view() const& {
        return {
            registry, {permissions, sequence, selection.models, selection.fixed}, policy, source};
    }
    rgn::NavigationFollowingInput view() const&& = delete;
};
Input readInput(JNIEnv&,
                const rgn::NavigationConfiguration&,
                const rgn::MovementSequence*,
                const std::shared_ptr<steering::RegistryState>&,
                Record& values,
                std::size_t maximumSourceBytes,
                rgn::WorkBudget&,
                std::pmr::memory_resource& conversion,
                std::pmr::memory_resource& retained,
                std::uint64_t episode = 0);
}
