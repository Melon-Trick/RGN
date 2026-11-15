// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "topology.h"
#include "../values.h"
#include "../../movement/values.h"
#include "raw_values.h"
#include "rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery.h"
#include <rgn/planning/regional_route_search.h>
#include <algorithm>
#include <bit>

namespace rgn_java::jni::navigation::regional {
namespace {
struct RouteQuery {
    RouteQuery(JNIEnv& env,
               jobject source,
               std::size_t callbackBytes,
               std::size_t pathBytes,
               std::uint64_t credits,
               rgn::MovementBody body)
        : topology(env, source, callbackBytes, Topology::Input::declared), work(credits),
          search(topology, pathBytes, *std::pmr::new_delete_resource()), body(body) {}
    Topology topology;
    rgn::WorkBudget work;
    rgn::RegionalRouteSearch search;
    const rgn::MovementBody body;
};
RouteQuery& route(jlong handle) noexcept {
    return *reinterpret_cast<RouteQuery*>(static_cast<std::uintptr_t>(handle));
}
const char* searchStatus(rgn::SearchStatus value) noexcept {
    using enum rgn::SearchStatus;
    switch (value) {
        case inProgress:
            return "PLANNING";
        case found:
            return "READY";
        case noPath:
            return "NO_PATH";
        case workLimit:
            return "WORK_LIMIT";
        case memoryLimit:
        case stateLimit:
        case frontierLimit:
            return "MEMORY_LIMIT";
        case missingData:
            return "MISSING_DATA";
        case stale:
            return "STALE";
        case unsupported:
            return "UNSUPPORTED";
        case invalidSource:
            return "INVALID";
        case cancelled:
            return "CANCELLED";
        case allocationFailure:
            return "ALLOCATION_FAILURE";
        case callbackFailure:
            return "CALLBACK_FAILURE";
        case numericRange:
            return "NUMERIC_RANGE";
    }
    return "NATIVE_FAILURE";
}
const char* preparePath(RouteQuery& owner) {
    try {
        using enum rgn::SearchCopyStatus;
        switch (owner.search.cachePath()) {
            case copied:
                return nullptr;
            case notReady:
                return "ABSENT";
            case bufferTooSmall:
                return "MEMORY_LIMIT";
            case workLimit:
                return "WORK_LIMIT";
            case stale:
                return "STALE";
        }
    } catch (const std::bad_alloc&) {
        return "ALLOCATION_FAILURE";
    }
    return "NATIVE_FAILURE";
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
        const auto build = [&](const char* result, std::uint64_t work, jobject query = nullptr) {
            return construct(*env,
                             "rgn/internal/jni/navigation/regional/NativeRegionalRouteQuery$Build",
                             "(Lrgn/support/Status;JLjava/util/Optional;)V",
                             status(*env, result),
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
            return build("INVALID", 0);
        constexpr auto fixedBytes = std::max({sizeof(rgn::SearchEvaluation),
                                              sizeof(rgn::RegionalRouteAnchor),
                                              sizeof(rgn::RegionalRouteLink)});
        const auto edges = navigation::size(limits.wide("maximumEdgesPerExpansion"));
        const auto edgeBytes = navigation::size(limits.wide("maximumEdgeBytes"));
        if (edges > std::min(edgeBytes, SIZE_MAX - fixedBytes) / sizeof(rgn::SearchTransition))
            return build("MEMORY_LIMIT", 0);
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
            return build(opened == rgn::SearchCreationStatus::allocationFailure
                             ? "ALLOCATION_FAILURE"
                             : "NATIVE_FAILURE",
                         used);
        const auto phase = owner->search.report()->status;
        const auto result = regional::searchStatus(phase);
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
        const auto done = [&](const char* result, jobjectArray steps = nullptr) {
            return checked(*env,
                           env->CallStaticObjectMethod(type,
                                                       method,
                                                       status(*env, result),
                                                       static_cast<jlong>(total),
                                                       steps,
                                                       static_cast<jlong>(owner.work.used())));
        };
        if (search.status != rgn::SearchStatus::found)
            return done(search.status == rgn::SearchStatus::inProgress
                            ? "ABSENT"
                            : regional::searchStatus(search.status));
        const auto first = navigation::size(offset);
        if (first > total)
            return done("INVALID");
        const auto count = std::min(total - first, static_cast<std::size_t>(maximumSteps));
        if (count > navigation::size(maximumBytes) / sizeof(rgn::SearchPathStep))
            return done("MEMORY_LIMIT");
        if (count == 0)
            return done("READY");
        if (const auto refused = regional::preparePath(owner))
            return done(refused);
        if (!owner.work.consume(count))
            return done("WORK_LIMIT");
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
        return done("READY", items);
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_resolveValue(
    JNIEnv* env, jclass, jlong handle, jlong index, jobject window, jlong maximumLookupBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = regional::route(handle);
        const auto search = *owner.search.report();
        const auto done = [&](jobject status, jobject step = nullptr) {
            return construct(
                *env,
                "rgn/internal/jni/navigation/regional/NativeRegionalRouteQuery$Resolution",
                "(Lrgn/support/Status;Ljava/util/Optional;J)V",
                status,
                optional(*env, step),
                static_cast<jlong>(owner.work.used()));
        };
        if (search.status != rgn::SearchStatus::found)
            return done(status(*env,
                               search.status == rgn::SearchStatus::inProgress
                                   ? "ABSENT"
                                   : regional::searchStatus(search.status)));
        const auto selected = navigation::size(index);
        const auto revision = movement::readRevision(*env, window);
        if (!revision.identity || !revision.revision || !search.pathSize
            || selected >= (search.pathSize == 1 ? 1 : search.pathSize - 1))
            return done(status(*env, "INVALID"));
        if (const auto refused = regional::preparePath(owner))
            return done(status(*env, refused));
        const auto resolved = rgn::resolveRegionalStep(owner.topology,
                                                       search,
                                                       owner.search.path(),
                                                       selected,
                                                       owner.body,
                                                       revision,
                                                       navigation::size(maximumLookupBytes),
                                                       owner.work,
                                                       *std::pmr::new_delete_resource());
        const auto result =
            resolved.status == rgn::SearchSourceStatus::ready
                ? status(*env, "READY")
                : navigation::statusValue(*env, {rgn::NavigationIssue::source, resolved.status});
        return done(result, resolved.request ? regional::step(*env, *resolved.request) : nullptr);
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
