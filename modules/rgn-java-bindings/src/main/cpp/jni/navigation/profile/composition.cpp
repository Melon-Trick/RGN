// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "composition.h"
#include "values.h"
#include <utility>

namespace rgn_java::jni::profile {
void completeCommon(rgn::NavigationSettings& values, rgn::NavigationOverrides input) {
    // Fixed field adaptation within ONE common declaration; profile precedence
    // and validation still belong to the canonical resolver. Strings/settings
    // move, views borrow reader backing through build; no owner or new grant.
    if (input.strategy)
        values.strategy = std::move(*input.strategy);
    if (input.search)
        values.search = *input.search;
    if (input.checks)
        values.checks = *input.checks;
    if (input.sequence)
        values.sequence = *input.sequence;
    if (input.execution)
        values.execution = *input.execution;
    if (input.maximumPathBytes)
        values.maximumPathBytes = *input.maximumPathBytes;
    if (input.incremental)
        values.incremental = input.incremental;
    if (input.steering)
        values.steering = std::move(input.steering);
    if (input.smoothing)
        values.smoothing = std::move(input.smoothing);
    if (input.following)
        values.following = std::move(input.following);
    if (input.steeringAvoidance)
        values.steeringAvoidance = input.steeringAvoidance;
    if (input.steeringChoice)
        values.steeringChoice = std::move(input.steeringChoice);
    if (input.routingDomains)
        values.routingDomains = *input.routingDomains;
    if (input.routePreference)
        values.routePreference = std::move(input.routePreference);
    if (input.partialRoute)
        values.partialRoute = std::move(input.partialRoute);
}
void compose(rgn::NavigationProfileBuilder& builder, rgn::NavigationOverrides input) {
    // P pass keys/K bytes/W weights: O(P+K+W) native subchain capture, with its
    // original work grant and staging PMR quotas. Move the decoded pass vector
    // in O(1) temporary/retained control space instead of cloning its O(P+K)
    // payload; only the C++ subchain makes the required bounded owned key copy.
    // Input decoding, resolver tables, shared choices, JVM/allocator controls
    // and other standard settings copies are separate.
    require(!input.checks && !input.sequence && !input.maximumPathBytes && !input.incremental);
    require(bool(input.strategy) == bool(input.search));
    require((!input.steeringChoice && !input.steeringAvoidance) || input.steering.has_value());
    if (input.routingDomains)
        builder.routing().domains(*input.routingDomains);
    if (input.routePreference)
        builder.routing().preference(std::move(*input.routePreference));
    if (input.partialRoute)
        builder.routing().partialRoute(std::move(*input.partialRoute));
    if (input.strategy)
        builder.routing().search(*input.strategy, *input.search);
    if (input.smoothing) {
        auto parameters = std::move(*input.smoothing);
        auto passes = std::move(parameters.chain);
        parameters.chain.clear();
        auto chain = builder.smoothing(parameters);
        for (const auto& key : passes)
            chain.then(key);
    }
    if (input.steering) {
        auto chain = builder.steering(*input.steering);
        if (input.steeringChoice) {
            if (const auto* recipe = std::get_if<rgn::SteeringRecipe>(&*input.steeringChoice))
                chain.recipe(*recipe);
            else
                chain.program(std::get<rgn::SteeringProgram>(*input.steeringChoice));
        }
        if (input.steeringAvoidance)
            chain.avoidance(*input.steeringAvoidance);
    }
    if (input.following) {
        const auto& selected = *input.following;
        auto parameters = selected.selection;
        parameters.strategy.clear();
        parameters.adaptive.reset();
        auto chain = builder.following(parameters, selected.maximumPolicyBytes);
        if (selected.useSteeringProgram)
            chain.useSteeringProgram();
        else if (!selected.selection.strategy.empty())
            chain.linear(selected.selection.strategy);
        chain.weights(selected.weights).guideRecovery(selected.selection.maximumRecoveryPhases);
        if (selected.oriented)
            chain.axes(*selected.oriented);
        if (selected.selection.adaptive)
            chain.adaptive(*selected.selection.adaptive);
    }
    if (input.execution) {
        auto parameters = *input.execution;
        parameters.recovery.reset();
        auto chain = builder.execution(parameters);
        if (input.execution->recovery)
            chain.recovery(*input.execution->recovery);
    }
}
}
