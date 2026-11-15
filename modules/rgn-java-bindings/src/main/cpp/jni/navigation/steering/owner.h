// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../detail/memory.h"
#include "../execution/values.h"
#include "../../motion/steering/registry.h"
#include "../../movement/world.h"
#include <rgn/navigation/steering_configuration.h>
#include <type_traits>
#include <variant>
#include <array>

namespace rgn_java::jni::navigation::steering_execution {
using Configuration = std::variant<rgn::NavigationConfiguration, rgn::SteeringConfiguration>;
struct Peer {
    Peer(Configuration config,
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
    // One builder and physical kernel. The local alternative contributes one
    // explicit argument; it never installs a synthetic route/profile snapshot.
    template <class Function>
    decltype(auto) withBuilder(Function&& operation) const {
        rgn::NavigationBuilder result;
        result.body(body, world->value());
        return std::visit(
            [&](const auto& input) -> decltype(auto) {
                if constexpr (std::is_same_v<std::decay_t<decltype(input)>,
                                             rgn::NavigationConfiguration>) {
                    result.configuration(input);
                    return operation(result);
                } else {
                    return operation(result, input);
                }
            },
            configuration);
    }
    const rgn::SteeringSettings* steeringSettings() const {
        return std::visit(
            [](const auto& input) -> const rgn::SteeringSettings* {
                if constexpr (std::is_same_v<std::decay_t<decltype(input)>,
                                             rgn::NavigationConfiguration>)
                    return input.values().steering ? &*input.values().steering : nullptr;
                else
                    return &input.steering;
            },
            configuration);
    }
    const std::optional<rgn::SteeringChoice>& choice() const {
        return std::visit(
            [](const auto& input) -> const std::optional<rgn::SteeringChoice>& {
                if constexpr (std::is_same_v<std::decay_t<decltype(input)>,
                                             rgn::NavigationConfiguration>)
                    return input.values().steeringChoice;
                else
                    return input.choice;
            },
            configuration);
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
    rgn::SteeringRegistry& registryValue(const std::shared_ptr<steering::RegistryState>& selected) {
        if (selected)
            return selected->value;
        // One confined integrated registry, constructed on first actual use.
        // O(R log R) setup/O(R) fixed builtin entries; no Java peer or setup grant.
        // The inline control is counted by sizeof(Peer); map nodes use standard
        // allocation, outside PMR payload counts. R is the owned builtin catalogue.
        if (!integrated)
            integrated.emplace();
        return *integrated;
    }
    // The standalone opening may resolve its selected composition's two response
    // values before publication. An engaged phase never replaces this configuration.
    Configuration configuration;
    const std::shared_ptr<steering::RegistryState> registry;
    const std::shared_ptr<movement::World> world;
    const rgn::MovementBody body;
    rgn::WorkBudget work;
    OwnerMemory memory;
    // The shared execution API may stage at most current + successor windows.
    // These allocator roots outlive the nonmovable execution slot, including
    // after the consumed plan closes. No plan/graph chain is retained.
    std::array<std::shared_ptr<rgn::QuotaResource>, 2> regionalMemory;
    std::optional<rgn::SteeringRegistry> integrated;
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
    std::size_t conversion{}, inputBytes{};
};
jobject report(JNIEnv&, const Peer*, const Facts&, bool committed);
}
