// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "profile.h"
#include "controls.h"
#include "profile_controls.h"
#include "profile_statistics.h"
#include "metadata.h"
#include "composition.h"
#include "profile_metadata.h"
#include "values.h"
#include "../values.h"
#include "../../movement/catalogue/selection.h"
#include "../../movement/catalogue/catalogue.h"
#include "../../movement/catalogue/values.h"
#include "../../movement/model.h"
#include "../../movement/values.h"
#include "../../motion/steering/choice.h"
#include "../../support/text.h"
#include "rgn_internal_jni_navigation_profile_NativeProfile.h"
#include <rgn/support/quota_resource.h>
#include <limits>

namespace rgn_java::jni::profile {
rgn::MovementCreation findModel(const rgn::NavigationConfiguration& configuration,
                                std::string_view key,
                                rgn::WorkBudget& work) {
    const auto found = configuration.findMovement(key, work);
    using Source = rgn::SearchSourceStatus;
    using Status = rgn::MovementStatus;
    switch (found.status) {
        case Source::ready:
            return {Status::ready, found.entry->choice().model};
        case Source::unsupported:
            return {Status::unsupported, {}};
        case Source::workLimit:
            return {Status::workLimit, {}};
        case Source::stale:
            return {Status::stale, {}};
        default:
            return {Status::invalidInput, {}};
    }
}
namespace {
namespace catalogue = movement::catalogue;
ProfilePeer& peer(jlong handle) {
    return *reinterpret_cast<ProfilePeer*>(static_cast<std::uintptr_t>(handle));
}
jobject option(JNIEnv& env, Record& value, const char* field) {
    return optionalValue(env, value.object(field, "Ljava/util/Optional;"));
}
ConversionCaps conversionCaps(Record& limits) {
    return {
        size(limits.wide("keyBytes")), size(limits.wide("passes")), size(limits.wide("weights"))};
}
jobject
report(JNIEnv& env, Issue issue, rgn::MovementCatalogueStatus movementIssue, const Facts& facts) {
    // Fixed phase records: O(1) native stack/local references; no retained
    // payload/owner copy. The generated codecs own field order and signatures.
    // VM allocation is outside native PMR counters; copy failures still unwind
    // through the existing build/Call publication and cause protocol.
    const auto stats = generated::copyValue(env,
                                            Statistics{facts.work,
                                                       facts.conversionPeak,
                                                       sizeof(ProfilePeer),
                                                       facts.capture,
                                                       facts.staging,
                                                       facts.tables});
    const auto cause = Call::current()->cause();
    const char* outcome = issue == Issue::movement ? catalogue::statusName(movementIssue)
                                                   : configuration::statusName(issue);
    return construct(
        env,
        "rgn/internal/jni/navigation/profile/NativeProfile$Report",
        "(Lrgn/support/Status;Lrgn/navigation/configuration/ConfigurationIssue;Lrgn/navigation/configuration/MovementRequest$Issue;Ljava/util/Optional;Lrgn/internal/jni/navigation/profile/ProfileStatistics;)V",
        status(env, outcome),
        configuration::issueValue(env, issue),
        catalogue::issueValue(env, movementIssue),
        optional(env, cause),
        stats);
}
jobject build(JNIEnv& env,
              Issue issue,
              rgn::MovementCatalogueStatus movementIssue,
              const Facts& facts,
              std::optional<rgn::NavigationProfile> value = {}) {
    const auto cause = Call::current()->cause();
    if (cause) {
        issue = Issue::callbackFailure;
        value.reset();
    }
    const auto resultReport = report(env, issue, movementIssue, facts);
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/navigation/profile/NativeProfile$Build",
            "(Lrgn/internal/jni/navigation/profile/NativeProfile$Report;Ljava/util/Optional;)V",
            resultReport,
            optional(env, owner));
    };
    const auto result =
        value ? publishPeer(env,
                            std::make_unique<ProfilePeer>(ProfilePeer{std::move(*value), facts}),
                            [&](jlong address) {
                                return finish(
                                    construct(env,
                                              "rgn/internal/jni/navigation/profile/NativeProfile",
                                              "(J)V",
                                              address));
                            })
              : finish(nullptr);
    if (cause)
        Call::current()->resultOwnsCause(cause);
    return result;
}
bool presentLong(JNIEnv& env, Record& input, const char* field) {
    auto value = input.object(field, "Ljava/util/OptionalLong;");
    required(env, value);
    auto type = checked(env, env.FindClass("java/util/OptionalLong"));
    auto method = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    auto result = env.CallBooleanMethod(value, method);
    pending(env);
    env.DeleteLocalRef(type);
    return result;
}
rgn::NavigationOverridePolicy requestedSections(JNIEnv& env, Record& input) {
    // Fixed optional tags only: O(1) time/references. Never decode/copy a denied
    // string, read a collection, capture a source peer or charge its payload.
    return {bool(option(env, input, "strategy")),
            bool(option(env, input, "search")),
            bool(option(env, input, "checks")),
            bool(option(env, input, "sequence")),
            bool(option(env, input, "execution")),
            presentLong(env, input, "maximumPathBytes"),
            bool(option(env, input, "incremental")),
            bool(option(env, input, "steering")),
            bool(option(env, input, "smoothing")),
            bool(option(env, input, "following")),
            bool(option(env, input, "steeringAvoidance")),
            bool(option(env, input, "steeringChoice")),
            bool(option(env, input, "routePreference")),
            bool(option(env, input, "partialRoute"))};
}
Issue textIssue(TextFailure value) {
    switch (value) {
        case TextFailure::invalid:
            return Issue::invalidSettings;
        case TextFailure::workLimit:
            return Issue::workLimit;
        case TextFailure::memoryLimit:
            return Issue::keyLimit;
    }
    return Issue::invalidSettings;
}
const rgn::NavigationConfiguration* configuration(const ProfilePeer& owner, bool repair) {
    if (repair)
        return owner.value.repair ? &*owner.value.repair : nullptr;
    return &owner.value.configuration;
}
void repair(JNIEnv& env,
            jobject source,
            bool common,
            ValuesReader& reader,
            rgn::NavigationProfileBuilder& builder) {
    Record v(env, source);
    auto key = reader.algorithm(v.object("key", "Lrgn/internal/navigation/AlgorithmKey;"),
                                AlgorithmRole::repair);
    rgn::NavigationIncrementalResources resources{size(v.wide("searchScratchBytes")),
                                                  size(v.wide("changedStates"))};
    auto revision = movement::readRevision(env, v.object("revision", "Lrgn/support/Revision;"));
    if (common)
        builder.routing().commonRepair(key, resources, revision);
    else
        builder.routing().repair(key, resources, revision);
}
jobject origins(JNIEnv& env, const rgn::NavigationOrigins& v) {
    const auto list = construct(env, "java/util/ArrayList", "()V");
    const auto type = checked(env, env.FindClass("java/util/ArrayList"));
    const auto add = checked(env, env.GetMethodID(type, "add", "(Ljava/lang/Object;)Z"));
    const std::array<std::pair<const char*, std::optional<rgn::ConfigurationOrigin>>, 14> values{
        {{"STRATEGY", v.strategy},
         {"SEARCH", v.search},
         {"CHECKS", v.checks},
         {"SEQUENCE", v.sequence},
         {"EXECUTION", v.execution},
         {"PATH", v.path},
         {"INCREMENTAL", v.incremental},
         {"STEERING", v.steering},
         {"SMOOTHING", v.smoothing},
         {"FOLLOWING", v.following},
         {"STEERING_AVOIDANCE", v.steeringAvoidance},
         {"STEERING_CHOICE", v.steeringChoice},
         {"ROUTE_PREFERENCE", v.routePreference},
         {"PARTIAL_ROUTE", v.partialRoute}}};
    for (const auto& value : values)
        if (value.second) {
            LocalFrame frame(env, 16);
            if (!frame.valid())
                throw JavaException{};
            auto row = construct(
                env,
                "rgn/internal/jni/navigation/profile/NativeProfile$SectionOrigin",
                "(Lrgn/navigation/configuration/NavigationSections$Section;Lrgn/navigation/configuration/NavigationRequest$Origin;)V",
                enumValue(env,
                          "rgn/navigation/configuration/NavigationSections$Section",
                          value.first,
                          "Lrgn/navigation/configuration/NavigationSections$Section;"),
                origin(env, *value.second));
            env.CallBooleanMethod(list, add, row);
            pending(env);
        }
    env.DeleteLocalRef(type);
    return list;
}
jobject copyMovementConfiguration(JNIEnv& env, const rgn::NavigationConfiguration& config) {
    const auto& provenance = config.movementProvenance();
    // Fixed snapshot: O(1) time, stack and local references in catalogue size,
    // excluding VM allocation. The empty profile view carries no provenance.
    const auto facts = provenance.value_or(
        rgn::MovementConfigurationProvenance{{}, {}, {}, {}, rgn::ConfigurationOrigin::common});
    const auto statistics =
        provenance ? config.movementStatistics() : rgn::MovementConfigurationStatistics{};
    return construct(
        env,
        "rgn/navigation/configuration/MovementRequest$Configuration",
        "(Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Ljava/util/Optional;Lrgn/navigation/configuration/NavigationRequest$Origin;ZJJJJJJ)V",
        movement::revision(env, facts.effective),
        movement::revision(env, facts.catalogue),
        movement::revision(env, facts.profile),
        optional(env, facts.request ? movement::revision(env, *facts.request) : nullptr),
        origin(env, facts.selection),
        jboolean(statistics.sharedTable),
        static_cast<jlong>(statistics.selected),
        static_cast<jlong>(statistics.sharedEntries),
        static_cast<jlong>(statistics.changedEntries),
        static_cast<jlong>(statistics.residentBytes),
        static_cast<jlong>(statistics.peakBytes),
        static_cast<jlong>(statistics.quotaControlBytes));
}
jobject movementConfiguration(JNIEnv& env, const rgn::NavigationConfiguration& config) {
    return optional(env,
                    config.movementProvenance() ? copyMovementConfiguration(env, config) : nullptr);
}
jobject navigationConfiguration(JNIEnv& env, const rgn::NavigationConfiguration& config) {
    const auto& p = config.provenance();
    const auto& v = config.values();
    const auto& origins = config.origins();
    // Fixed facts: O(1) time/stack/local references, independent of movement,
    // weight, key or guard counts. Shared payload and VM/allocator costs excluded.
    // The original configuration supplies sharing/provenance; no table inspection.
    return construct(
        env,
        "rgn/navigation/configuration/NavigationRequest$Configuration",
        "(Lrgn/support/Revision;Lrgn/support/Revision;Ljava/util/Optional;Ljava/util/Optional;Lrgn/navigation/configuration/NavigationRequest$Origin;Lrgn/navigation/configuration/NavigationRequest$Origin;Lrgn/navigation/configuration/NavigationRequest$Search;JJZZ)V",
        movement::revision(env, p.effective),
        movement::revision(env, p.common),
        optional(env, p.profile ? movement::revision(env, *p.profile) : nullptr),
        optional(env, p.request ? movement::revision(env, *p.request) : nullptr),
        origin(env, origins.search),
        origin(env, origins.path),
        construct(env,
                  "rgn/navigation/configuration/NavigationRequest$Search",
                  "(JJJ)V",
                  static_cast<jlong>(v.search.maximumStates),
                  static_cast<jlong>(v.search.maximumQueuedEntries),
                  static_cast<jlong>(v.search.maximumBytes)),
        static_cast<jlong>(v.maximumPathBytes),
        static_cast<jlong>(config.movementStatistics().sharedEntries),
        jboolean(config.movementStatistics().sharedTable),
        jboolean(config.followingStatistics().sharedTable));
}
jobject info(JNIEnv& env, const ProfilePeer& owner, const rgn::NavigationConfiguration& config) {
    const auto& p = config.provenance();
    const auto lineage = construct(
        env,
        "rgn/internal/jni/navigation/profile/NativeProfile$Lineage",
        "(Lrgn/support/Revision;Lrgn/support/Revision;Ljava/util/Optional;Ljava/util/Optional;)V",
        movement::revision(env, p.effective),
        movement::revision(env, p.common),
        optional(env, p.profile ? movement::revision(env, *p.profile) : nullptr),
        optional(env, p.request ? movement::revision(env, *p.request) : nullptr));
    return construct(
        env,
        "rgn/internal/jni/navigation/profile/NativeProfile$Info",
        "(Lrgn/internal/jni/navigation/profile/NativeProfile$Values;Ljava/util/List;Lrgn/internal/jni/navigation/profile/NativeProfile$Lineage;JZLrgn/internal/jni/navigation/profile/NativeProfile$Policy;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Lrgn/navigation/configuration/NavigationSections$FollowingStatistics;)V",
        settingsValue(env, config.values()),
        origins(env, config.origins()),
        lineage,
        static_cast<jlong>(config.movements().size()),
        jboolean(config.hasMovements()),
        policy(env, config.requestPolicy()),
        optional(env,
                 owner.value.externalRequestPolicy ? policy(env, *owner.value.externalRequestPolicy)
                                                   : nullptr),
        optional(env,
                 owner.value.repairProvenance ? origin(env, owner.value.repairProvenance->origin)
                                              : nullptr),
        optional(env,
                 owner.value.repairProvenance
                     ? movement::revision(env, owner.value.repairProvenance->revision)
                     : nullptr),
        optional(env,
                 config.movementRequestPolicy()
                     ? construct(env,
                                 "rgn/navigation/configuration/MovementRequest$Policy",
                                 "(ZZZ)V",
                                 jboolean(config.movementRequestPolicy()->selection),
                                 jboolean(config.movementRequestPolicy()->objective),
                                 jboolean(config.movementRequestPolicy()->generation))
                     : nullptr),
        movementConfiguration(env, config),
        construct(env,
                  "rgn/navigation/configuration/NavigationSections$FollowingStatistics",
                  "(JJJJZ)V",
                  static_cast<jlong>(config.followingStatistics().candidates),
                  static_cast<jlong>(config.followingStatistics().residentBytes),
                  static_cast<jlong>(config.followingStatistics().peakBytes),
                  static_cast<jlong>(config.followingStatistics().quotaControlBytes),
                  jboolean(config.followingStatistics().sharedTable)));
}
jobject readResult(JNIEnv& env, const char* outcome, std::uint64_t work, jobject value = nullptr) {
    return construct(env,
                     "rgn/internal/jni/navigation/profile/NativeProfile$Read",
                     "(Lrgn/support/Status;Ljava/util/Optional;J)V",
                     status(env, outcome),
                     optional(env, value),
                     static_cast<jlong>(work));
}
jobject movementResult(JNIEnv& env,
                       const char* outcome,
                       std::uint64_t work,
                       std::size_t bytes,
                       jobject value = nullptr) {
    return construct(env,
                     "rgn/navigation/profile/NavigationProfile$MovementRead",
                     "(Lrgn/support/Status;Ljava/util/Optional;JJ)V",
                     status(env, outcome),
                     optional(env, value),
                     static_cast<jlong>(work),
                     static_cast<jlong>(bytes));
}
}
}
using namespace rgn_java::jni;
namespace profile = rgn_java::jni::profile;
namespace movement = rgn_java::jni::movement;
namespace catalogue = rgn_java::jni::movement::catalogue;
namespace steering = rgn_java::jni::steering;

namespace {
jobject createProfile(JNIEnv* env,
                      jobject source,
                      jobject configuredLimits,
                      jobject setup,
                      jlong maximumSelectionBytes,
                      jobject catalogueInput = nullptr) {
    return invoke<jobject>(*env, [&] {
        Record limits(*env, configuredLimits);
        rgn::WorkBudget work(profile::size(limits.wide("work")));
        profile::Facts facts;
        if (profile::size(limits.wide("maximumHandleBytes")) < sizeof(profile::ProfilePeer))
            return profile::build(
                *env, profile::Issue::memoryLimit, rgn::MovementCatalogueStatus::ready, facts);
        Record conversion(
            *env,
            limits.object("conversion",
                          "Lrgn/internal/jni/navigation/profile/NativeProfile$ConversionLimits;"));
        const auto conversionBytes = profile::size(conversion.wide("bytes"));
        rgn::QuotaResource memory(conversionBytes, *std::pmr::new_delete_resource());
        profile::Issue issue = profile::Issue::ready;
        auto movementIssue = rgn::MovementCatalogueStatus::ready;
        std::optional<rgn::NavigationProfile> result;
        try {
            profile::charge(work, 1);
            // The operation's root frame owns any saved host cause. Item loops
            // have their own bounded frames; never pop the cause before report.
            checked(*env,
                    env->EnsureLocalCapacity(512) == JNI_OK ? jboolean{true} : jboolean{false});
            auto caps = profile::conversionCaps(conversion);
            caps.corridorControlBytes = conversionBytes;
            Record input(*env, source);
            Record capture(
                *env,
                limits.object("capture",
                              "Lrgn/navigation/profile/ProfileComposition$CaptureLimits;"));
            std::optional<rgn::MovementSelection> selection;
            const auto existing = profile::option(*env, input, "selection");
            std::optional<rgn::MovementCatalogue> builtCatalogue;
            if (catalogueInput) {
                profile::require(!setup && !existing);
                Record declaration(*env, catalogueInput);
                Record quotas(
                    *env,
                    declaration.object("limits",
                                       "Lrgn/navigation/profile/NavigationProfile$SetupLimits;"));
                const auto version = movement::readRevision(
                    *env, declaration.object("revision", "Lrgn/support/Revision;"));
                auto built =
                    catalogue::captureCatalogue(*env,
                                                {},
                                                version,
                                                declaration.object("entries", "Ljava/util/List;"),
                                                nullptr,
                                                {profile::size(quotas.wide("entries")),
                                                 profile::size(quotas.wide("keyBytes")),
                                                 profile::size(quotas.wide("entries")),
                                                 profile::size(quotas.wide("catalogueBytes"))},
                                                work,
                                                memory);
                movementIssue = built.status;
                profile::require(built.catalogue.has_value(), profile::Issue::movement);
                builtCatalogue = std::move(built.catalogue);
                auto captured = catalogue::captureSelection(
                    *env,
                    *builtCatalogue,
                    declaration.object("keys", "Ljava/util/List;"),
                    declaration.object("patches", "Ljava/util/List;"),
                    {std::min(profile::size(quotas.wide("entries")),
                              profile::size(capture.wide("maximumMovementItems"))),
                     std::min(profile::size(quotas.wide("keyBytes")),
                              profile::size(capture.wide("maximumKeyBytes"))),
                     profile::size(capture.wide("maximumDurations")),
                     profile::size(quotas.wide("selectionBytes"))},
                    work,
                    memory);
                profile::require(captured.status == profile::Issue::ready, captured.status);
                selection = std::move(captured.selection);
            }
            if (setup) {
                profile::require(!existing);
                Record data(*env, setup);
                const auto& directory =
                    readPeer<catalogue::Peer>(
                        *env,
                        data.object("catalogue",
                                    "Lrgn/internal/jni/movement/catalogue/NativeCatalogue;"),
                        "rgn/internal/jni/movement/catalogue/NativeCatalogue")
                        .value;
                // M items/K bytes/D durations: reuse the sole native converter.
                // Its O(M+K+D) work and bounded PMR peak debit THIS operation,
                // before configuration capture/staging/resolution. No JNI
                // SelectionPeer or renewed grant. Retained snapshot bytes use
                // the caller's explicit cap; VM/shared/allocator costs excluded.
                auto captured = catalogue::captureSelection(
                    *env,
                    directory,
                    data.object("keys", "Ljava/util/List;"),
                    data.object("patches", "Ljava/util/List;"),
                    {profile::size(capture.wide("maximumMovementItems")),
                     profile::size(capture.wide("maximumKeyBytes")),
                     profile::size(capture.wide("maximumDurations")),
                     profile::size(maximumSelectionBytes)},
                    work,
                    memory);
                profile::require(captured.status == profile::Issue::ready, captured.status);
                selection = std::move(captured.selection);
            }

            Record revisions(
                *env,
                input.object("revisions", "Lrgn/navigation/profile/ProfileComposition$Revisions;"));
            const auto commonRevision =
                movement::readRevision(*env, revisions.object("common", "Lrgn/support/Revision;"));
            const auto profileRevision =
                movement::readRevision(*env, revisions.object("profile", "Lrgn/support/Revision;"));
            const auto effectiveRevision = movement::readRevision(
                *env, revisions.object("effective", "Lrgn/support/Revision;"));
            const auto localKeys = [&](const char* name) -> std::optional<std::size_t> {
                if (const auto value = profile::option(*env, input, name)) {
                    Record local(*env, value);
                    return profile::size(local.wide("maximumKeyBytes"));
                }
                return {};
            };
            profile::ValuesReader commonReader(*env, work, memory, caps),
                commonOverridesReader(*env, work, memory, caps, localKeys("commonLimits")),
                profileReader(*env, work, memory, caps, localKeys("profileLimits")),
                compositionReader(*env, work, memory, caps);
            auto common = commonReader.settings(input.object(
                "common", "Lrgn/internal/jni/navigation/profile/NativeProfile$Settings;"));
            if (const auto value = profile::option(*env, input, "commonOverrides"))
                profile::completeCommon(common, commonOverridesReader.overrides(value));
            const auto selected = profileReader.overrides(input.object(
                "profile", "Lrgn/internal/jni/navigation/profile/NativeProfile$Overrides;"));
            const auto internal = profile::policy(
                *env,
                input.object("internalPolicy",
                             "Lrgn/internal/jni/navigation/profile/NativeProfile$Policy;"));
            const auto composition = profile::option(*env, input, "composition");
            rgn::NavigationConfigurationBuilder builder;
            builder.common(common, commonRevision).requestPolicy(internal);
            // A simple profile supplies one common revision. An empty patch at
            // that same revision adds no provenance layer. Explicit composition
            // or a separate revision still owns its profile layer.
            if (composition || commonRevision != profileRevision
                || !rgn::NavigationOverridePolicy{}.permits(selected))
                builder.profile(selected, profileRevision);
            if (!setup && !catalogueInput && existing)
                selection =
                    readPeer<catalogue::SelectionPeer>(
                        *env, existing, "rgn/internal/jni/movement/catalogue/NativeSelection")
                        .value;
            if (selection)
                selection->configure(builder, profileRevision);
            if (const auto value = profile::option(*env, input, "movementPolicy")) {
                Record movementPolicy(*env, value);
                builder.movementRequestPolicy({movementPolicy.flag("selection"),
                                               movementPolicy.flag("objective"),
                                               movementPolicy.flag("generation")});
            }
            auto captured = builder.capture({profile::size(capture.wide("maximumKeyBytes")),
                                             profile::size(capture.wide("maximumPasses")),
                                             profile::size(capture.wide("maximumWeights")),
                                             profile::size(capture.wide("maximumMovementItems")),
                                             profile::size(capture.wide("maximumDurations")),
                                             profile::size(capture.wide("maximumBytes")),
                                             limits.flag("copiedInputsOnly")
                                                 ? rgn::NavigationCaptureMemory::copiedInputs
                                                 : rgn::NavigationCaptureMemory::wholeCapture},
                                            work,
                                            *std::pmr::new_delete_resource());
            facts.capture = captured.statistics;
            issue = captured.status;
            if (captured.input) {
                Record staging(
                    *env,
                    limits.object("staging",
                                  "Lrgn/navigation/profile/ProfileComposition$StagingLimits;"));
                rgn::NavigationProfileBuilder composed(
                    std::move(*captured.input),
                    profileRevision,
                    effectiveRevision,
                    {profile::size(staging.wide("maximumKeyBytes")),
                     profile::size(staging.wide("maximumPasses")),
                     profile::size(staging.wide("maximumBytes")),
                     profile::size(staging.wide("maximumFollowingWeights"))},
                    work,
                    *std::pmr::new_delete_resource());
                const auto checkSetup = [&] {
                    facts.staging = composed.compositionStatistics();
                    profile::require(composed.status() == profile::Issue::ready, composed.status());
                };
                checkSetup();
                if (const auto value = profile::option(*env, input, "externalPolicy"))
                    composed.externalRequestPolicy(profile::policy(*env, value));
                if (const auto value = profile::option(*env, input, "commonRepair")) {
                    profile::repair(*env, value, true, commonReader, composed);
                    checkSetup();
                }
                if (const auto value = profile::option(*env, input, "repair")) {
                    profile::repair(*env, value, false, profileReader, composed);
                    checkSetup();
                }
                if (composition) {
                    auto declarations = compositionReader.overrides(composition);
                    profile::compose(composed, std::move(declarations));
                    checkSetup();
                }
                auto built = composed.build(
                    profile::resolution(
                        *env,
                        limits.object(
                            "resolution",
                            "Lrgn/internal/jni/navigation/profile/NativeProfile$ResolutionLimits;")),
                    work,
                    *std::pmr::new_delete_resource());
                facts.staging = composed.compositionStatistics();
                issue = built.status;
                movementIssue = built.movementIssue;
                if (built.profile) {
                    facts.tables = built.memory;
                    result = std::move(built.profile);
                }
            }
        } catch (const catalogue::Refusal& failure) {
            issue = profile::Issue::movement;
            movementIssue = failure.kind;
        } catch (const profile::Refusal& failure) {
            issue = failure.issue;
        } catch (const TextError& failure) {
            issue = profile::textIssue(failure.failure);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            issue = profile::Issue::memoryLimit;
        } catch (const std::bad_alloc&) {
            pending(*env);
            issue = profile::Issue::allocationFailure;
        }
        facts.work = work.used();
        facts.conversionPeak = memory.peak();
        return profile::build(*env, issue, movementIssue, facts, std::move(result));
    });
}
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_profile_NativeProfile_controlsValue(JNIEnv* env, jclass) {
    using namespace rgn_java::jni;
    return invokeValue<jobject>(*env, [&] {
        // One common declaration and one profile override. Only explicit
        // composition has both common overrides and a staged composition.
        // O(1) control measurement, excluding variable strings and tables.
        constexpr auto simpleSetupBytes =
            sizeof(rgn::NavigationSettings) + sizeof(rgn::NavigationOverrides)
            + sizeof(rgn::NavigationResolutionLimits) + sizeof(rgn::NavigationCaptureLimits)
            + 3 * sizeof(rgn::SourceRevision);
        return generated::copyValue(*env,
                                    profile::Controls{sizeof(profile::ProfilePeer),
                                                      sizeof(std::string_view),
                                                      simpleSetupBytes
                                                          + 2 * sizeof(rgn::NavigationOverrides)
                                                          + sizeof(rgn::NavigationCompositionLimits)
                                                          + sizeof(profile::ProfilePeer)
                                                          + 2 * sizeof(std::array<std::size_t, 3>),
                                                      simpleSetupBytes,
                                                      sizeof(rgn::MovementCatalogueInput)});
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_profile_NativeProfile_createValue(
    JNIEnv* env, jclass, jobject source, jobject configuredLimits) {
    return createProfile(env, source, configuredLimits, nullptr, 0);
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_profile_NativeProfile_followingWorldIssueValue(
    JNIEnv* env, jclass, jlong handle, jobject frame, jboolean session) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = profile::peer(handle);
        // Selecting the resolved configuration takes O(1) time and space.
        // Refuse a missing session configuration before reading the frame,
        // reserving opening credits or building any geometry.
        if (session && !owner.value.repair)
            return navigation::statusValue(
                *env, rgn::NavigationProblem{rgn::NavigationIssue::unsupported});
        const auto& settings = (session ? *owner.value.repair : owner.value.configuration).values();
        const auto declared = frame ? movement::readRevision(*env, frame) : rgn::SourceRevision{};
        // A SessionBinding supplies both a live frame and the separate snapshot sampler.
        return navigation::statusValue(
            *env,
            rgn::NavigationProblem{rgn::followingWorldIssue(
                rgn::requiredFollowingFrame(settings), declared, !session || frame)});
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_profile_NativeProfile_checkAnchorsValue(
    JNIEnv* env, jclass, jobject checks) {
    using namespace rgn_java::jni;
    // Run the synchronous host validator under the shared owner call guard.
    // O(1) local references and no retained callback.
    invoke<bool>(*env, [&] {
        const auto type = checked(*env, env->FindClass("java/lang/Runnable"));
        const auto run = checked(*env, env->GetMethodID(type, "run", "()V"));
        env->CallVoidMethod(checks, run);
        pending(*env);
        return true;
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_profile_NativeProfile_createCatalogueValue(
    JNIEnv* env, jclass, jobject source, jobject catalogue, jobject limits) {
    return createProfile(env, source, limits, nullptr, 0, catalogue);
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_profile_NativeProfile_metadataValue(
    JNIEnv* env, jclass, jlong handle) {
    using namespace rgn_java::jni;
    return invoke<jobject>(*env, [&] {
        const auto& value = profile::peer(handle).value;
        const auto& settings = value.configuration.values();
        // Fixed native metadata, O(1) time/stack/local refs; no variable key/choice/table copy.
        // Shared configuration payload, VM allocation and allocator controls are separate.
        return generated::copyValue(
            *env,
            profile::Metadata{rgn::allowsRoutingDomain(settings.routingDomains,
                                                       rgn::NavigationSourceDomain::ground),
                              rgn::allowsRoutingDomain(settings.routingDomains,
                                                       rgn::NavigationSourceDomain::volume),
                              value.repairProvenance});
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_profile_NativeProfile_createSetupValue(JNIEnv* env,
                                                                        jclass,
                                                                        jobject source,
                                                                        jobject setup,
                                                                        jlong maximumSelectionBytes,
                                                                        jobject configuredLimits) {
    return createProfile(env, source, configuredLimits, setup, maximumSelectionBytes);
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_profile_NativeProfile_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumHandleBytes) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = profile::peer(handle);
        if (profile::size(maximumHandleBytes) < sizeof(profile::ProfilePeer))
            return profile::build(
                *env, profile::Issue::memoryLimit, rgn::MovementCatalogueStatus::ready, {});
        return profile::build(*env,
                              profile::Issue::ready,
                              rgn::MovementCatalogueStatus::ready,
                              owner.facts,
                              owner.value);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_profile_NativeProfile_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        return profile::report(*env,
                               profile::Issue::ready,
                               rgn::MovementCatalogueStatus::ready,
                               profile::peer(handle).facts);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_profile_NativeProfile_navigationConfigurationValue(
    JNIEnv* env, jclass, jlong handle, jboolean repair) {
    return invoke<jobject>(*env, [&] {
        const auto config = profile::configuration(profile::peer(handle), repair);
        return optional(*env, config ? profile::navigationConfiguration(*env, *config) : nullptr);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_profile_NativeProfile_requestValue(
    JNIEnv* env, jclass, jlong handle, jobject source, jobject configuredLimits) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = profile::peer(handle);
        Record limits(*env, configuredLimits);
        rgn::WorkBudget work(profile::size(limits.wide("work")));
        profile::Facts facts;
        if (profile::size(limits.wide("maximumHandleBytes")) < sizeof(profile::ProfilePeer))
            return profile::build(
                *env, profile::Issue::memoryLimit, rgn::MovementCatalogueStatus::ready, facts);
        Record conversion(
            *env,
            limits.object("conversion",
                          "Lrgn/internal/jni/navigation/profile/NativeProfile$ConversionLimits;"));
        const auto conversionBytes = profile::size(conversion.wide("bytes"));
        rgn::QuotaResource memory(conversionBytes, *std::pmr::new_delete_resource());
        profile::Issue issue = profile::Issue::ready;
        auto movementIssue = rgn::MovementCatalogueStatus::ready;
        std::optional<rgn::NavigationProfile> result;
        try {
            // The operation's root frame owns any saved host cause. Item loops
            // have their own bounded frames; never pop the cause before report.
            checked(*env,
                    env->EnsureLocalCapacity(512) == JNI_OK ? jboolean{true} : jboolean{false});
            Record input(*env, source);
            const auto revision =
                movement::readRevision(*env, input.object("revision", "Lrgn/support/Revision;"));
            auto caps = profile::conversionCaps(conversion);
            caps.corridorControlBytes = conversionBytes;
            profile::ValuesReader reader(*env, work, memory, caps);
            std::optional<rgn::NavigationRepairRequest> repair;
            jobject repairSettings = nullptr;
            if (const auto value = profile::option(*env, input, "repair")) {
                Record row(*env, value);
                repair = rgn::NavigationRepairRequest{
                    movement::readRevision(*env, row.object("revision", "Lrgn/support/Revision;")),
                    {}};
                repairSettings = profile::option(*env, row, "settings");
            }
            const auto rawChanges = input.object(
                "configuration", "Lrgn/internal/jni/navigation/profile/NativeProfile$Overrides;");
            Record tags(*env, rawChanges);
            const auto requested = profile::requestedSections(*env, tags);
            profile::require(owner.value.validRequestRevisions(
                                 revision, repair ? std::optional{repair->revision} : std::nullopt)
                             && !requested.incremental);
            if (owner.value.externalRequestPolicy) {
                profile::require(owner.value.permitsRequest(requested)
                                     && !profile::option(*env, tags, "domains")
                                     && (!repairSettings
                                         || owner.value.permitsRequest(
                                             rgn::NavigationOverridePolicy{.incremental = true})),
                                 profile::Issue::forbiddenOverride);
            }
            std::string repairKey;
            if (repairSettings) {
                Record selected(*env, repairSettings);
                repairKey = reader.algorithm(
                    selected.object("key", "Lrgn/internal/navigation/AlgorithmKey;"),
                    profile::AlgorithmRole::repair);
                repair->settings =
                    rgn::NavigationRepairOverride{repairKey,
                                                  {profile::size(selected.wide("scratchBytes")),
                                                   profile::size(selected.wide("changedStates"))}};
            }
            const auto changes = reader.overrides(rawChanges);
            const auto resolvedLimits = profile::resolution(
                *env,
                limits.object(
                    "resolution",
                    "Lrgn/internal/jni/navigation/profile/NativeProfile$ResolutionLimits;"));
            std::optional<rgn::MovementSelection> selection;
            std::optional<rgn::MovementRequestOverrides> movements;
            std::optional<catalogue::RequestValues> movementData;
            const auto data = profile::option(*env, input, "movementData");
            profile::require(
                !data
                || (!profile::option(*env, input, "movements") && !input.flag("replaceKeys")));
            if (const auto value = profile::option(*env, input, "movements")) {
                selection = readPeer<catalogue::SelectionPeer>(
                                *env, value, "rgn/internal/jni/movement/catalogue/NativeSelection")
                                .value;
                movements = rgn::MovementRequestOverrides{
                    input.flag("replaceKeys") ? std::optional{selection->keys()} : std::nullopt,
                    selection->overrides()};
            } else
                profile::require(!input.flag("replaceKeys"));
            if (data) {
                movementData.emplace(memory);
                movementData->read(*env,
                                   data,
                                   resolvedLimits.movements.maximumEntries,
                                   resolvedLimits.movements.maximumKeyBytes,
                                   caps.keys,
                                   resolvedLimits.movements.maximumDurations,
                                   work,
                                   memory);
                movements = movementData->view();
            }
            auto built =
                owner.value.request({changes, revision, repair, movements ? &*movements : nullptr},
                                    resolvedLimits,
                                    work,
                                    *std::pmr::new_delete_resource());
            issue = built.status;
            movementIssue = built.movementIssue;
            if (built.profile) {
                facts.tables = built.memory;
                result = std::move(built.profile);
            }
        } catch (const catalogue::Refusal& failure) {
            issue = profile::Issue::movement;
            movementIssue = failure.kind;
        } catch (const profile::Refusal& failure) {
            issue = failure.issue;
        } catch (const TextError& failure) {
            issue = profile::textIssue(failure.failure);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            issue = profile::Issue::memoryLimit;
        } catch (const std::bad_alloc&) {
            pending(*env);
            issue = profile::Issue::allocationFailure;
        }
        facts.work = work.used();
        facts.conversionPeak = memory.peak();
        return profile::build(*env, issue, movementIssue, facts, std::move(result));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_profile_NativeProfile_inspectMovementConfigurationValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        return profile::copyMovementConfiguration(*env, profile::peer(handle).value.configuration);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_profile_NativeProfile_movementConfigurationValue(JNIEnv* env,
                                                                                  jclass,
                                                                                  jlong handle,
                                                                                  jboolean repair) {
    return invoke<jobject>(*env, [&] {
        const auto config = profile::configuration(profile::peer(handle), repair);
        return config ? profile::movementConfiguration(*env, *config) : optional(*env, nullptr);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_profile_NativeProfile_findMovementValue(JNIEnv* env,
                                                                         jclass,
                                                                         jlong handle,
                                                                         jstring key,
                                                                         jboolean repair,
                                                                         jlong maximumWork,
                                                                         jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounds(*env, limits);
        catalogue::Projection projection{catalogue::size(bounds.wide("maximumWireBytes"))};
        rgn::WorkBudget work(catalogue::size(maximumWork));
        const auto finish = [&](const char* outcome, jobject entry = nullptr) {
            return construct(*env,
                             "rgn/navigation/profile/NavigationProfile$MovementLookup",
                             "(Lrgn/support/Status;Ljava/util/Optional;JJ)V",
                             status(*env, outcome),
                             optional(*env, entry),
                             static_cast<jlong>(work.used()),
                             static_cast<jlong>(projection.bytes));
        };
        const auto* config = profile::configuration(profile::peer(handle), repair);
        if (!config)
            return finish("ABSENT");
        if (!projection.reserve(sizeof(std::uint64_t)) || !catalogue::beginEntryRead(projection))
            return finish("MEMORY_LIMIT");
        try {
            const auto maximumKey = catalogue::size(bounds.wide("maximumKeyBytes"));
            const auto maximumDurations = catalogue::size(bounds.wide("maximumDurations"));
            const auto inputLimit = std::min(maximumKey, projection.remaining());
            rgn::QuotaResource memory(inputLimit, *std::pmr::new_delete_resource());
            const auto name = readText(*env, key, inputLimit, &work, memory);
            if (name.empty())
                return finish("INVALID");
            projection.reserve(name.size());
            const auto found = config->findMovement({name.data(), name.size()}, work);
            using Status = rgn::SearchSourceStatus;
            switch (found.status) {
                case Status::ready: {
                    const auto copied = catalogue::copyEntry(
                        *env, *found.entry, maximumKey, maximumDurations, projection, &work);
                    return finish("READY", copied);
                }
                case Status::unsupported:
                    return finish("UNSUPPORTED");
                case Status::stale:
                    return finish("STALE");
                case Status::workLimit:
                    return finish("WORK_LIMIT");
                default:
                    return finish("INVALID");
            }
        } catch (const catalogue::Refusal& refusal) {
            return finish(catalogue::statusName(refusal.kind));
        } catch (const TextError& refusal) {
            return finish(refusal.failure == TextFailure::memoryLimit ? "MEMORY_LIMIT"
                          : refusal.failure == TextFailure::workLimit ? "WORK_LIMIT"
                                                                      : "INVALID");
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish("MEMORY_LIMIT");
        } catch (const std::bad_alloc&) {
            return finish("ALLOCATION_FAILURE");
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_profile_NativeProfile_sectionsPlanValue(
    JNIEnv* env, jclass, jlong handle, jobject configuredLimits) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = profile::peer(handle);
        Record limits(*env, configuredLimits);
        Record movement(
            *env,
            limits.object("movement", "Lrgn/navigation/configuration/MovementRequest$Limits;"));
        Record navigation(
            *env,
            movement.object("navigation",
                            "Lrgn/navigation/configuration/NavigationRequest$Limits;"));
        profile::SectionReportUsage used;
        auto issue = profile::Issue::ready;
        try {
            used = profile::inspectSections(
                owner.value,
                {profile::size(limits.wide("maximumReportBytes")),
                 profile::size(navigation.wide("strategyKeyBytes")),
                 profile::size(limits.wide("maximumSmoothingPasses")),
                 profile::size(navigation.wide("followingCandidates")),
                 profile::size(limits.wide("maximumSteeringInspectionWork"))});
        } catch (const profile::Refusal& failure) {
            issue = failure.issue;
        }
        return construct(*env,
                         "rgn/internal/jni/navigation/profile/NativeProfile$SectionsPlan",
                         "(Lrgn/support/Status;JJJ)V",
                         status(*env, configuration::statusName(issue)),
                         static_cast<jlong>(used.bytes),
                         static_cast<jlong>(used.valuesWork),
                         static_cast<jlong>(used.steeringWork));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_profile_NativeProfile_readValue(
    JNIEnv* env, jclass, jlong handle, jboolean repair, jobject configuredLimits) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = profile::peer(handle);
        const auto config = profile::configuration(owner, repair);
        if (!config)
            return profile::readResult(*env, "ABSENT", 0);
        Record limits(*env, configuredLimits);
        rgn::WorkBudget work(profile::size(limits.wide("work")));
        try {
            profile::inspectLimits(config->values(), profile::conversionCaps(limits), work);
            LocalFrame frame(*env, 256);
            if (!frame.valid())
                throw JavaException{};
            return frame.pop(profile::readResult(
                *env, "READY", work.used(), profile::info(*env, owner, *config)));
        } catch (const profile::Refusal& failure) {
            return profile::readResult(*env, configuration::statusName(failure.issue), work.used());
        }
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_profile_NativeProfile_movementAtValue(JNIEnv* env,
                                                                       jclass,
                                                                       jlong handle,
                                                                       jlong index,
                                                                       jboolean repair,
                                                                       jlong maximumWork,
                                                                       jobject limits) {
    return invoke<jobject>(*env, [&] {
        const auto config = profile::configuration(profile::peer(handle), repair);
        if (!config || index < 0 || static_cast<std::uint64_t>(index) >= config->movements().size())
            return profile::movementResult(*env, "ABSENT", 0, 0);
        navigation::reserveLocals(*env);
        Record bounds(*env, limits);
        catalogue::Projection projection{catalogue::size(bounds.wide("maximumWireBytes"))};
        rgn::WorkBudget work(catalogue::size(maximumWork));
        const auto finish = [&](const char* outcome, jobject entry = nullptr) {
            return profile::movementResult(*env, outcome, work.used(), projection.bytes, entry);
        };
        if (!projection.reserve(sizeof(std::uint64_t) + sizeof(rgn::MovementOrigins))
            || !catalogue::beginEntryRead(projection))
            return finish("MEMORY_LIMIT");
        if (!work.consume(1))
            return finish("WORK_LIMIT");
        // One indexed access and three fixed origins in O(1) time and stack.
        // The shared projector charges/copies only the K key bytes and D durations.
        // JNI/allocator costs and the shared table are outside the output cap.
        const auto& row = config->movements()[static_cast<std::size_t>(index)];
        try {
            const auto entry =
                catalogue::copyEntry(*env,
                                     *row.entry,
                                     catalogue::size(bounds.wide("maximumKeyBytes")),
                                     catalogue::size(bounds.wide("maximumDurations")),
                                     projection,
                                     &work);
            return finish(
                "READY",
                construct(
                    *env,
                    "rgn/navigation/profile/NavigationProfile$MovementInfo",
                    "(Lrgn/movement/catalogue/MovementCatalogue$EntryInfo;Lrgn/navigation/configuration/NavigationRequest$Origin;Lrgn/navigation/configuration/NavigationRequest$Origin;Lrgn/navigation/configuration/NavigationRequest$Origin;)V",
                    entry,
                    profile::origin(*env, row.origins.definition),
                    profile::origin(*env, row.origins.objective),
                    profile::origin(*env, row.origins.generation)));
        } catch (const catalogue::Refusal& refusal) {
            return finish(catalogue::statusName(refusal.kind));
        } catch (const std::bad_alloc&) {
            return finish("ALLOCATION_FAILURE");
        }
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_profile_NativeProfile_modelAtValue(JNIEnv* env,
                                                                    jclass,
                                                                    jlong handle,
                                                                    jlong index,
                                                                    jboolean repair,
                                                                    jlong maximumWork,
                                                                    jlong maximumHandleBytes,
                                                                    jlong maximumWireBytes) {
    return invoke<jobject>(*env, [&] {
        const auto config = profile::configuration(profile::peer(handle), repair);
        if (!config || index < 0 || static_cast<std::uint64_t>(index) >= config->movements().size())
            return movement::modelFailure(*env, "ABSENT");
        navigation::reserveLocals(*env);
        constexpr auto wireBytes =
            sizeof(movement::ModelFacts) + sizeof(movement::ModelPeer) + sizeof(std::uint64_t);
        if (profile::size(maximumWireBytes) < wireBytes)
            return movement::modelFailure(*env, "MEMORY_LIMIT");
        movement::ModelFacts facts{
            {}, rgn::MovementStatus::invalidInput, 0, 0, sizeof(movement::ModelPeer), 0};
        if (profile::size(maximumHandleBytes) < facts.handleBytes) {
            facts.status = rgn::MovementStatus::memoryLimit;
            return movement::buildModel(*env, facts, {}, wireBytes);
        }
        rgn::WorkBudget work(profile::size(maximumWork));
        if (!work.consume(1)) {
            facts.status = rgn::MovementStatus::workLimit;
            return movement::buildModel(*env, facts, {}, wireBytes);
        }
        // One resolved slot and one shared reference: O(1) time and stack,
        // O(1) new peer. No duration or model copy. Shared storage, the VM and
        // allocator costs are outside these quotas; revision() is noexcept.
        const auto& entry = *config->movements()[static_cast<std::size_t>(index)].entry;
        auto model = entry.choice().model;
        facts.work = work.used();
        facts.revision = entry.modelRevision();
        if (!model || model->revision() != facts.revision) {
            facts.status = rgn::MovementStatus::stale;
            return movement::buildModel(*env, facts, {}, wireBytes);
        }
        facts.status = rgn::MovementStatus::ready;
        facts.retainedBytes = facts.handleBytes;
        return movement::buildModel(*env, facts, std::move(model), wireBytes);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_profile_NativeProfile_choiceValue(
    JNIEnv* env, jclass, jlong handle, jboolean repair, jlong maximumHandleBytes) {
    return invoke<jobject>(*env, [&] {
        const auto config = profile::configuration(profile::peer(handle), repair);
        return steering::captureChoice(*env,
                                       config ? config->values().steeringChoice : std::nullopt,
                                       profile::size(maximumHandleBytes));
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_profile_NativeProfile_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &profile::peer(handle);
        return jboolean{true};
    });
}
