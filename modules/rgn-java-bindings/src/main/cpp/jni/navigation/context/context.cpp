// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "context.h"
#include "controls.h"
#include "context_controls.h"
#include "ground_sampler.h"
#include "../../geometry/ground/values.h"
#include "factory_values.h"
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
}
RegistrySelection readRegistries(JNIEnv& env, jobject input) {
    return factory::values::readValue<RegistrySelection>(env, input);
}
jobject buildContext(JNIEnv& env,
                     rgn::NavigationProblem issue,
                     std::uint64_t work,
                     std::size_t conversionPeak,
                     const rgn::NavigationContextStatistics& facts,
                     std::optional<rgn::NavigationContext> value,
                     std::size_t callbackBytes,
                     std::size_t registryBytes) {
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
        std::make_unique<ContextPeer>(
            ContextPeer{std::move(*value), facts, callbackBytes, registryBytes}),
        [&](jlong address) {
            return finish(construct(
                env, "rgn/internal/jni/navigation/context/NativeContext", "(J)V", address));
        });
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
using rgn::NavigationIssue;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_controlsValue(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env, [&] {
        return generated::copyValue(
            *env,
            navigation::ContextControls{sizeof(navigation::ContextPeer),
                                        sizeof(rgn::GroundMovementSettings)
                                            + sizeof(rgn::GroundMovementLimits),
                                        sizeof(rgn::VolumeMovementLimits),
                                        2 * sizeof(rgn::SearchState),
                                        sizeof(rgn::NavigationSourceComposition),
                                        sizeof(rgn::VolumeMovementVariant),
                                        sizeof(rgn::NavigationSourcePort),
                                        sizeof(rgn::NavigationSourceTransfer),
                                        sizeof(std::string_view),
                                        sizeof(rgn::MovementState)});
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_groundValue(JNIEnv* env,
                                                                   jclass,
                                                                   jobject geometry,
                                                                   jobject sampler,
                                                                   jobject source,
                                                                   jobject registries,
                                                                   jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounded(*env, limits), configured(*env, source);
        if (navigation::size(bounded.wide("maximumHandleBytes")) < sizeof(navigation::ContextPeer)
            || navigation::size(configured.wide("maximumSamplerBytes"))
                   < navigation::groundSamplerControlBytes())
            return navigation::buildContext(*env, {NavigationIssue::memoryLimit}, 0, 0, {});
        const auto mesh = readPeer<ground::MeshPeer>(
                              *env, geometry, "rgn/internal/jni/geometry/ground/NativeGroundMesh")
                              .value;
        auto selection = navigation::readRegistries(*env, registries);
        rgn::WorkBudget work(navigation::size(bounded.wide("work")));
        if (!work.consume(1))
            return navigation::buildContext(*env, {NavigationIssue::workLimit}, work.used(), 0, {});
        const auto registryBytes = navigation::completeRegistrySelection(selection);
        auto callback = navigation::captureGroundSampler(*env, sampler);
        Record settings(
            *env,
            configured.object("source", "Lrgn/navigation/profile/NavigationProfile$GroundSource;"));
        rgn::NavigationBuilder builder;
        builder
            .ground(mesh,
                    std::move(callback),
                    {settings.number("edgeSpacing"), settings.number("projectionDistance")},
                    {navigation::size(settings.wide("states")),
                     navigation::size(settings.wide("bytes"))})
            .search(selection.search)
            .repair(selection.repair);
        auto captured = builder.capture({navigation::size(bounded.wide("maximumChoices")),
                                         navigation::size(bounded.wide("maximumDurations")),
                                         navigation::size(bounded.wide("maximumVariants")),
                                         navigation::size(bounded.wide("maximumBytes"))},
                                        work,
                                        *std::pmr::new_delete_resource());
        return navigation::buildContext(*env,
                                        captured.problem,
                                        work.used(),
                                        0,
                                        captured.statistics,
                                        std::move(captured.context),
                                        navigation::groundSamplerControlBytes(),
                                        registryBytes);
    });
}
JNIEXPORT jlong JNICALL Java_rgn_internal_jni_navigation_context_NativeContext_callbackControlValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jlong>(
        *env, [&] { return static_cast<jlong>(navigation::peer(handle).callbackControlBytes); });
}
JNIEXPORT jlong JNICALL Java_rgn_internal_jni_navigation_context_NativeContext_registryControlValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jlong>(
        *env, [&] { return static_cast<jlong>(navigation::peer(handle).registryControlBytes); });
}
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
            return navigation::buildContext(*env, {NavigationIssue::memoryLimit}, 0, 0, {});
        const auto geometryOwner =
            readPeer<volume::VolumePeer>(
                *env, geometry, "rgn/internal/jni/geometry/volume/NativeVolume")
                .value;
        auto selection = navigation::readRegistries(*env, registries);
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
                return navigation::buildContext(
                    *env, {NavigationIssue::memoryLimit}, work.used(), conversion.peak(), {});
            if (!work.consume(static_cast<std::uint64_t>(count)))
                return navigation::buildContext(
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
            const auto registryBytes = navigation::completeRegistrySelection(selection);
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
            return navigation::buildContext(*env,
                                            captured.problem,
                                            work.used(),
                                            conversion.peak(),
                                            captured.statistics,
                                            captured.context,
                                            0,
                                            registryBytes);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return navigation::buildContext(
                *env, {NavigationIssue::memoryLimit}, work.used(), conversion.peak(), {});
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_context_NativeContext_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumHandleBytes) {
    return invoke<jobject>(*env, [&] {
        if (navigation::size(maximumHandleBytes) < sizeof(navigation::ContextPeer))
            return navigation::buildContext(*env, {NavigationIssue::memoryLimit}, 0, 0, {});
        const auto& input = navigation::peer(handle);
        // O(1) real context snapshot; capture statistics describe the source construction.
        // No variants/geometry/registry copy, excluding final-owner retirement costs.
        return navigation::buildContext(*env,
                                        {},
                                        0,
                                        0,
                                        input.capture,
                                        input.value,
                                        input.callbackControlBytes,
                                        input.registryControlBytes);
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
