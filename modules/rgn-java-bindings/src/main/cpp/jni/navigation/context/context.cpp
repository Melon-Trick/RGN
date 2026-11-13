// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "context.h"
#include "../search/registry.h"
#include "../../geometry/volume/volume.h"
#include "../../geometry/values.h"
#include "../../support/sequence.h"
#include "rgn_internal_jni_navigation_context_NativeContext.h"
#include <bit>
#include <vector>
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::navigation {
namespace {
ContextPeer& peer(jlong handle) {
    return *reinterpret_cast<ContextPeer*>(static_cast<std::uintptr_t>(handle));
}
jobject build(JNIEnv& env,
              rgn::NavigationProblem issue,
              std::uint64_t work,
              std::size_t conversionPeak,
              const rgn::NavigationContextStatistics& facts,
              std::optional<rgn::NavigationContext> value = {}) {
    reserveLocals(env);
    const auto statistics =
        construct(env,
                  "rgn/internal/jni/navigation/context/NativeContext$Statistics",
                  "(JJJJJJJ)V",
                  static_cast<jlong>(facts.work),
                  static_cast<jlong>(facts.choices),
                  static_cast<jlong>(facts.durations),
                  static_cast<jlong>(facts.variants),
                  static_cast<jlong>(facts.residentBytes),
                  static_cast<jlong>(facts.peakBytes),
                  static_cast<jlong>(facts.quotaControlBytes));
    const auto report = construct(
        env,
        "rgn/internal/jni/navigation/context/NativeContext$Report",
        "(Lrgn/support/Status;Lrgn/internal/jni/navigation/NavigationValues$Problem;JJJLrgn/internal/jni/navigation/context/NativeContext$Statistics;)V",
        statusValue(env, issue),
        problem(env, issue),
        static_cast<jlong>(work),
        static_cast<jlong>(conversionPeak),
        static_cast<jlong>(sizeof(ContextPeer)),
        statistics);
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/navigation/context/NativeContext$Build",
            "(Lrgn/internal/jni/navigation/context/NativeContext$Report;Ljava/util/Optional;)V",
            report,
            optional(env, owner));
    };
    if (!value)
        return finish(nullptr);
    return publishPeer(
        env,
        std::make_unique<ContextPeer>(ContextPeer{std::move(*value), facts}),
        [&](jlong address) {
            return finish(construct(
                env, "rgn/internal/jni/navigation/context/NativeContext", "(J)V", address));
        });
}
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
using rgn::NavigationIssue;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_volumeValue(JNIEnv* env,
                                                                   jclass,
                                                                   jobject geometry,
                                                                   jobject input,
                                                                   jobject source,
                                                                   jobject registries,
                                                                   jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounded(*env, limits);
        if (navigation::size(bounded.wide("maximumHandleBytes")) < sizeof(navigation::ContextPeer))
            return navigation::build(*env, {NavigationIssue::memoryLimit}, 0, 0, {});
        const auto geometryOwner =
            readPeer<volume::VolumePeer>(
                *env, geometry, "rgn/internal/jni/geometry/volume/NativeVolume")
                .value;
        const auto selection = readPeer<navigation::RegistryPeer>(
            *env, registries, "rgn/internal/jni/navigation/search/NativeRegistries");
        rgn::WorkBudget work(navigation::size(bounded.wide("work")));
        rgn::QuotaResource conversion(navigation::size(bounded.wide("inputBytes")),
                                      *std::pmr::new_delete_resource());
        rgn::NavigationContextLimits caps{navigation::size(bounded.wide("maximumChoices")),
                                          navigation::size(bounded.wide("maximumDurations")),
                                          navigation::size(bounded.wide("maximumVariants")),
                                          navigation::size(bounded.wide("maximumBytes"))};
        try {
            Sequence sequence(*env);
            const auto count = sequence.count(input);
            if (count < 0 || static_cast<std::size_t>(count) > caps.maximumVariants)
                return navigation::build(
                    *env, {NavigationIssue::memoryLimit}, work.used(), conversion.peak(), {});
            if (!work.consume(static_cast<std::uint64_t>(count)))
                return navigation::build(
                    *env, {NavigationIssue::workLimit}, work.used(), conversion.peak(), {});
            std::pmr::vector<rgn::VolumeMovementVariant> variants(&conversion);
            variants.reserve(static_cast<std::size_t>(count));
            for (jint index = 0; index < count; ++index) {
                LocalFrame frame(*env, 16);
                checked(*env, frame.valid());
                Record value(*env, sequence.at(input, index));
                variants.push_back(
                    {geometry::vector(*env, value.object("velocity", "Lrgn/geometry/Vec3;")),
                     std::bit_cast<std::uint64_t>(value.wide("hostState"))});
            }
            Record inputSource(*env, source);
            rgn::NavigationBuilder builder;
            builder
                .volume(geometryOwner,
                        variants,
                        {navigation::size(inputSource.wide("bytes")),
                         navigation::size(inputSource.wide("scratchBytes")),
                         navigation::size(inputSource.wide("proposalsPerState"))})
                .search(selection.search)
                .repair(selection.repair);
            const auto captured = builder.capture(caps, work, *std::pmr::new_delete_resource());
            return navigation::build(*env,
                                     captured.problem,
                                     work.used(),
                                     conversion.peak(),
                                     captured.statistics,
                                     captured.context);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return navigation::build(
                *env, {NavigationIssue::memoryLimit}, work.used(), conversion.peak(), {});
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_context_NativeContext_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumHandleBytes) {
    return invoke<jobject>(*env, [&] {
        if (navigation::size(maximumHandleBytes) < sizeof(navigation::ContextPeer))
            return navigation::build(*env, {NavigationIssue::memoryLimit}, 0, 0, {});
        const auto& input = navigation::peer(handle);
        // O(1) real context snapshot; capture statistics describe the source construction.
        // No variants/geometry/registry copy, excluding final-owner retirement costs.
        return navigation::build(*env, {}, 0, 0, input.capture, input.value);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_context_NativeContext_agentValue(
    JNIEnv* env, jclass, jlong handle, jlong body, jlong maximumHandleBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const bool admitted =
            navigation::size(maximumHandleBytes) >= sizeof(navigation::RequestPeer);
        const auto finish = [&](jobject owner) {
            return construct(*env,
                             "rgn/internal/jni/navigation/context/NativeAgentRequest$Build",
                             "(Lrgn/support/Status;JLjava/util/Optional;)V",
                             status(*env, admitted ? "READY" : "MEMORY_LIMIT"),
                             static_cast<jlong>(sizeof(navigation::RequestPeer)),
                             optional(*env, owner));
        };
        if (!admitted)
            return finish(nullptr);
        auto request = navigation::peer(handle).value.agent({std::bit_cast<std::uint64_t>(body)});
        return publishPeer(
            *env,
            std::make_unique<navigation::RequestPeer>(
                navigation::RequestPeer{std::move(request), {}}),
            [&](jlong address) {
                return finish(construct(*env,
                                        "rgn/internal/jni/navigation/context/NativeAgentRequest",
                                        "(J)V",
                                        address));
            });
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_context_NativeContext_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &navigation::peer(handle);
        return true;
    });
}
