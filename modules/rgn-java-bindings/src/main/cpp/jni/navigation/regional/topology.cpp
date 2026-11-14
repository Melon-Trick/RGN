// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "topology.h"
#include <rgn/support/quota_resource.h>
#include <bit>
#include "RegionalRouteAnchor.h"
#include "RegionalRouteLink.h"
#include "../../support/query_context.h"

namespace rgn_java::jni::navigation::regional {
using Status = rgn::SearchSourceStatus;
Topology::Topology(JNIEnv& env, jobject source, std::size_t bytes)
    : host_(env, source, false, bytes),
      dispatch_(env, source, "rgn/internal/jni/navigation/regional/NativeRegionCallbacks", 64),
      callbackBytes_(bytes) {
    anchor_ = dispatch_.method(
        env,
        "anchor",
        "(Lrgn/internal/jni/navigation/regional/NativeRegionalWorld$Topology;JJ)Lrgn/internal/jni/navigation/regional/RegionalRouteAnchor;");
    link_ = dispatch_.method(
        env,
        "link",
        "(Lrgn/internal/jni/navigation/regional/NativeRegionalWorld$Topology;JJJJ)Lrgn/internal/jni/navigation/regional/RegionalRouteLink;");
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
                                         return function(env, type, callback, scope.token());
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
        context, [&](JNIEnv& env, jclass type, jobject source, jlong token) {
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
    return query<rgn::RegionalRouteLink>(
        context, [&](JNIEnv& env, jclass type, jobject source, jlong token) {
            const auto value =
                checked(env,
                        env.CallStaticObjectMethod(type,
                                                   link_,
                                                   source,
                                                   std::bit_cast<jlong>(from.value),
                                                   std::bit_cast<jlong>(target.value),
                                                   std::bit_cast<jlong>(action.value),
                                                   token));
            auto result = generated::readValue<rgn::RegionalRouteLink>(env, value);
            if (result.status != Status::ready && result.port)
                return rgn::RegionalRouteLink{Status::invalid, {}};
            return result;
        });
}
}
