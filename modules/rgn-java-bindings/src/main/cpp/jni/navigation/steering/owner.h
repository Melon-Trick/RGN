// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../detail/memory.h"
#include "../execution/values.h"
#include "../../motion/steering/registry.h"
#include "../../movement/world.h"

namespace rgn_java::jni::navigation::steering_execution {
struct Peer {
    Peer(rgn::NavigationConfiguration config,
         std::shared_ptr<steering::RegistryState> registry,
         std::shared_ptr<movement::World> world,
         rgn::MovementBody body,
         std::uint64_t work,
         std::size_t bytes)
        : configuration(std::move(config)), registry(std::move(registry)), world(std::move(world)),
          body(body), work(work), memory(bytes) {}
    void begin() {
        memory.begin();
        world->reset();
    }
    rgn::SteeringMovementWorld* capable() const {
        return dynamic_cast<rgn::SteeringMovementWorld*>(&world->value());
    }
    rgn::NavigationBuilder builder() const {
        rgn::NavigationBuilder result;
        result.configuration(configuration).body(body, world->value());
        return result;
    }
    std::optional<rgn::MovementStatus> resource() const {
        if (work.exhausted())
            return rgn::MovementStatus::workLimit;
        if (memory.failure() == rgn::NavigationIssue::memoryLimit)
            return rgn::MovementStatus::memoryLimit;
        if (memory.failure() == rgn::NavigationIssue::allocationFailure)
            return rgn::MovementStatus::allocationFailure;
        return {};
    }
    static std::size_t handleBytes() {
        return sizeof(Peer) + movement::World::controlBytes();
    }
    const rgn::NavigationConfiguration configuration;
    const std::shared_ptr<steering::RegistryState> registry;
    const std::shared_ptr<movement::World> world;
    const rgn::MovementBody body;
    rgn::WorkBudget work;
    OwnerMemory memory;
    // Nonmovable slot destroyed FIRST, before every borrowed resource/input.
    // Models live in the real candidate/pending; no obsolete initial-model pin.
    std::optional<rgn::MovementExecution> value;
};
inline Peer& peer(jlong handle) {
    return *reinterpret_cast<Peer*>(static_cast<std::uintptr_t>(handle));
}
struct Facts {
    std::optional<rgn::SteeringExecutionBuild> native;
    std::optional<rgn::MovementStatus> capability;
    std::optional<rgn::SteeringStatus> input;
    std::optional<rgn::MovementStatus> resource;
    std::optional<std::size_t> branch;
    std::uint64_t before{};
    std::size_t conversion{};
};
jobject report(JNIEnv&, const Peer*, const Facts&, bool committed);
}
