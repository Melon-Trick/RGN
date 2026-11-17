// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "configuration.h"
#include "../profile/profile.h"
#include "../values.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../movement/world.h"
#include <rgn/planning/search_registry.h>
#include <limits>

namespace rgn_java::jni::navigation::regional {
Refinement readRefinement(JNIEnv& env, jobject value) {
    Record input(env, value);
    const auto type = checked(env, env.GetObjectClass(value));
    const auto bounds = checked(
        env,
        env.GetMethodID(
            type, "windowLimits", "()Lrgn/navigation/regional/RegionalRefinement$WindowLimits;"));
    env.DeleteLocalRef(type);
    Record limits(env, checked(env, env.CallObjectMethod(value, bounds)));
    // The window call caps the selected detail and transfer independently of
    // the resolved profile's search, movement checking and sequence limits.
    constexpr auto noAdditionalCap = std::numeric_limits<std::size_t>::max();
    return {movement::readRevision(env, input.object("world", "Lrgn/support/Revision;")),
            movement::readRevision(env, input.object("window", "Lrgn/support/Revision;")),
            geometry::vector(env, input.object("gravity", "Lrgn/geometry/Vec3;")),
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

namespace {
rgn::NavigationSettings explicitSettings(JNIEnv& env, jobject value) {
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
    return {std::string(dijkstra ? rgn::searchAlgorithms::dijkstra : rgn::searchAlgorithms::aStar),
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
            size(limits.wide("pathBytes"))};
}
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

rgn::NavigationConfigurationResult resolveConfiguration(JNIEnv& env,
                                                        jobject input,
                                                        jobject selectedProfile,
                                                        rgn::SourceRevision revision) {
    if (selectedProfile) {
        // Copy the immutable snapshot in O(1) time and control storage. It
        // retains shared settings, not the Java profile peer; later model
        // retirement and allocator/host costs are outside this copy.
        const auto& configuration =
            readPeer<profile::ProfilePeer>(
                env, selectedProfile, "rgn/internal/jni/navigation/profile/NativeProfile")
                .value.configuration;
        return {rgn::ConfigurationStatus::ready, configuration};
    }
    const auto settings = explicitSettings(env, input);
    return rgn::NavigationConfigurationBuilder()
        .common(settings, revision)
        .requestPolicy({})
        .resolve(revision, settings.strategy.size());
}
}
