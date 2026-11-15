// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "context.h"
#include "ground_sampler.h"
#include "../profile/profile.h"
#include "../search/registry.h"
#include "../../geometry/ground/values.h"
#include "../../geometry/volume/volume.h"
#include "../../geometry/rotation_values.h"
#include "../../movement/values.h"
#include "../../support/sequence.h"
#include "../../support/text.h"
#include "rgn_internal_jni_navigation_context_NativeContext.h"
#include "rgn_internal_jni_navigation_context_NativeComposition.h"
#include <bit>
#include <rgn/support/quota_resource.h>
#include <vector>

namespace rgn_java::jni::navigation {
namespace {
struct Refusal {
    rgn::NavigationIssue issue;
};
void require(bool value, rgn::NavigationIssue issue) {
    if (!value)
        throw Refusal{issue};
}
rgn::NavigationSourceDomain domain(JNIEnv& env, jobject value) {
    if (enumMatches(env,
                    value,
                    "rgn/navigation/context/NavigationSourceComposition$Domain",
                    "GROUND",
                    "Lrgn/navigation/context/NavigationSourceComposition$Domain;"))
        return rgn::NavigationSourceDomain::ground;
    if (enumMatches(env,
                    value,
                    "rgn/navigation/context/NavigationSourceComposition$Domain",
                    "VOLUME",
                    "Lrgn/navigation/context/NavigationSourceComposition$Domain;"))
        return rgn::NavigationSourceDomain::volume;
    throw Refusal{rgn::NavigationIssue::invalidInput};
}
std::size_t index(jlong value) {
    require(value >= 0, rgn::NavigationIssue::invalidInput);
    return size(value);
}
rgn::NavigationSourceCompositionLimits readLimits(JNIEnv& env, jobject input) {
    Record configured(env, input);
    Record caps(
        env,
        configured.object("limits", "Lrgn/navigation/context/NavigationSourceComposition$Limits;"));
    return {size(caps.wide("maximumPorts")),
            size(caps.wide("maximumTransfers")),
            size(caps.wide("maximumMovementKeys")),
            size(caps.wide("maximumKeyBytes")),
            size(caps.wide("maximumRetainedBytes")),
            size(caps.wide("maximumScratchBytes"))};
}
rgn::NavigationIssue textIssue(const TextError& failure) {
    if (failure.failure == TextFailure::workLimit)
        return rgn::NavigationIssue::workLimit;
    if (failure.failure == TextFailure::memoryLimit)
        return rgn::NavigationIssue::memoryLimit;
    return rgn::NavigationIssue::invalidInput;
}
class Reader {
public:
    Reader(JNIEnv& env,
           rgn::WorkBudget& work,
           std::pmr::memory_resource& memory,
           rgn::NavigationSourceCompositionLimits limits,
           std::size_t maximumVariants)
        : env_(env), work_(work), memory_(memory), limits_(limits),
          maximumVariants_(maximumVariants), texts_(&memory), groundKeys_(&memory),
          volumeKeys_(&memory), variants_(&memory), ports_(&memory), transfers_(&memory) {}
    rgn::NavigationSourceComposition read(jobject input, bool selectionOnly = false) {
        Record value(env_, input);
        const auto groundInput =
            optionalValue(env_, value.object("ground", "Ljava/util/Optional;"));
        const auto volumeInput =
            optionalValue(env_, value.object("volume", "Ljava/util/Optional;"));
        auto ground =
            groundInput ? std::optional{readGround(groundInput, selectionOnly)} : std::nullopt;
        auto volume =
            volumeInput ? std::optional{readVolume(volumeInput, selectionOnly)} : std::nullopt;
        const auto ports = value.object("ports", "Ljava/util/List;");
        const auto portCount = count(ports, limits_.maximumPorts);
        ports_.reserve(portCount);
        for (std::size_t i = 0; i < portCount; ++i) {
            charge();
            LocalFrame frame(env_, 32);
            checked(env_, frame.valid());
            Record port(env_, item(ports, i));
            ports_.push_back(
                {domain(env_,
                        port.object("domain",
                                    "Lrgn/navigation/context/NavigationSourceComposition$Domain;")),
                 movement::readState(env_, port.object("state", "Lrgn/movement/State;"))});
        }
        const auto transfers = value.object("transfers", "Ljava/util/List;");
        const auto transferCount = count(transfers, limits_.maximumTransfers);
        require(transferCount <= limits_.maximumMovementKeys - keyCount_,
                rgn::NavigationIssue::memoryLimit);
        transfers_.reserve(transferCount);
        for (std::size_t i = 0; i < transferCount; ++i) {
            LocalFrame frame(env_, 32);
            checked(env_, frame.valid());
            Record transfer(env_, item(transfers, i));
            transfers_.push_back({index(transfer.wide("from")),
                                  index(transfer.wide("target")),
                                  key(transfer.object("movement", "Ljava/lang/String;")),
                                  transfer.number("duration")});
        }
        return {std::move(ground),
                std::move(volume),
                ports_,
                transfers_,
                domain(env_,
                       value.object("initialDomain",
                                    "Lrgn/navigation/context/NavigationSourceComposition$Domain;")),
                domain(env_,
                       value.object("terminalDomain",
                                    "Lrgn/navigation/context/NavigationSourceComposition$Domain;")),
                limits_};
    }
    std::size_t callbackControlBytes() const noexcept {
        return callbackControlBytes_;
    }

private:
    void charge() {
        require(work_.consume(1), rgn::NavigationIssue::workLimit);
    }
    std::size_t count(jobject value, std::size_t maximum) {
        Sequence sequence(env_);
        const auto result = sequence.count(value);
        require(result >= 0, rgn::NavigationIssue::invalidInput);
        require(static_cast<std::size_t>(result) <= maximum, rgn::NavigationIssue::memoryLimit);
        return static_cast<std::size_t>(result);
    }
    jobject item(jobject list, std::size_t i) {
        Sequence sequence(env_);
        return sequence.at(list, static_cast<jint>(i));
    }
    std::string_view key(jobject text) {
        require(keyCount_ < limits_.maximumMovementKeys, rgn::NavigationIssue::memoryLimit);
        charge();
        auto bytes = readText(
            env_, static_cast<jstring>(text), limits_.maximumKeyBytes - keyBytes_, &work_, memory_);
        keyBytes_ += bytes.size();
        ++keyCount_;
        texts_.push_back(std::move(bytes));
        const auto& retained = texts_.back();
        return retained.empty() ? std::string_view{}
                                : std::string_view(retained.data(), retained.size());
    }
    void keys(jobject list, std::pmr::vector<std::string_view>& output) {
        const auto n = count(list, limits_.maximumMovementKeys - keyCount_);
        output.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            LocalFrame frame(env_, 16);
            checked(env_, frame.valid());
            output.push_back(key(item(list, i)));
        }
    }
    rgn::NavigationGroundDomain readGround(jobject input, bool selectionOnly) {
        Record value(env_, input);
        Record source(
            env_,
            value.object("source", "Lrgn/navigation/profile/NavigationProfile$GroundSource;"));
        const rgn::GroundMovementSettings settings(source.number("edgeSpacing"),
                                                   source.number("projectionDistance"));
        const rgn::GroundMovementLimits limits(size(source.wide("states")),
                                               size(source.wide("bytes")));
        if (selectionOnly) {
            keys(value.object("movements", "Ljava/util/List;"), groundKeys_);
            return {{}, {}, settings, limits, groundKeys_};
        }
        Record controls(
            env_,
            value.object("controls",
                         "Lrgn/internal/jni/navigation/context/NativeComposition$ProviderLimits;"));
        require(size(controls.wide("maximumProviderBytes")) >= groundProviderControlBytes(),
                rgn::NavigationIssue::memoryLimit);
        const auto mesh =
            readPeer<ground::MeshPeer>(
                env_,
                value.object("geometry", "Lrgn/internal/jni/geometry/ground/NativeGroundMesh;"),
                "rgn/internal/jni/geometry/ground/NativeGroundMesh")
                .value;
        const auto callback =
            value.object("sampling", "Lrgn/navigation/ground/GroundSampling$Provider;");
        charge();
        auto provider =
            captureGroundProvider(env_, callback, size(controls.wide("maximumSamplerBytes")));
        callbackControlBytes_ = groundProviderControlBytes();
        keys(value.object("movements", "Ljava/util/List;"), groundKeys_);
        return {mesh, std::move(provider), settings, limits, groundKeys_};
    }
    rgn::NavigationVolumeDomain readVolume(jobject input, bool selectionOnly) {
        Record value(env_, input);
        Record source(
            env_,
            value.object("source", "Lrgn/navigation/context/NavigationContext$VolumeSource;"));
        const rgn::VolumeMovementLimits limits(size(source.wide("bytes")),
                                               size(source.wide("scratchBytes")),
                                               size(source.wide("proposalsPerState")));
        if (selectionOnly) {
            keys(value.object("movements", "Ljava/util/List;"), volumeKeys_);
            return {{}, {}, limits, volumeKeys_, {}, {}, {}, {}};
        }
        const auto geometryOwner =
            readPeer<volume::VolumePeer>(
                env_,
                value.object("geometry", "Lrgn/internal/jni/geometry/volume/NativeVolume;"),
                "rgn/internal/jni/geometry/volume/NativeVolume")
                .value;
        const auto variants = value.object("variants", "Ljava/util/List;");
        const auto n = count(variants, maximumVariants_);
        variants_.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            charge();
            LocalFrame frame(env_, 16);
            checked(env_, frame.valid());
            Record variant(env_, item(variants, i));
            variants_.push_back(
                {geometry::vector(env_, variant.object("velocity", "Lrgn/geometry/Vec3;")),
                 std::bit_cast<std::uint64_t>(variant.wide("hostState"))});
        }
        keys(value.object("movements", "Ljava/util/List;"), volumeKeys_);
        rgn::NavigationVolumeDomain result{
            geometryOwner,
            variants_,
            limits,
            volumeKeys_,
            geometry::vector(env_, value.object("translation", "Lrgn/geometry/Vec3;")),
            {},
            {},
            {}};
        if (const auto placement =
                optionalValue(env_, value.object("frame", "Ljava/util/Optional;"))) {
            Record frame(env_, placement);
            const auto rotation =
                geometry::readRotation(env_, frame.object("rotation", "Lrgn/geometry/Rotation;"));
            require(rotation.has_value(), rgn::NavigationIssue::invalidInput);
            result.rotation = *rotation;
            result.maximumPositionRoundTripError = frame.number("maximumPositionError");
            result.maximumVelocityRoundTripError = frame.number("maximumVelocityError");
        }
        return result;
    }
    JNIEnv& env_;
    rgn::WorkBudget& work_;
    std::pmr::memory_resource& memory_;
    rgn::NavigationSourceCompositionLimits limits_;
    std::size_t maximumVariants_, keyCount_{}, keyBytes_{}, callbackControlBytes_{};
    // P ports, T transfers, V variants, N keys and K UTF-8 bytes: O(P+T+V+N+K)
    // staging/work, bounded by the input resource. Inner char vectors have no SSO;
    // moves under the same PMR allocator preserve their buffers across outer growth.
    // Kernel capture owns its distinct copy before these spans expire. JVM/host/
    // allocator/retained geometry/provider costs are excluded; no per-agent strings.
    std::pmr::vector<std::pmr::vector<char>> texts_;
    std::pmr::vector<std::string_view> groundKeys_, volumeKeys_;
    std::pmr::vector<rgn::VolumeMovementVariant> variants_;
    std::pmr::vector<rgn::NavigationSourcePort> ports_;
    std::pmr::vector<rgn::NavigationSourceTransfer> transfers_;
};
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeComposition_controlsValue(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env, [&] {
        return construct(*env,
                         "rgn/internal/jni/navigation/context/NativeComposition$Controls",
                         "(JJ)V",
                         static_cast<jlong>(navigation::groundProviderControlBytes()),
                         static_cast<jlong>(navigation::groundSamplerControlBytes()));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeComposition_checkSelectionValue(JNIEnv* env,
                                                                               jclass,
                                                                               jobject input,
                                                                               jobject profileInput,
                                                                               jboolean repair,
                                                                               jlong maximumWork,
                                                                               jlong inputBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto& resolved =
            readPeer<profile::ProfilePeer>(
                *env, profileInput, "rgn/internal/jni/navigation/profile/NativeProfile")
                .value;
        auto& upstream = *std::pmr::new_delete_resource();
        rgn::WorkBudget work(navigation::size(maximumWork));
        const auto finish = [&](rgn::NavigationProblem problem) {
            return construct(*env,
                             "rgn/internal/jni/navigation/context/NativeComposition$SelectionCheck",
                             "(Lrgn/support/Status;J)V",
                             navigation::statusValue(*env, problem),
                             static_cast<jlong>(work.used()));
        };
        if (repair && !resolved.repair)
            return finish({rgn::NavigationIssue::unsupported});
        if (work.limit() == 0)
            return finish({rgn::NavigationIssue::workLimit});
        rgn::QuotaResource conversion(navigation::size(inputBytes), upstream);
        try {
            navigation::Reader reader(
                *env, work, conversion, navigation::readLimits(*env, input), 0);
            // Selection borrows only roles and ports. No geometry, callback or
            // chosen model is retained while the later opening is built.
            const auto composition = reader.read(input, true);
            const auto& configuration = repair ? *resolved.repair : resolved.configuration;
            return finish(
                rgn::checkNavigationSourceSelection(configuration, composition, work, upstream));
        } catch (const navigation::Refusal& failure) {
            return finish({failure.issue});
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish({rgn::NavigationIssue::memoryLimit});
        } catch (const TextError& failure) {
            return finish({navigation::textIssue(failure)});
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_context_NativeContext_compositionValue(
    JNIEnv* env, jclass, jobject input, jobject registries, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounded(*env, limits);
        if (navigation::size(bounded.wide("maximumHandleBytes")) < sizeof(navigation::ContextPeer))
            return navigation::buildContext(*env, {rgn::NavigationIssue::memoryLimit}, 0, 0, {});
        auto selection = navigation::readRegistries(*env, registries);
        rgn::WorkBudget work(navigation::size(bounded.wide("work")));
        rgn::QuotaResource conversion(navigation::size(bounded.wide("inputBytes")),
                                      *std::pmr::new_delete_resource());
        try {
            navigation::Reader reader(*env,
                                      work,
                                      conversion,
                                      navigation::readLimits(*env, input),
                                      navigation::size(bounded.wide("maximumVariants")));
            const auto composition = reader.read(input);
            const auto registryBytes = navigation::completeRegistrySelection(selection);
            rgn::NavigationBuilder builder;
            builder.composition(composition).search(selection.search).repair(selection.repair);
            auto captured = builder.capture(
                navigation::captureLimits(bounded), work, *std::pmr::new_delete_resource());
            return navigation::buildContext(*env,
                                            captured.problem,
                                            work.used(),
                                            conversion.peak(),
                                            captured.statistics,
                                            std::move(captured.context),
                                            reader.callbackControlBytes(),
                                            registryBytes);
        } catch (const navigation::Refusal& failure) {
            return navigation::buildContext(
                *env, {failure.issue}, work.used(), conversion.peak(), {});
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return navigation::buildContext(
                *env, {rgn::NavigationIssue::memoryLimit}, work.used(), conversion.peak(), {});
        } catch (const TextError& failure) {
            return navigation::buildContext(
                *env, {navigation::textIssue(failure)}, work.used(), conversion.peak(), {});
        }
    });
}
