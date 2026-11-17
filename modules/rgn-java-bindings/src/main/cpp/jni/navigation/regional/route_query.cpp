// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "route_query.h"
#include "../values.h"
#include "../plan/plan.h"
#include "../search/registry.h"
#include "../../movement/values.h"
#include "../../support/owner_scope.h"
#include "../../support/text.h"
#include "raw_values.h"
#include "rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery.h"
#include <algorithm>
#include <bit>

namespace rgn_java::jni::navigation::regional {
namespace {
RouteQuery& route(jlong handle) noexcept {
    return *reinterpret_cast<RouteQuery*>(static_cast<std::uintptr_t>(handle));
}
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
namespace {
using Status = rgn::SearchSourceStatus;
const char* failedCreation(rgn::SearchCreationStatus value) {
    switch (value) {
        case rgn::SearchCreationStatus::unknownStrategy:
            return "UNSUPPORTED";
        case rgn::SearchCreationStatus::allocationFailure:
            return "ALLOCATION_FAILURE";
        case rgn::SearchCreationStatus::callbackFailure:
            return "CALLBACK_FAILURE";
        default:
            return "NATIVE_FAILURE";
    }
}
rgn::SearchCreationStatus start(RouteQuery& owner, jlong start) {
    return owner.search.start(*owner.registry,
                              owner.strategy,
                              owner.source(),
                              {std::bit_cast<std::uint64_t>(start)},
                              owner.work,
                              owner.limits);
}
Status refresh(RouteQuery& owner) {
    return owner.repair->view.refreshTopology(owner.topology->revision());
}
jobject report(JNIEnv& env, const RouteQuery& owner) {
    const auto search = owner.search.report().value_or(rgn::SearchReport{
        owner.search.topologyRevision(),
        owner.work.exhausted() ? rgn::SearchStatus::workLimit : rgn::SearchStatus::invalidSource});
    return construct(
        env,
        "rgn/internal/jni/navigation/regional/NativeRegionalRouteQuery$Report",
        "(Lrgn/support/Revision;Lrgn/internal/jni/navigation/search/RawValues$Search;J)V",
        movement::revision(env, owner.search.topologyRevision()),
        raw::values::copyValue(env, search),
        static_cast<jlong>(owner.work.used()));
}
jobject update(JNIEnv& env, const RouteQuery& owner, jobject status) {
    return construct(
        env,
        "rgn/internal/jni/navigation/regional/NativeRegionalRouteQuery$RepairUpdate",
        "(Lrgn/support/Status;Lrgn/internal/jni/navigation/regional/NativeRegionalRouteQuery$Report;)V",
        status,
        report(env, owner));
}
Status configureRepair(JNIEnv& env,
                       RouteQuery& owner,
                       rgn::SourceRevision topology,
                       jobject input,
                       jobject platform,
                       jobject selectedProfile,
                       jobject selectedSearch) {
    Record setup(env, input);
    const auto query = movement::readRevision(env, setup.object("query", "Lrgn/support/Revision;"));
    const auto physicalInput =
        setup.object("physical", "Lrgn/navigation/regional/RegionalRefinementInput;");
    const auto physical = readRefinement(env, physicalInput);
    auto limits = physical.caps;
    Record resources(
        env, setup.object("limits", "Lrgn/navigation/regional/RegionalRoute$RepairLimits;"));
    limits.planBytes = navigation::size(resources.wide("maximumPlanBytes"));
    limits.handleBytes = navigation::size(resources.wide("maximumPlanControlBytes"));
    limits.providerBytes = navigation::size(resources.wide("maximumProviderControlBytes"));
    limits.callbackBytes = navigation::size(resources.wide("maximumCallbackBytes"));
    if (!query.identity || !query.revision || query.identity == topology.identity
        || limits.work != owner.work.limit())
        return Status::invalid;
    const auto exclusions = navigation::size(setup.wide("maximumExclusions"));
    const auto bytes = navigation::size(setup.wide("maximumExclusionBytes"));
    if (exclusions > bytes / sizeof(rgn::RegionalRouteEdge)
        || exclusions > std::vector<rgn::RegionalRouteEdge>{}.max_size()
        || !limits.admitsRepairControls())
        return Status::memoryLimit;
    auto world = readWorld(env, platform);
    OwnerScope borrowed(env, platform);
    const auto checked = checkWorld(*world, physical);
    if (checked != Status::ready)
        return checked;
    const auto revision =
        movement::readRevision(env, setup.object("configuration", "Lrgn/support/Revision;"));
    auto resolved = resolveConfiguration(env, physicalInput, selectedProfile, revision);
    if (!resolved.configuration)
        return resolved.status == rgn::ConfigurationStatus::allocationFailure
                   ? Status::allocationFailure
                   : Status::invalid;
    if (resolved.configuration->provenance().effective != revision)
        return Status::invalid;
    if (!rgn::validRoutingDomains(resolved.configuration->values().routingDomains))
        return Status::unsupported;
    auto search = navigation::captureStaticRegistry(env, selectedSearch);
    if (!search->contains(resolved.configuration->values().strategy))
        return Status::unsupported;
    owner.repair = std::make_shared<RepairState>(owner.topology,
                                                 std::move(world),
                                                 owner.grant,
                                                 std::move(*resolved.configuration),
                                                 std::move(search),
                                                 owner.body,
                                                 query,
                                                 exclusions,
                                                 limits,
                                                 physical.maximumLookupBytes,
                                                 physical.maximumTransferBytes);
    return owner.repair->view.revision() == query ? Status::ready : Status::stale;
}
jobject anchor(JNIEnv& env, const rgn::RegionalMovementAnchor& value) {
    return construct(env,
                     "rgn/navigation/regional/RegionalRoute$Anchor",
                     "(Lrgn/support/Revision;J)V",
                     movement::revision(env, value.region),
                     std::bit_cast<jlong>(value.local.value));
}
jobject step(JNIEnv& env, const rgn::RegionalMovementRequest& value) {
    const auto port = value.port
                          ? construct(env,
                                      "rgn/navigation/regional/RegionalRoute$PortInfo",
                                      "(JJLrgn/support/Revision;D)V",
                                      std::bit_cast<jlong>(value.port->departure.value),
                                      std::bit_cast<jlong>(value.port->arrival.value),
                                      movement::revision(env,
                                                         value.port->expectedModel
                                                             ? *value.port->expectedModel
                                                             : value.port->model->revision()),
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
                        std::size_t maximumLookupBytes,
                        const rgn::NavigationConfiguration* configuration) {
    using Status = rgn::SearchSourceStatus;
    const auto report = owner.search.report();
    if (!report)
        return {{Status::missingData, {}}, {}};
    const auto& search = *report;
    if (search.status != rgn::SearchStatus::found)
        return {{Status::invalid, {}}, search.status};
    if (!window.identity || !window.revision || !search.pathSize
        || index >= (search.pathSize == 1 ? 1 : search.pathSize - 1))
        return {{Status::invalid, {}}, {}};
    if (const auto materialized = preparePath(owner); materialized != Status::ready)
        return {{materialized, {}}, {}};
    return {rgn::resolveRegionalStep(owner.source(),
                                     search,
                                     owner.search.path(),
                                     index,
                                     owner.body,
                                     window,
                                     maximumLookupBytes,
                                     owner.work,
                                     *std::pmr::new_delete_resource(),
                                     configuration),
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
                                                                             jobject source,
                                                                             jobject repair,
                                                                             jobject world,
                                                                             jobject profile,
                                                                             jobject localSearch,
                                                                             jobject guideSearch) {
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
        const bool repairable = repair != nullptr;
        auto owner = std::make_unique<regional::RouteQuery>(
            *env,
            source,
            fixedBytes + edges * sizeof(rgn::SearchTransition),
            navigation::size(limits.wide("maximumPathBytes")),
            navigation::size(limits.wide("work")),
            body,
            rgn::SearchLimits{navigation::size(limits.wide("maximumStates")),
                              navigation::size(limits.wide("maximumQueuedEntries")),
                              navigation::size(limits.wide("maximumSearchBytes"))},
            navigation::captureStaticRegistry(*env, guideSearch),
            repairable);
        if (guideSearch) {
            try {
                // One owned UTF-8 key of K bytes, O(K) storage and O(U + K)
                // conversion work for U UTF-16 units. Reuse it on every restart.
                // Registry lookup, host work and the Java input are separate.
                const auto key =
                    static_cast<jstring>(route.object("strategyKey", "Ljava/lang/String;"));
                owner->registeredKey = readText(*env,
                                                key,
                                                navigation::size(route.wide("maximumKeyBytes")),
                                                &owner->work,
                                                *std::pmr::new_delete_resource());
            } catch (const TextError& failure) {
                const auto* reason = failure.failure == TextFailure::memoryLimit ? "MEMORY_LIMIT"
                                     : failure.failure == TextFailure::workLimit ? "WORK_LIMIT"
                                                                                 : "INVALID";
                return build(status(*env, reason), owner->work.used());
            }
            if (owner->registeredKey.empty())
                return build(status(*env, "INVALID"), owner->work.used());
            owner->strategy = {owner->registeredKey.data(), owner->registeredKey.size()};
            if (!owner->registry->contains(owner->strategy))
                return build(status(*env, "UNSUPPORTED"), owner->work.used());
        } else {
            const auto strategy =
                route.object("strategy", "Lrgn/navigation/search/SearchStrategy;");
            const bool dijkstra = enumMatches(*env,
                                              strategy,
                                              "rgn/navigation/search/SearchStrategy",
                                              "DIJKSTRA",
                                              "Lrgn/navigation/search/SearchStrategy;");
            owner->strategy =
                dijkstra ? rgn::searchAlgorithms::dijkstra : rgn::searchAlgorithms::aStar;
        }
        if (repairable) {
            const auto configured = regional::configureRepair(
                *env, *owner, revision, repair, world, profile, localSearch);
            if (configured != rgn::SearchSourceStatus::ready)
                return build(regional::lookupStatus(*env, {{configured, {}}, {}}),
                             owner->work.used());
        }
        const auto opened = regional::start(*owner, route.wide("start"));
        const auto used = owner->work.used();
        if (opened != rgn::SearchCreationStatus::ready)
            return build(status(*env, regional::failedCreation(opened)), used);
        const auto phase = owner->search.report()->status;
        const auto result = navigation::searchStatusValue(*env, phase);
        if (phase != rgn::SearchStatus::found && phase != rgn::SearchStatus::inProgress
            && (!repairable || phase != rgn::SearchStatus::noPath))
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
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_restartValue(JNIEnv* env,
                                                                                jclass,
                                                                                jlong handle,
                                                                                jlong start) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = regional::route(handle);
        const auto result = [&](jobject status) { return regional::update(*env, owner, status); };
        if (!owner.repair)
            return result(status(*env, "INVALID"));
        owner.repair->world->reset();
        if (!owner.repair->view.revision().identity) {
            const auto refreshed = regional::refresh(owner);
            if (refreshed != rgn::SearchSourceStatus::ready)
                return result(regional::lookupStatus(*env, {{refreshed, {}}, {}}));
        }
        const auto opened = regional::start(owner, start);
        if (opened != rgn::SearchCreationStatus::ready)
            return result(status(*env, regional::failedCreation(opened)));
        return result(navigation::searchStatusValue(*env, owner.search.report()->status));
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_refreshValue(JNIEnv* env,
                                                                                jclass,
                                                                                jlong handle) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = regional::route(handle);
        if (!owner.repair)
            return regional::update(*env, owner, status(*env, "INVALID"));
        owner.repair->world->reset();
        const auto refreshed = regional::refresh(owner);
        return regional::update(*env, owner, regional::lookupStatus(*env, {{refreshed, {}}, {}}));
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_excludeValue(JNIEnv* env,
                                                                                jclass,
                                                                                jlong handle,
                                                                                jobject failure) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = regional::route(handle);
        const auto& plan = readPeer<navigation::PlanPeer>(
            *env, failure, "rgn/internal/jni/navigation/plan/NativePlan");
        OwnerScope borrowed(*env, failure);
        if (owner.repair)
            owner.repair->world->reset();
        const auto outcome = owner.repair && plan.regionalAttempt
                                 ? owner.repair->view.exclude(plan.regionalAttempt->value)
                                 : rgn::SearchSourceStatus::invalid;
        if (outcome == rgn::SearchSourceStatus::ready)
            owner.search.invalidatePath();
        return regional::update(*env, owner, regional::lookupStatus(*env, {{outcome, {}}, {}}));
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
        const auto search = owner.search.report().value_or(
            rgn::SearchReport{owner.search.topologyRevision(), rgn::SearchStatus::invalidSource});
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
    JNIEnv* env,
    jclass,
    jlong handle,
    jlong index,
    jobject window,
    jlong maximumLookupBytes,
    jobject profile) {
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
        std::optional<rgn::NavigationConfiguration> configuration;
        if (profile) {
            if (owner.repair)
                return done(status(*env, "INVALID"));
            configuration.emplace(regional::captureProfileConfiguration(*env, profile));
            if (!configuration->hasMovements())
                return done(status(*env, "UNSUPPORTED"));
        }
        const auto resolved = regional::resolveStep(owner,
                                                    navigation::size(index),
                                                    movement::readRevision(*env, window),
                                                    navigation::size(maximumLookupBytes),
                                                    configuration ? &*configuration : nullptr);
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

JNIEXPORT jboolean JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalRouteQuery_destroyValue(JNIEnv* env,
                                                                                jclass,
                                                                                jlong handle) {
    return invoke<jboolean>(*env, [&]() -> jboolean {
        auto& owner = regional::route(handle);
        if (owner.repair && owner.repair.use_count() != 1)
            return JNI_FALSE;
        delete &owner;
        return JNI_TRUE;
    });
}
