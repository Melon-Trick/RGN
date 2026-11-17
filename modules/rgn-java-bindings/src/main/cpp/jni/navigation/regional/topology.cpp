// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "topology.h"
#include "configuration.h"
#include <rgn/support/quota_resource.h>
#include <bit>
#include "RegionalRouteAnchor.h"
#include "RegionalRouteLink.h"
#include "raw_values.h"
#include "../../movement/values.h"
#include "../../support/query_context.h"

namespace rgn_java::jni::navigation::regional {
using Status = rgn::SearchSourceStatus;
Topology::Topology(JNIEnv& env, jobject source, std::size_t bytes, Input input)
    : host_(env, source, false, bytes),
      dispatch_(env, source, "rgn/internal/jni/navigation/regional/NativeRegionCallbacks", 64),
      callbackBytes_(bytes), input_(input) {
    if (input == Input::declared) {
        anchor_ = dispatch_.method(
            env,
            "publicAnchor",
            "(Lrgn/internal/jni/navigation/regional/PublicRegionalTopology;JJ)Lrgn/internal/jni/navigation/regional/RegionalRouteAnchor;");
        link_ = dispatch_.method(
            env,
            "publicLink",
            "(Lrgn/internal/jni/navigation/regional/PublicRegionalTopology;JJJJ)Lrgn/internal/jni/navigation/regional/PublicRegionalTopology$DeclaredLink;");
        return;
    }
    anchor_ = dispatch_.method(
        env,
        "anchor",
        "(Lrgn/internal/jni/navigation/regional/NativeRegionalWorld$Topology;JJ)Lrgn/internal/jni/navigation/regional/RegionalRouteAnchor;");
    link_ = dispatch_.method(
        env,
        "link",
        "(Lrgn/internal/jni/navigation/regional/NativeRegionalWorld$Topology;JJJJ)Lrgn/internal/jni/navigation/regional/RegionalRouteLink;");
}
namespace {
Status sourceStatus(rgn::MovementStatus value) {
    using enum rgn::MovementStatus;
    switch (value) {
        case memoryLimit:
            return Status::memoryLimit;
        case allocationFailure:
            return Status::allocationFailure;
        case unsupported:
            return Status::unsupported;
        default:
            return Status::invalid;
    }
}
rgn::RegionalRouteLink declaredLink(JNIEnv& env,
                                    jobject value,
                                    rgn::WorkContext& context,
                                    std::size_t keyBytes,
                                    const rgn::NavigationConfiguration* configuration) {
    Record link(env, value);
    const auto status = raw::values::readValue<Status>(
        env, link.object("status", "Lrgn/navigation/search/SearchSpace$Availability;"));
    if (status != Status::ready)
        return {status, {}};
    const auto portInput = optionalValue(env, link.object("port", "Ljava/util/Optional;"));
    if (!portInput)
        return {Status::ready, {}};
    if (!context.work.consume(1))
        return {Status::workLimit, {}};
    Record port(env, portInput);
    const auto id = movement::readRevision(env, port.object("model", "Lrgn/support/Revision;"));
    rgn::RegionalMovementPort result{{std::bit_cast<std::uint64_t>(port.wide("departure"))},
                                     {std::bit_cast<std::uint64_t>(port.wide("arrival"))},
                                     {},
                                     port.number("duration")};
    const auto key = static_cast<jstring>(port.object("key", "Ljava/lang/String;"));
    if (key) {
        if (configuration) {
            const auto found = readMovementReference(
                env, key, id, *configuration, keyBytes, context.work, context.memory);
            if (!found.entry)
                return {found.status, {}};
            const auto status =
                rgn::checkRegionalMovementDuration(*found.entry, result.duration, context.work);
            if (status != Status::ready)
                return {status, {}};
            result.model = found.entry->choice().model;
        }
        result.expectedModel = id;
        return {Status::ready, std::move(result)};
    }
    if (configuration)
        return {Status::unsupported, {}};
    const auto description = movement::description(
        env, port.object("description", "Lrgn/movement/MovementDescription;"));
    // One fixed cubic model with its own lifetime. It can outlive this
    // lookup's PMR scratch; no Java model peer or graph data is allocated.
    auto created = rgn::MovementBuilder(description).build(id);
    if (!created.model)
        return {sourceStatus(created.status), {}};
    result.model = std::move(created.model);
    return {Status::ready, std::move(result)};
}
}
template <class Result, class Function>
Result Topology::query(rgn::WorkContext& context, Function&& function) {
    if (!context.work.consume(1))
        return {Status::workLimit, {}};
    if (callbackBytes_ < sizeof(Result))
        return {Status::memoryLimit, {}};
    rgn::QuotaResource memory(callbackBytes_ - sizeof(Result), context.memory);
    rgn::WorkContext child{context.work, memory};
    QueryScope scope(child);
    auto result = dispatch_.call(Result{Status::callbackFailure, {}},
                                 [&](JNIEnv& env, jclass type, jobject callback) {
                                     try {
                                         return function(env, type, callback, scope.token(), child);
                                     } catch (const rgn::QuotaResource::LimitExceeded&) {
                                         return Result{Status::memoryLimit, {}};
                                     } catch (const std::bad_alloc&) {
                                         return Result{Status::allocationFailure, {}};
                                     }
                                 });
    if (context.work.exhausted() || scope.failure() == ResourceFailure::workLimit)
        return {Status::workLimit, {}};
    if (scope.failure() == ResourceFailure::memoryLimit || memory.exhausted())
        return {Status::memoryLimit, {}};
    if (scope.failure() == ResourceFailure::allocationFailure || memory.allocationFailed())
        return {Status::allocationFailure, {}};
    return result;
}
rgn::RegionalRouteAnchor Topology::anchor(rgn::SearchState state, rgn::WorkContext& context) {
    return query<rgn::RegionalRouteAnchor>(
        context, [&](JNIEnv& env, jclass type, jobject source, jlong token, rgn::WorkContext&) {
            const auto value =
                checked(env,
                        env.CallStaticObjectMethod(
                            type, anchor_, source, std::bit_cast<jlong>(state.value), token));
            auto result = generated::readValue<rgn::RegionalRouteAnchor>(env, value);
            if (result.status != Status::ready && result.anchor)
                return rgn::RegionalRouteAnchor{Status::invalid, {}};
            return result;
        });
}
rgn::RegionalRouteLink Topology::link(rgn::SearchState from,
                                      rgn::SearchState target,
                                      rgn::SearchAction action,
                                      rgn::WorkContext& context) {
    return readLink(from, target, action, context, nullptr);
}
rgn::RegionalRouteLink Topology::linkSelected(rgn::SearchState from,
                                              rgn::SearchState target,
                                              rgn::SearchAction action,
                                              const rgn::NavigationConfiguration& configuration,
                                              rgn::WorkContext& context) {
    return readLink(from, target, action, context, &configuration);
}
rgn::RegionalRouteLink Topology::readLink(rgn::SearchState from,
                                          rgn::SearchState target,
                                          rgn::SearchAction action,
                                          rgn::WorkContext& context,
                                          const rgn::NavigationConfiguration* configuration) {
    return query<rgn::RegionalRouteLink>(
        context,
        [&](JNIEnv& env, jclass type, jobject source, jlong token, rgn::WorkContext& child) {
            const auto value =
                checked(env,
                        env.CallStaticObjectMethod(type,
                                                   link_,
                                                   source,
                                                   std::bit_cast<jlong>(from.value),
                                                   std::bit_cast<jlong>(target.value),
                                                   std::bit_cast<jlong>(action.value),
                                                   token));
            auto result = input_ == Input::declared
                              ? declaredLink(env,
                                             value,
                                             child,
                                             callbackBytes_ - sizeof(rgn::RegionalRouteLink),
                                             configuration)
                              : generated::readValue<rgn::RegionalRouteLink>(env, value);
            if (result.status != Status::ready && result.port)
                return rgn::RegionalRouteLink{Status::invalid, {}};
            return result;
        });
}
}
