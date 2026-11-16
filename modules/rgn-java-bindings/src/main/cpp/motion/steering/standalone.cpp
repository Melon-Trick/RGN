// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "standalone.h"
#include "builtin_registry.h"
#include <rgn/navigation/navigation.h>

namespace rgn_java::steering {
bool weightedTermsFit(std::size_t terms, std::size_t conversionBytes) noexcept {
    return terms <= conversionBytes / sizeof(rgn::SteeringTerm);
}

bool weightedMotionsFit(std::size_t terms,
                        std::size_t motions,
                        std::size_t conversionBytes) noexcept {
    return weightedTermsFit(terms, conversionBytes)
           && motions <= (conversionBytes - terms * sizeof(rgn::SteeringTerm))
                             / sizeof(rgn::SteeringTargetMotion);
}

rgn::SteeringEvaluation evaluateStandalone(const rgn::SteeringSettings& settings,
                                           rgn::SourceRevision configuration,
                                           const rgn::MovementState& observed,
                                           double interval,
                                           std::optional<rgn::SteeringEpoch> epoch,
                                           std::span<const rgn::SteeringTerm> terms,
                                           const rgn::SteeringComposition* composition,
                                           rgn::WorkBudget& work,
                                           const rgn::SteeringRegistry* selectedRegistry) {
    // Disable unused search and physical resources. The interval supplies the
    // time unit for configuration validation; no execution is constructed.
    rgn::NavigationSettings values{std::string(rgn::searchAlgorithms::aStar),
                                   {0, 0, 0},
                                   {0, 0, 0},
                                   {0, 0, 0},
                                   {0, 0, 0, interval, 0},
                                   0,
                                   {},
                                   settings,
                                   {},
                                   {}};
    const auto keyBytes = values.strategy.size();
    auto resolved = rgn::NavigationConfigurationBuilder()
                        .common(values, configuration)
                        .requestPolicy({})
                        .resolve(configuration, keyBytes);
    if (!resolved.configuration)
        return {resolved.status == rgn::ConfigurationStatus::allocationFailure
                    ? rgn::SteeringStatus::allocationFailure
                    : rgn::SteeringStatus::invalidSettings,
                {}};
    const auto& registry = selectedRegistry ? *selectedRegistry : builtinRegistry();
    auto builder = rgn::NavigationBuilder{};
    builder.configuration(*resolved.configuration);
    auto& memory = *std::pmr::new_delete_resource();
    return composition ? builder.composeSteering(
                             registry, *composition, observed, interval, work, memory, epoch)
                       : builder.steer(registry, terms, observed, interval, work, memory, epoch);
}
}
