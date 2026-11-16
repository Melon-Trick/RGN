// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "configuration.h"
#include "../values.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../movement/world.h"
#include <rgn/planning/search_registry.h>
#include <limits>

namespace rgn_java::jni::navigation::regional {
Refinement readRefinement(JNIEnv& env, jobject value) {
    Record input(env, value);
    Record settings(
        env, input.object("settings", "Lrgn/navigation/regional/RegionalRefinement$Settings;"));
    Record limits(env,
                  input.object("limits", "Lrgn/navigation/regional/RegionalRefinement$Limits;"));
    const auto strategy = settings.object("strategy", "Lrgn/navigation/search/SearchStrategy;");
    const bool dijkstra = enumMatches(env,
                                      strategy,
                                      "rgn/navigation/search/SearchStrategy",
                                      "DIJKSTRA",
                                      "Lrgn/navigation/search/SearchStrategy;");
    const auto positionError = settings.number("positionError");
    const auto velocityError = settings.number("velocityError");
    // The published record caps each variable-sized phase. It has no additional
    // aggregate or fixed-control cap. Preserve that resource model at this entry.
    constexpr auto noAdditionalCap = std::numeric_limits<std::size_t>::max();
    return {movement::readRevision(env, input.object("world", "Lrgn/support/Revision;")),
            movement::readRevision(env, input.object("window", "Lrgn/support/Revision;")),
            geometry::vector(env, input.object("gravity", "Lrgn/geometry/Vec3;")),
            {std::string(dijkstra ? rgn::searchAlgorithms::dijkstra : rgn::searchAlgorithms::aStar),
             {size(limits.wide("searchStates")),
              size(limits.wide("queueEntries")),
              size(limits.wide("searchBytes"))},
             {size(limits.wide("checkBytes")), positionError, velocityError},
             {size(limits.wide("sequencePhases")),
              size(limits.wide("sequenceScratchBytes")),
              size(limits.wide("sequenceBytes"))},
             {positionError,
              velocityError,
              settings.number("timeError"),
              settings.number("maximumStep"),
              size(limits.wide("samplingBytes"))},
             size(limits.wide("pathBytes"))},
            {size(limits.wide("work")),
             0,
             noAdditionalCap,
             noAdditionalCap,
             noAdditionalCap,
             size(limits.wide("maximumLoadBytes")),
             noAdditionalCap},
            size(limits.wide("maximumLookupBytes")),
            size(limits.wide("maximumTransferBytes"))};
}

rgn::SearchSourceStatus checkWorld(movement::World& world, const Refinement& input) noexcept {
    using enum rgn::SearchSourceStatus;
    world.reset();
    const auto revision = world.revision();
    const auto gravity = world.gravity();
    const auto outcome = world.outcome(rgn::MovementStatus::ready);
    if (outcome == rgn::MovementStatus::callbackFailure)
        return callbackFailure;
    if (outcome != rgn::MovementStatus::ready || !input.gravity.finite())
        return invalid;
    if (revision != input.world)
        return stale;
    return gravity == input.gravity ? ready : invalid;
}

rgn::NavigationConfigurationResult resolveConfiguration(const Refinement& input,
                                                        rgn::SourceRevision revision) noexcept {
    return rgn::NavigationConfigurationBuilder()
        .common(input.settings, revision)
        .requestPolicy({})
        .resolve(revision, input.settings.strategy.size());
}
}
