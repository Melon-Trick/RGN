// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "context.h"
#include "controls.h"
#include "context_controls.h"
#include "ground_sampler.h"
#include "../profile/values.h"
#include "../../geometry/ground/values.h"
#include "factory_values.h"
#include "../../geometry/volume/volume.h"
#include "../../geometry/values.h"
#include "../../movement/model.h"
#include "../../movement/values.h"
#include "../../support/sequence.h"
#include "../../../motion/smoothing/keys.h"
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
rgn::NavigationContextLimits captureLimits(Record& bounded) {
    return {size(bounded.wide("maximumChoices")),
            size(bounded.wide("maximumDurations")),
            size(bounded.wide("maximumVariants")),
            size(bounded.wide("maximumBytes")),
            bounded.flag("copiedInputsOnly") ? rgn::NavigationContextMemory::copiedInputs
                                             : rgn::NavigationContextMemory::wholeContext};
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
                  "(JJJJJJJJ)V",
                  static_cast<jlong>(facts.work),
                  static_cast<jlong>(facts.choices),
                  static_cast<jlong>(facts.durations),
                  static_cast<jlong>(facts.variants),
                  static_cast<jlong>(facts.residentBytes),
                  static_cast<jlong>(facts.peakBytes),
                  static_cast<jlong>(facts.quotaControlBytes),
                  static_cast<jlong>(facts.contextControlBytes));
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
namespace {
rgn::NavigationIssue configurationIssue(rgn::ConfigurationStatus status) noexcept {
    using Status = rgn::ConfigurationStatus;
    using Issue = rgn::NavigationIssue;
    switch (status) {
        case Status::ready:
            return Issue::none;
        case Status::keyLimit:
        case Status::collectionLimit:
        case Status::memoryLimit:
            return Issue::memoryLimit;
        case Status::workLimit:
            return Issue::workLimit;
        case Status::allocationFailure:
            return Issue::allocationFailure;
        case Status::callbackFailure:
            return Issue::callbackFailure;
        default:
            return Issue::invalidSettings;
    }
}
jobject captureDomainContext(JNIEnv& env,
                             rgn::NavigationBuilder& builder,
                             jobject standalone,
                             rgn::NavigationContextLimits caps,
                             rgn::WorkBudget& work,
                             rgn::QuotaResource& conversion,
                             std::size_t callbackBytes,
                             std::size_t registryBytes) {
    using Issue = rgn::NavigationIssue;
    const auto refused = [&](Issue issue) {
        return buildContext(env, {issue}, work.used(), conversion.peak(), {});
    };
    try {
        std::pmr::vector<double> durations(&conversion);
        std::pmr::vector<rgn::MovementChoice> choices(&conversion);
        if (standalone) {
            Record input(env, standalone);
            const auto offered = input.object("choices", "Ljava/util/List;");
            Sequence sequence(env);
            const auto count = sequence.count(offered);
            if (count < 0 || static_cast<std::size_t>(count) > caps.maximumChoices
                || static_cast<std::size_t>(count) > caps.maximumDurations)
                return refused(Issue::memoryLimit);
            const auto size = static_cast<std::size_t>(count);
            if (!work.consume(size))
                return refused(Issue::workLimit);
            // O(M) conversion work and scratch for M ordered choices, plus O(1)
            // shared references per choice. Reserve once so every duration span
            // stays valid until capture copies the table. Configuration,
            // callback/VM and the separate retained capture costs are excluded.
            durations.reserve(size);
            choices.reserve(size);
            for (jint index = 0; index < count; ++index) {
                LocalFrame local(env, 16);
                checked(env, local.valid());
                Record entry(env, sequence.at(offered, index));
                const auto model =
                    readPeer<movement::ModelPeer>(
                        env,
                        entry.object("model", "Lrgn/internal/jni/movement/NativeModel;"),
                        "rgn/internal/jni/movement/NativeModel")
                        .model;
                durations.push_back(entry.number("duration"));
                choices.push_back({model, entry.number("maximumDistance"), {&durations.back(), 1}});
            }
            const auto configuration =
                input.object("configuration",
                             "Lrgn/internal/jni/navigation/context/NativeContext$Configuration;");
            builder
                .configuration(readPeer<rgn::NavigationConfiguration>(
                    env,
                    configuration,
                    "rgn/internal/jni/navigation/context/NativeContext$Configuration"))
                .movements(choices);
        }
        auto captured = builder.capture(caps, work, *std::pmr::new_delete_resource());
        return buildContext(env,
                            captured.problem,
                            work.used(),
                            conversion.peak(),
                            captured.statistics,
                            std::move(captured.context),
                            callbackBytes,
                            registryBytes);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return refused(Issue::memoryLimit);
    }
}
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
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_choiceBytesValue(JNIEnv* env, jclass) {
    return invokeValue<jlong>(*env, [] { return static_cast<jlong>(sizeof(rgn::MovementChoice)); });
}
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_smoothingSelectionBytes(JNIEnv* env,
                                                                               jclass) {
    return invokeValue<jlong>(
        *env, [] { return static_cast<jlong>(rgn_java::standaloneSmoothingSelectionBytes); });
}
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_linearFollowingInputBytes(JNIEnv* env,
                                                                                 jclass) {
    // Fixed logical input originally budgeted by the direct following opening:
    // six scalar settings, twelve limits/counts plus the key length, and
    // three addresses. Key bytes, weights and the optional scalar are separate.
    return invokeValue<jlong>(*env, [] {
        return static_cast<jlong>(6 * sizeof(double) + 13 * sizeof(std::uint64_t)
                                  + 3 * sizeof(void*));
    });
}
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_orientedFollowingInputBytes(JNIEnv* env,
                                                                                   jclass) {
    // Fixed portion of the historic direct opening cap, additional to linear
    // following: common descriptor (2 addresses), axes (3 keys, 6 addresses,
    // 3 scalars and 2 tags), frame and 6 callback addresses, and validation
    // sample/bounds (15 scalars and 1 state ID). Key data and optional values
    // are charged separately. O(1) time/storage; VM and host storage excluded.
    return invokeValue<jlong>(*env, [] {
        return static_cast<jlong>(17 * sizeof(void*) + 6 * sizeof(std::uint64_t)
                                  + 18 * sizeof(double) + 2 * sizeof(std::uint32_t));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_prepareConfigurationValue(
    JNIEnv* env, jclass, jobject setup, jlong bytes, jlong credits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        rgn::WorkBudget work(navigation::size(credits));
        rgn::QuotaResource memory(navigation::size(bytes), *std::pmr::new_delete_resource());
        const auto finish = [&](rgn::ConfigurationStatus issue, jobject owner) {
            return construct(
                *env,
                "rgn/internal/jni/navigation/context/NativeContext$ConfigurationBuild",
                "(Lrgn/support/Status;JJLjava/util/Optional;)V",
                navigation::statusValue(
                    *env, rgn::NavigationProblem{navigation::configurationIssue(issue)}),
                static_cast<jlong>(work.used()),
                static_cast<jlong>(memory.peak()),
                optional(*env, owner));
        };
        try {
            Record input(*env, setup);
            const auto revision =
                movement::readRevision(*env, input.object("revision", "Lrgn/support/Revision;"));
            profile::ConversionCaps limits{navigation::size(input.wide("maximumKeyBytes")),
                                           navigation::size(input.wide("maximumPasses")),
                                           navigation::size(input.wide("maximumWeights"))};
            profile::ValuesReader reader(*env, work, memory, limits);
            const auto settings = reader.settings(input.object(
                "settings", "Lrgn/internal/jni/navigation/profile/NativeProfile$Settings;"));
            auto resolved =
                rgn::NavigationConfigurationBuilder()
                    .common(settings, revision)
                    .requestPolicy({})
                    .resolve(
                        revision,
                        profile::resolution(
                            *env,
                            input.object(
                                "resolution",
                                "Lrgn/internal/jni/navigation/profile/NativeProfile$ResolutionLimits;")),
                        work,
                        *std::pmr::new_delete_resource());
            if (!resolved.configuration)
                return finish(resolved.status, nullptr);
            return publishPeer(
                *env,
                std::make_unique<rgn::NavigationConfiguration>(std::move(*resolved.configuration)),
                [&](jlong handle) {
                    return finish(
                        resolved.status,
                        construct(*env,
                                  "rgn/internal/jni/navigation/context/NativeContext$Configuration",
                                  "(J)V",
                                  handle));
                });
        } catch (const profile::Refusal& failure) {
            return finish(failure.issue, nullptr);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish(rgn::ConfigurationStatus::memoryLimit, nullptr);
        }
    });
}
JNIEXPORT void JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_destroyConfigurationValue(JNIEnv* env,
                                                                                 jclass,
                                                                                 jlong handle) {
    invoke<bool>(*env, [&] {
        delete reinterpret_cast<rgn::NavigationConfiguration*>(static_cast<std::uintptr_t>(handle));
        return true;
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_groundValue(JNIEnv* env,
                                                                   jclass,
                                                                   jobject geometry,
                                                                   jobject sampler,
                                                                   jobject source,
                                                                   jobject registries,
                                                                   jobject limits,
                                                                   jobject standalone) {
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
        rgn::QuotaResource conversion(navigation::size(bounded.wide("inputBytes")),
                                      *std::pmr::new_delete_resource());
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
        return navigation::captureDomainContext(*env,
                                                builder,
                                                standalone,
                                                navigation::captureLimits(bounded),
                                                work,
                                                conversion,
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
                                                                   jobject limits,
                                                                   jobject standalone) {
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
        const auto caps = navigation::captureLimits(bounded);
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
            return navigation::captureDomainContext(
                *env, builder, standalone, caps, work, conversion, 0, registryBytes);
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
