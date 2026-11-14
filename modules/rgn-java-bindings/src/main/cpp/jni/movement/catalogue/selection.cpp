// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "selection.h"
#include <algorithm>
#include "../../navigation/configuration/status.h"
#include "catalogue.h"
#include "values.h"
#include "../model.h"
#include "../values.h"
#include "../../support/text.h"
#include "rgn_internal_jni_movement_catalogue_NativeSelection.h"
#include <rgn/support/quota_resource.h>
#include <array>

namespace rgn_java::jni::movement::catalogue {
namespace {
using Issue = rgn::ConfigurationStatus;
Issue converted(Kind kind) {
    switch (kind) {
        case Kind::ready:
            return Issue::ready;
        case Kind::keyLimit:
            return Issue::keyLimit;
        case Kind::entryLimit:
        case Kind::durationLimit:
            return Issue::collectionLimit;
        case Kind::workLimit:
            return Issue::workLimit;
        case Kind::memoryLimit:
            return Issue::memoryLimit;
        case Kind::allocationFailure:
            return Issue::allocationFailure;
        default:
            return Issue::invalidSettings;
    }
}
jobject selectionReport(JNIEnv& env, Issue issue, const SelectionFacts& facts) {
    const auto& s = facts.statistics;
    const auto statistics =
        construct(env,
                  "rgn/internal/jni/movement/catalogue/NativeSelection$Statistics",
                  "(JJJJJJJJJJ)V",
                  static_cast<jlong>(s.work),
                  static_cast<jlong>(s.movementItems),
                  static_cast<jlong>(s.keyBytes),
                  static_cast<jlong>(s.durations),
                  static_cast<jlong>(s.residentBytes),
                  static_cast<jlong>(s.peakBytes),
                  static_cast<jlong>(s.quotaControlBytes),
                  static_cast<jlong>(facts.work),
                  static_cast<jlong>(facts.conversionPeak),
                  static_cast<jlong>(sizeof(SelectionPeer)));
    return construct(
        env,
        "rgn/internal/jni/movement/catalogue/NativeSelection$Report",
        "(Lrgn/support/Status;Lrgn/navigation/configuration/ConfigurationIssue;Lrgn/internal/jni/movement/catalogue/NativeSelection$Statistics;)V",
        status(env, configuration::statusName(issue)),
        configuration::issueValue(env, issue),
        statistics);
}
jobject selectionBuild(JNIEnv& env,
                       Issue issue,
                       const SelectionFacts& facts,
                       std::optional<rgn::MovementSelection> value = {}) {
    const auto report = selectionReport(env, issue, facts);
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/movement/catalogue/NativeSelection$Build",
            "(Lrgn/internal/jni/movement/catalogue/NativeSelection$Report;Ljava/util/Optional;)V",
            report,
            optional(env, owner));
    };
    if (!value)
        return finish(nullptr);
    return publishPeer(
        env, std::make_unique<SelectionPeer>(SelectionPeer{*value, facts}), [&](jlong handle) {
            return finish(construct(
                env, "rgn/internal/jni/movement/catalogue/NativeSelection", "(J)V", handle));
        });
}
SelectionPeer& selectionPeer(jlong handle) {
    return *reinterpret_cast<SelectionPeer*>(static_cast<std::uintptr_t>(handle));
}
struct PatchInput {
    explicit PatchInput(std::pmr::memory_resource& memory) : key(&memory), times(&memory) {}
    std::pmr::vector<char> key;
    std::pmr::vector<double> times;
    std::optional<rgn::MovementDefinitionOverride> definition;
    std::optional<rgn::MovementObjectiveOverride> objective;
    std::optional<double> distance;
    rgn::MovementOverride view() const {
        return {{key.data(), key.size()},
                definition,
                objective,
                distance ? std::optional<rgn::MovementGeneration>({*distance, times})
                         : std::nullopt};
    }
};
std::pmr::vector<char> key(JNIEnv& env,
                           jstring source,
                           std::size_t& available,
                           rgn::WorkBudget& work,
                           std::pmr::memory_resource& memory) {
    auto result = readText(env, source, available, &work, memory);
    available -= result.size();
    return result;
}
PatchInput patch(JNIEnv& env,
                 jobject source,
                 Sequence& list,
                 DefinitionReader& definitions,
                 std::size_t& keyBytes,
                 std::size_t& durationCount,
                 rgn::WorkBudget& work,
                 std::pmr::memory_resource& memory) {
    Record row(env, source);
    Record values(env,
                  row.object("values", "Lrgn/navigation/configuration/MovementRequest$Patch;"));
    PatchInput result(memory);
    result.key = key(env,
                     static_cast<jstring>(values.object("key", "Ljava/lang/String;")),
                     keyBytes,
                     work,
                     memory);
    if (const auto value = optionalValue(env, row.object("definition", "Ljava/util/Optional;"))) {
        auto data = definitions.read(value);
        result.definition = rgn::MovementDefinitionOverride{data.revision, std::move(data.value)};
    }
    if (const auto value = optionalValue(env, values.object("objective", "Ljava/util/Optional;"))) {
        Record objective(env, value);
        result.objective = rgn::MovementObjectiveOverride{
            {objective.number("costPerSecond"),
             objective.number("fixedCost"),
             objective.integer("priority")},
            readRevision(env, objective.object("model", "Lrgn/support/Revision;"))};
    }
    if (const auto value =
            optionalValue(env, values.object("generation", "Ljava/util/Optional;"))) {
        Record generation(env, value);
        result.distance = generation.number("maximumDistance");
        result.times = durations(env,
                                 list,
                                 generation.object("durations", "Ljava/util/List;"),
                                 durationCount,
                                 work,
                                 memory);
    }
    return result;
}
jobject selectionRead(JNIEnv& env, const char* outcome, jobject value = nullptr) {
    return construct(env,
                     "rgn/internal/jni/movement/catalogue/NativeSelection$Read",
                     "(Lrgn/support/Status;Ljava/util/Optional;)V",
                     status(env, outcome),
                     optional(env, value));
}
jobject patchInfo(JNIEnv& env, const rgn::MovementOverride& patch) {
    jobject definitionInfo{}, objective{}, generation{};
    if (patch.definition) {
        const auto& data = *patch.definition;
        const auto description = std::get_if<rgn::MovementDescription>(&data.value);
        definitionInfo = construct(
            env,
            "rgn/movement/catalogue/MovementCatalogue$DefinitionInfo",
            "(Lrgn/support/Revision;Ljava/util/Optional;)V",
            revision(env, data.modelRevision),
            optional(env, description ? movement::description(env, *description) : nullptr));
    }
    if (patch.objective) {
        const auto& data = *patch.objective;
        objective = construct(env,
                              "rgn/navigation/configuration/MovementRequest$Objective",
                              "(Lrgn/support/Revision;DDI)V",
                              revision(env, data.modelRevision),
                              data.value.costPerSecond,
                              data.value.fixedCost,
                              static_cast<jint>(data.value.priority));
    }
    if (patch.generation)
        generation = construct(env,
                               "rgn/navigation/configuration/MovementRequest$Generation",
                               "(DLjava/util/List;)V",
                               patch.generation->maximumDistance,
                               durations(env, patch.generation->durations));
    const auto values = construct(env,
                                  "rgn/navigation/configuration/MovementRequest$Patch",
                                  "(Ljava/lang/String;Ljava/util/Optional;Ljava/util/Optional;)V",
                                  textValue(env, patch.key),
                                  optional(env, objective),
                                  optional(env, generation));
    return construct(env,
                     "rgn/movement/catalogue/MovementCatalogue$PatchInfo",
                     "(Lrgn/navigation/configuration/MovementRequest$Patch;Ljava/util/Optional;)V",
                     values,
                     optional(env, definitionInfo));
}
}
rgn::MovementSelectionBuild captureSelection(JNIEnv& env,
                                             const rgn::MovementCatalogue& directory,
                                             jobject keys,
                                             jobject patches,
                                             rgn::MovementSelectionLimits caps,
                                             rgn::WorkBudget& work,
                                             std::pmr::memory_resource& memory) {
    const auto failure = [](Issue issue) { return rgn::MovementSelectionBuild{issue, {}, {}}; };
    try {
        Sequence list(env);
        const auto keyCount = list.count(keys), patchCount = list.count(patches);
        if (keyCount < 0 || patchCount < 0)
            return failure(Issue::invalidSettings);
        const auto total =
            static_cast<std::size_t>(keyCount) + static_cast<std::size_t>(patchCount);
        if (total > caps.maximumItems)
            return failure(Issue::collectionLimit);
        if (!work.consume(total))
            return failure(Issue::workLimit);
        std::pmr::vector<std::pmr::vector<char>> names(&memory);
        std::pmr::vector<PatchInput> inputs(&memory);
        names.reserve(static_cast<std::size_t>(keyCount));
        inputs.reserve(static_cast<std::size_t>(patchCount));
        auto keyBytes = caps.maximumKeyBytes, durationCount = caps.maximumDurations;
        DefinitionReader definitions(env);
        // M items/K UTF-8 bytes/D durations: O(M+K+D) conversion work/PMR
        // scratch, O(1) JNI refs per item. Reserve credits before O(M)
        // allocation. Kernel capture charges the SAME grant, with its own
        // storage cap. JVM, host collection callbacks and inherited models
        // are excluded; no source Java facade or borrowed span escapes.
        for (jint index = 0; index < keyCount; ++index) {
            const auto value = static_cast<jstring>(list.at(keys, index));
            names.push_back(key(env, value, keyBytes, work, memory));
            env.DeleteLocalRef(value);
        }
        for (jint index = 0; index < patchCount; ++index) {
            LocalFrame frame(env, 96);
            if (!frame.valid()) {
                Call::current()->capture(frame);
                throw JavaException{};
            }
            try {
                inputs.push_back(patch(env,
                                       list.at(patches, index),
                                       list,
                                       definitions,
                                       keyBytes,
                                       durationCount,
                                       work,
                                       memory));
            } catch (...) {
                Call::current()->capture(frame);
                throw;
            }
        }
        if (list.count(keys) != keyCount || list.count(patches) != patchCount)
            return failure(Issue::invalidSettings);
        std::pmr::vector<std::string_view> selected(&memory);
        std::pmr::vector<rgn::MovementOverride> overrides(&memory);
        selected.reserve(names.size());
        overrides.reserve(inputs.size());
        for (const auto& name : names)
            selected.emplace_back(name.data(), name.size());
        for (const auto& input : inputs)
            overrides.push_back(input.view());
        return rgn::captureMovementSelection(
            directory, selected, overrides, caps, work, *std::pmr::new_delete_resource());
    } catch (Refusal error) {
        return failure(converted(error.kind));
    } catch (const TextError& error) {
        return failure(error.failure == TextFailure::workLimit     ? Issue::workLimit
                       : error.failure == TextFailure::memoryLimit ? Issue::keyLimit
                                                                   : Issue::invalidSettings);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return failure(Issue::memoryLimit);
    } catch (const std::bad_alloc&) {
        pending(env);
        return failure(Issue::allocationFailure);
    }
}
void selectionControls(Controls& value) noexcept {
    value.selectionBytes = 4 * sizeof(std::size_t) + sizeof(std::span<const std::string_view>)
                           + sizeof(std::span<const rgn::MovementOverride>);
    value.selectionKeyBytes = sizeof(std::pmr::vector<char>);
    value.selectionPatchBytes = sizeof(PatchInput);
}
}
using namespace rgn_java::jni;
namespace catalogue = rgn_java::jni::movement::catalogue;
namespace movement = rgn_java::jni::movement;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_catalogue_NativeSelection_validateSetupValue(
    JNIEnv* env, jclass, jobject keys, jobject patches, jobject configuredLimits) {
    return invoke<jobject>(*env, [&] {
        Record limits(*env, configuredLimits);
        const auto bytes = catalogue::size(limits.wide("maximumWireBytes"));
        const auto maximumItems = catalogue::size(limits.wide("maximumEntries"));
        const auto maximumKey = catalogue::size(limits.wide("maximumKeyBytes"));
        const auto maximumDurations = catalogue::size(limits.wide("maximumDurations"));
        catalogue::Controls controls{};
        catalogue::selectionControls(controls);
        auto remaining = bytes;
        const auto reserve = [&](std::size_t count, std::size_t width) {
            if (count > remaining / width)
                return false;
            remaining -= count * width;
            return true;
        };
        if (!reserve(1, controls.selectionBytes))
            return status(*env, "MEMORY_LIMIT");
        try {
            catalogue::Sequence list(*env);
            const auto keyCount = list.count(keys), patchCount = list.count(patches);
            if (keyCount < 0 || patchCount < 0)
                return status(*env, "INVALID");
            if (static_cast<std::size_t>(keyCount) > maximumItems
                || static_cast<std::size_t>(patchCount) > maximumItems
                || !reserve(static_cast<std::size_t>(keyCount), controls.selectionKeyBytes)
                || !reserve(static_cast<std::size_t>(patchCount), controls.selectionPatchBytes))
                return status(*env, "MEMORY_LIMIT");
            // M descriptors/K UTF-8 bytes/D doubles: O(M+K+D) format validation,
            // O(largest row) transient PMR, O(1) JNI refs per row. The logical
            // total is charged before the next row; no kernel capture/resolution.
            // UTF-16 U <= UTF-8 K, so the two text passes consume <=2K credits.
            // M+D is <= descriptor/double bytes, hence total <=2*caller bytes.
            // This structural bound is NOT a search grant. Host/VM costs excluded.
            rgn::WorkBudget work(2 * static_cast<std::uint64_t>(bytes));
            if (!work.consume(static_cast<std::uint64_t>(keyCount)
                              + static_cast<std::uint64_t>(patchCount)))
                return status(*env, "WORK_LIMIT");
            catalogue::DefinitionReader definitions(*env);
            for (jint index = 0; index < keyCount; ++index) {
                LocalFrame frame(*env, 96);
                if (!frame.valid()) {
                    Call::current()->capture(frame);
                    throw JavaException{};
                }
                try {
                    rgn::QuotaResource memory(remaining, *std::pmr::new_delete_resource());
                    auto available = std::min(maximumKey, remaining);
                    const auto value = catalogue::key(
                        *env, static_cast<jstring>(list.at(keys, index)), available, work, memory);
                    if (value.empty())
                        return status(*env, "INVALID");
                    remaining -= value.size();
                } catch (...) {
                    Call::current()->capture(frame);
                    throw;
                }
            }
            for (jint index = 0; index < patchCount; ++index) {
                LocalFrame frame(*env, 96);
                if (!frame.valid()) {
                    Call::current()->capture(frame);
                    throw JavaException{};
                }
                try {
                    rgn::QuotaResource memory(remaining, *std::pmr::new_delete_resource());
                    auto keyBytes = std::min(maximumKey, remaining);
                    auto durationCount = std::min(maximumDurations, remaining / sizeof(double));
                    const auto value = catalogue::patch(*env,
                                                        list.at(patches, index),
                                                        list,
                                                        definitions,
                                                        keyBytes,
                                                        durationCount,
                                                        work,
                                                        memory);
                    if (value.key.empty())
                        return status(*env, "INVALID");
                    remaining -= value.key.size();
                    if (value.times.size() > remaining / sizeof(double))
                        return status(*env, "MEMORY_LIMIT");
                    remaining -= value.times.size() * sizeof(double);
                } catch (...) {
                    Call::current()->capture(frame);
                    throw;
                }
            }
            return status(*env,
                          list.count(keys) == keyCount && list.count(patches) == patchCount
                              ? "READY"
                              : "INVALID");
        } catch (const catalogue::Refusal& error) {
            return status(*env, catalogue::statusName(error.kind));
        } catch (const TextError& error) {
            return status(*env,
                          error.failure == TextFailure::invalid     ? "INVALID"
                          : error.failure == TextFailure::workLimit ? "WORK_LIMIT"
                                                                    : "MEMORY_LIMIT");
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return status(*env, "MEMORY_LIMIT");
        } catch (const std::bad_alloc&) {
            pending(*env);
            return status(*env, "ALLOCATION_FAILURE");
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_catalogue_NativeSelection_createValue(
    JNIEnv* env, jclass, jobject source, jobject keys, jobject patches, jobject configuredLimits) {
    return invoke<jobject>(*env, [&] {
        const auto directory =
            readPeer<catalogue::Peer>(
                *env, source, "rgn/internal/jni/movement/catalogue/NativeCatalogue")
                .value;
        Record limits(*env, configuredLimits);
        const rgn::MovementSelectionLimits caps{catalogue::size(limits.wide("maximumItems")),
                                                catalogue::size(limits.wide("maximumKeyBytes")),
                                                catalogue::size(limits.wide("maximumDurations")),
                                                catalogue::size(limits.wide("maximumBytes"))};
        rgn::WorkBudget work(catalogue::size(limits.wide("work")));
        rgn::QuotaResource memory(catalogue::size(limits.wide("conversionBytes")),
                                  *std::pmr::new_delete_resource());
        catalogue::SelectionFacts facts{};
        const auto finish = [&](rgn::ConfigurationStatus issue,
                                std::optional<rgn::MovementSelection> value = {}) {
            facts.work = work.used();
            facts.conversionPeak = memory.peak();
            return catalogue::selectionBuild(*env, issue, facts, std::move(value));
        };
        try {
            if (catalogue::size(limits.wide("maximumHandleBytes"))
                < sizeof(catalogue::SelectionPeer))
                return finish(catalogue::Issue::memoryLimit);
            auto captured =
                catalogue::captureSelection(*env, directory, keys, patches, caps, work, memory);
            facts.statistics = captured.statistics;
            return finish(captured.status, std::move(captured.selection));
        } catch (const std::bad_alloc&) {
            pending(*env);
            return finish(catalogue::Issue::allocationFailure);
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_catalogue_NativeSelection_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumHandle) {
    return invoke<jobject>(*env, [&] {
        const auto& source = catalogue::selectionPeer(handle);
        if (catalogue::size(maximumHandle) < sizeof(catalogue::SelectionPeer))
            return catalogue::selectionBuild(*env, catalogue::Issue::memoryLimit, {});
        auto facts = source.facts;
        facts.work = 0;
        facts.conversionPeak = 0;
        return catalogue::selectionBuild(*env, catalogue::Issue::ready, facts, source.value);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_catalogue_NativeSelection_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        return catalogue::selectionReport(
            *env, catalogue::Issue::ready, catalogue::selectionPeer(handle).facts);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_catalogue_NativeSelection_readValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumKeyBytes, jlong maximumDurations) {
    return invoke<jobject>(*env, [&] {
        const auto& selection = catalogue::selectionPeer(handle).value;
        const auto facts = selection.statistics();
        if (facts.keyBytes > catalogue::size(maximumKeyBytes)
            || facts.durations > catalogue::size(maximumDurations))
            return catalogue::selectionRead(*env, "MEMORY_LIMIT");
        const auto keys = construct(
            *env, "java/util/ArrayList", "(I)V", static_cast<jint>(selection.keys().size()));
        const auto patches = construct(
            *env, "java/util/ArrayList", "(I)V", static_cast<jint>(selection.overrides().size()));
        const auto type = checked(*env, env->FindClass("java/util/List"));
        const auto append = checked(*env, env->GetMethodID(type, "add", "(Ljava/lang/Object;)Z"));
        const auto add = [&](jobject target, auto&& convert) {
            LocalFrame frame(*env, 96);
            if (!frame.valid()) {
                Call::current()->capture(frame);
                throw JavaException{};
            }
            try {
                const auto value = convert();
                env->CallBooleanMethod(target, append, value);
                pending(*env);
            } catch (...) {
                Call::current()->capture(frame);
                throw;
            }
        };
        for (const auto key : selection.keys())
            add(keys, [&] { return textValue(*env, key); });
        for (const auto& patch : selection.overrides())
            add(patches, [&] { return catalogue::patchInfo(*env, patch); });
        env->DeleteLocalRef(type);
        return catalogue::selectionRead(
            *env,
            "READY",
            construct(*env,
                      "rgn/internal/jni/movement/catalogue/NativeSelection$Values",
                      "(Ljava/util/List;Ljava/util/List;)V",
                      keys,
                      patches));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_catalogue_NativeSelection_definitionModelValue(
    JNIEnv* env, jclass, jlong handle, jlong index, jobject configuredLimits) {
    return invoke<jobject>(*env, [&] {
        const auto& patches = catalogue::selectionPeer(handle).value.overrides();
        if (index < 0 || static_cast<std::uint64_t>(index) >= patches.size()
            || !patches[static_cast<std::size_t>(index)].definition)
            return movement::modelFailure(*env, "ABSENT");
        const auto& data = *patches[static_cast<std::size_t>(index)].definition;
        Record limits(*env, configuredLimits);
        const auto bytes = catalogue::size(limits.wide("maximumBytes"));
        movement::ModelFacts facts{data.modelRevision,
                                   rgn::MovementStatus::invalidInput,
                                   0,
                                   0,
                                   sizeof(movement::ModelPeer),
                                   0};
        if (!data.modelRevision.identity || !data.modelRevision.revision)
            return movement::buildModel(*env, facts);
        if (bytes < sizeof(movement::ModelPeer)
            || catalogue::size(limits.wide("maximumHandleBytes")) < sizeof(movement::ModelPeer)) {
            facts.status = rgn::MovementStatus::memoryLimit;
            return movement::buildModel(*env, facts);
        }
        rgn::WorkBudget work(catalogue::size(limits.wide("work")));
        if (!work.consume(1)) {
            facts.status = rgn::MovementStatus::workLimit;
            return movement::buildModel(*env, facts);
        }
        facts.work = work.used();
        try {
            std::shared_ptr<const rgn::MovementModel> model;
            if (const auto declared = std::get_if<rgn::MovementDescription>(&data.value)) {
                model = movement::createDeclaredModel(*env, *declared, nullptr, bytes, facts);
            } else {
                model = std::get<std::shared_ptr<const rgn::MovementModel>>(data.value);
                if (!model || model->revision() != data.modelRevision)
                    return movement::buildModel(*env, facts);
                facts.status = rgn::MovementStatus::ready;
                facts.retainedBytes = sizeof(movement::ModelPeer);
            }
            return movement::buildModel(*env, facts, std::move(model));
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            facts.status = rgn::MovementStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            pending(*env);
            facts.status = rgn::MovementStatus::allocationFailure;
        }
        return movement::buildModel(*env, facts);
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_movement_catalogue_NativeSelection_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<jint>(*env, [&] {
        delete &catalogue::selectionPeer(handle);
        return jint{};
    });
}
