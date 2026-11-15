// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "route_query.h"
#include "../values.h"
#include "../../movement/values.h"
#include "raw_values.h"
#include "rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery.h"
#include <algorithm>
#include <bit>

namespace rgn_java::jni::navigation::regional {
namespace {
RouteQuery& route(jlong handle) noexcept {
    return *reinterpret_cast<RouteQuery*>(static_cast<std::uintptr_t>(handle));
}
rgn::SearchSourceStatus preparePath(RouteQuery& owner) {
    using Result = rgn::SearchSourceStatus;
    try {
        using enum rgn::SearchCopyStatus;
        switch (owner.search.cachePath()) {
            case copied:
                return Result::ready;
            case notReady:
                return Result::missingData;
            case bufferTooSmall:
                return Result::memoryLimit;
            case workLimit:
                return Result::workLimit;
            case stale:
                return Result::stale;
        }
    } catch (const std::bad_alloc&) {
        return Result::allocationFailure;
    }
    return Result::invalid;
}
jobject report(JNIEnv& env, const RouteQuery& owner) {
    return construct(
        env,
        "rgn/internal/jni/navigation/regional/NativeRegionalRouteQuery$Report",
        "(Lrgn/support/Revision;Lrgn/internal/jni/navigation/search/RawValues$Search;J)V",
        movement::revision(env, owner.search.topologyRevision()),
        raw::values::copyValue(env, *owner.search.report()),
        static_cast<jlong>(owner.work.used()));
}
jobject anchor(JNIEnv& env, const rgn::RegionalMovementAnchor& value) {
    return construct(env,
                     "rgn/navigation/regional/RegionalRoute$Anchor",
                     "(Lrgn/support/Revision;J)V",
                     movement::revision(env, value.region),
                     std::bit_cast<jlong>(value.local.value));
}
jobject step(JNIEnv& env, const rgn::RegionalMovementRequest& value) {
    const auto port = value.port ? construct(env,
                                             "rgn/navigation/regional/RegionalRoute$PortInfo",
                                             "(JJLrgn/support/Revision;D)V",
                                             std::bit_cast<jlong>(value.port->departure.value),
                                             std::bit_cast<jlong>(value.port->arrival.value),
                                             movement::revision(env, value.port->model->revision()),
                                             value.port->duration)
                                 : nullptr;
    return construct(
        env,
        "rgn/navigation/regional/RegionalRoute$Step",
        "(Lrgn/navigation/regional/RegionalRoute$Anchor;Lrgn/navigation/regional/RegionalRoute$Anchor;Lrgn/support/Revision;Ljava/util/Optional;)V",
        anchor(env, value.initial),
        anchor(env, value.terminal),
        movement::revision(env, value.revision),
        optional(env, port));
}
}
RouteLookup resolveStep(RouteQuery& owner,
                        std::size_t index,
                        rgn::SourceRevision window,
                        std::size_t maximumLookupBytes) {
    using Status = rgn::SearchSourceStatus;
    const auto search = *owner.search.report();
    if (search.status != rgn::SearchStatus::found)
        return {{Status::invalid, {}}, search.status};
    if (!window.identity || !window.revision || !search.pathSize
        || index >= (search.pathSize == 1 ? 1 : search.pathSize - 1))
        return {{Status::invalid, {}}, {}};
    if (const auto materialized = preparePath(owner); materialized != Status::ready)
        return {{materialized, {}}, {}};
    return {rgn::resolveRegionalStep(owner.topology,
                                     search,
                                     owner.search.path(),
                                     index,
                                     owner.body,
                                     window,
                                     maximumLookupBytes,
                                     owner.work,
                                     *std::pmr::new_delete_resource()),
            {}};
}
jobject lookupStatus(JNIEnv& env, const RouteLookup& lookup) {
    if (lookup.blocked)
        return *lookup.blocked == rgn::SearchStatus::inProgress
                   ? status(env, "ABSENT")
                   : navigation::searchStatusValue(env, *lookup.blocked);
    return lookup.step.status == rgn::SearchSourceStatus::ready
               ? status(env, "READY")
               : navigation::statusValue(env, {rgn::NavigationIssue::source, lookup.step.status});
}
}
using namespace rgn_java::jni;
namespace regional = rgn_java::jni::navigation::regional;

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_openValue(JNIEnv* env,
                                                                             jclass,
                                                                             jobject input,
                                                                             jobject source) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto build = [&](jobject result, std::uint64_t work, jobject query = nullptr) {
            return construct(*env,
                             "rgn/internal/jni/navigation/regional/NativeRegionalRouteQuery$Build",
                             "(Lrgn/support/Status;JLjava/util/Optional;)V",
                             result,
                             static_cast<jlong>(work),
                             optional(*env, query));
        };
        Record route(*env, input);
        Record limits(*env,
                      route.object("limits", "Lrgn/navigation/regional/RegionalRoute$Limits;"));
        const rgn::MovementBody body{std::bit_cast<std::uint64_t>(route.wide("body"))};
        const auto revision =
            movement::readRevision(*env, route.object("topology", "Lrgn/support/Revision;"));
        if (!body.value || !revision.identity || !revision.revision)
            return build(status(*env, "INVALID"), 0);
        constexpr auto fixedBytes = std::max({sizeof(rgn::SearchEvaluation),
                                              sizeof(rgn::RegionalRouteAnchor),
                                              sizeof(rgn::RegionalRouteLink)});
        const auto edges = navigation::size(limits.wide("maximumEdgesPerExpansion"));
        const auto edgeBytes = navigation::size(limits.wide("maximumEdgeBytes"));
        if (edges > std::min(edgeBytes, SIZE_MAX - fixedBytes) / sizeof(rgn::SearchTransition))
            return build(status(*env, "MEMORY_LIMIT"), 0);
        auto owner = std::make_unique<regional::RouteQuery>(
            *env,
            source,
            fixedBytes + edges * sizeof(rgn::SearchTransition),
            navigation::size(limits.wide("maximumPathBytes")),
            navigation::size(limits.wide("work")),
            body);
        const auto strategy = route.object("strategy", "Lrgn/navigation/search/SearchStrategy;");
        const bool dijkstra = enumMatches(*env,
                                          strategy,
                                          "rgn/navigation/search/SearchStrategy",
                                          "DIJKSTRA",
                                          "Lrgn/navigation/search/SearchStrategy;");
        const rgn::SearchRegistry registry;
        const auto opened = owner->search.start(
            registry,
            dijkstra ? rgn::searchAlgorithms::dijkstra : rgn::searchAlgorithms::aStar,
            owner->topology,
            {std::bit_cast<std::uint64_t>(route.wide("start"))},
            owner->work,
            {navigation::size(limits.wide("maximumStates")),
             navigation::size(limits.wide("maximumQueuedEntries")),
             navigation::size(limits.wide("maximumSearchBytes"))});
        const auto used = owner->work.used();
        if (opened != rgn::SearchCreationStatus::ready)
            return build(status(*env,
                                opened == rgn::SearchCreationStatus::allocationFailure
                                    ? "ALLOCATION_FAILURE"
                                    : "NATIVE_FAILURE"),
                         used);
        const auto phase = owner->search.report()->status;
        const auto result = navigation::searchStatusValue(*env, phase);
        if (phase != rgn::SearchStatus::found && phase != rgn::SearchStatus::inProgress)
            return build(result, used);
        return publishPeer(*env, std::move(owner), [&](jlong address) {
            return build(
                result,
                used,
                construct(*env,
                          "rgn/internal/jni/navigation/regional/NativeRegionalRouteQuery",
                          "(JLrgn/internal/jni/navigation/regional/PublicRegionalTopology;)V",
                          address,
                          source));
        });
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_advanceValue(JNIEnv* env,
                                                                                jclass,
                                                                                jlong handle,
                                                                                jlong expansions) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = regional::route(handle);
        if (expansions)
            owner.search.advance(navigation::size(expansions));
        return regional::report(*env, owner);
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_copyPageValue(
    JNIEnv* env, jclass type, jlong handle, jlong offset, jint maximumSteps, jlong maximumBytes) {
    return invoke<jobject>(*env, [&] {
        auto& owner = regional::route(handle);
        const auto search = *owner.search.report();
        const auto total = search.pathSize;
        const auto method = checked(
            *env,
            env->GetStaticMethodID(
                type,
                "page",
                "(Lrgn/support/Status;J[Lrgn/navigation/regional/RegionalRoute$PathStep;J)Lrgn/internal/jni/navigation/regional/NativeRegionalRouteQuery$Page;"));
        const auto done = [&](jobject result, jobjectArray steps = nullptr) {
            return checked(*env,
                           env->CallStaticObjectMethod(type,
                                                       method,
                                                       result,
                                                       static_cast<jlong>(total),
                                                       steps,
                                                       static_cast<jlong>(owner.work.used())));
        };
        if (search.status != rgn::SearchStatus::found)
            return done(regional::lookupStatus(
                *env, {{rgn::SearchSourceStatus::invalid, {}}, search.status}));
        const auto first = navigation::size(offset);
        if (first > total)
            return done(status(*env, "INVALID"));
        const auto count = std::min(total - first, static_cast<std::size_t>(maximumSteps));
        if (count > navigation::size(maximumBytes) / sizeof(rgn::SearchPathStep))
            return done(status(*env, "MEMORY_LIMIT"));
        if (count == 0)
            return done(status(*env, "READY"));
        if (const auto materialized = regional::preparePath(owner);
            materialized != rgn::SearchSourceStatus::ready)
            return done(
                navigation::statusValue(*env, {rgn::NavigationIssue::source, materialized}));
        if (!owner.work.consume(count))
            return done(status(*env, "WORK_LIMIT"));
        // P cached steps, N selected results: O(N) publication and O(N) Java
        // output. The bounded path is shared, and only the first page pays
        // for its O(P) materialization. JNI local references are O(1).
        const auto page = owner.search.path().subspan(first, count);
        const auto itemType =
            checked(*env, env->FindClass("rgn/navigation/regional/RegionalRoute$PathStep"));
        auto items =
            checked(*env, env->NewObjectArray(static_cast<jsize>(count), itemType, nullptr));
        for (std::size_t index = 0; index < page.size(); ++index) {
            LocalFrame frame(*env, 16);
            checked(*env, frame.valid());
            const auto& row = page[index];
            const auto item =
                construct(*env,
                          "rgn/navigation/regional/RegionalRoute$PathStep",
                          "(JLjava/util/OptionalLong;)V",
                          std::bit_cast<jlong>(row.state.value),
                          movement::optionalLong(
                              *env, row.action ? std::optional{row.action->value} : std::nullopt));
            env->SetObjectArrayElement(items, static_cast<jsize>(index), item);
            pending(*env);
        }
        return done(status(*env, "READY"), items);
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_resolveValue(
    JNIEnv* env, jclass, jlong handle, jlong index, jobject window, jlong maximumLookupBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = regional::route(handle);
        const auto done = [&](jobject status, jobject step = nullptr) {
            return construct(
                *env,
                "rgn/internal/jni/navigation/regional/NativeRegionalRouteQuery$Resolution",
                "(Lrgn/support/Status;Ljava/util/Optional;J)V",
                status,
                optional(*env, step),
                static_cast<jlong>(owner.work.used()));
        };
        const auto resolved = regional::resolveStep(owner,
                                                    navigation::size(index),
                                                    movement::readRevision(*env, window),
                                                    navigation::size(maximumLookupBytes));
        const auto& request = resolved.step.request;
        return done(regional::lookupStatus(*env, resolved),
                    request ? regional::step(*env, *request) : nullptr);
    });
}

JNIEXPORT void JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_invalidateValue(JNIEnv* env,
                                                                                   jclass,
                                                                                   jlong handle) {
    invoke<bool>(*env, [&] {
        regional::route(handle).search.invalidatePath();
        return true;
    });
}

JNIEXPORT void JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_destroyValue(JNIEnv* env,
                                                                                jclass,
                                                                                jlong handle) {
    invoke<bool>(*env, [&] {
        delete &regional::route(handle);
        return true;
    });
}
