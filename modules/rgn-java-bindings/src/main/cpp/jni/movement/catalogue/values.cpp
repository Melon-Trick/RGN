// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../../support/text.h"
#include <algorithm>
#include <stdexcept>
#include <array>
#include "../model.h"
#include "../values.h"
#include <limits>

namespace rgn_java::jni::movement::catalogue {
namespace {
constexpr auto reachType = "rgn/movement/catalogue/MovementCatalogue$Reach";
constexpr auto reachSignature = "Lrgn/movement/catalogue/MovementCatalogue$Reach;";
}
rgn::MovementReach readReach(JNIEnv& env, Record& generation) {
    const auto value = generation.object("reach", reachSignature);
    if (enumMatches(env, value, reachType, "EXPLICIT_DISTANCE", reachSignature))
        return rgn::MovementReach::explicitDistance;
    if (enumMatches(env, value, reachType, "FROM_MODEL", reachSignature))
        return rgn::MovementReach::fromModel;
    throw Refusal{Kind::invalidSettings};
}
jobject generationValue(JNIEnv& env, const char* type, rgn::MovementGeneration generation) {
    const char* policy =
        generation.reach == rgn::MovementReach::fromModel ? "FROM_MODEL" : "EXPLICIT_DISTANCE";
    return construct(env,
                     type,
                     "(DLjava/util/List;Lrgn/movement/catalogue/MovementCatalogue$Reach;)V",
                     generation.maximumDistance,
                     durations(env, generation.durations),
                     enumValue(env, reachType, policy, reachSignature));
}
std::pmr::vector<char> readKey(JNIEnv& env,
                               jstring source,
                               std::size_t& available,
                               rgn::WorkBudget& work,
                               std::pmr::memory_resource& memory,
                               std::optional<std::size_t> maximum) {
    auto result =
        readText(env, source, maximum ? std::min(available, *maximum) : available, &work, memory);
    available -= result.size();
    return result;
}
OverrideInput readOverride(JNIEnv& env,
                           jobject source,
                           Sequence& list,
                           std::size_t& keyBytes,
                           std::size_t& durationCount,
                           rgn::WorkBudget& work,
                           std::pmr::memory_resource& memory,
                           DefinitionReader* definitions,
                           jobject definition,
                           std::optional<std::size_t> maximumKey) {
    const auto type =
        checked(env, env.FindClass("rgn/navigation/configuration/MovementRequest$Patch"));
    requireInstance(env, source, type);
    env.DeleteLocalRef(type);
    Record values(env, source);
    OverrideInput result(memory);
    result.key = readKey(env,
                         static_cast<jstring>(values.object("key", "Ljava/lang/String;")),
                         keyBytes,
                         work,
                         memory,
                         maximumKey);
    if (definition) {
        if (!definitions)
            throw std::logic_error("Missing definition decoder");
        auto data = definitions->read(definition);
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
        result.reach = readReach(env, generation);
        result.times = durations(env,
                                 list,
                                 generation.object("durations", "Ljava/util/List;"),
                                 durationCount,
                                 work,
                                 memory);
    }
    return result;
}
void RequestValues::read(JNIEnv& env,
                         jobject source,
                         std::size_t maximumItems,
                         std::size_t maximumKey,
                         std::size_t aggregateKeys,
                         std::size_t maximumDurations,
                         rgn::WorkBudget& work,
                         std::pmr::memory_resource& memory) {
    Record input(env, source);
    const auto selection = optionalValue(env, input.object("selection", "Ljava/util/Optional;"));
    const auto patches = input.object("overrides", "Ljava/util/List;");
    selected_ = selection != nullptr;
    Sequence list(env);
    const auto keyCount = selected_ ? list.count(selection) : 0;
    const auto patchCount = list.count(patches);
    if (keyCount < 0 || patchCount < 0)
        throw Refusal{Kind::invalidSettings};
    if (static_cast<std::size_t>(keyCount) > maximumItems
        || static_cast<std::size_t>(patchCount) > maximumItems)
        throw Refusal{Kind::entryLimit};
    if (!work.consume(static_cast<std::size_t>(keyCount) + static_cast<std::size_t>(patchCount)))
        throw Refusal{Kind::workLimit};
    // S keys/P patches/K UTF-8 bytes/D durations: O(S+P+K+D) conversion work
    // and bounded PMR backing, O(1) JNI locals per item. No catalogue/model
    // inspection or selection peer; native resolution uses the SAME grant.
    // Lookup/sort/copy in the resolver and VM/host/allocator costs are separate.
    names_.reserve(keyCount);
    inputs_.reserve(patchCount);
    for (jint i = 0; i < keyCount; ++i) {
        LocalFrame frame(env, 32);
        if (!frame.valid()) {
            Call::current()->capture(frame);
            throw JavaException{};
        }
        try {
            names_.push_back(readKey(env,
                                     static_cast<jstring>(list.at(selection, i)),
                                     aggregateKeys,
                                     work,
                                     memory,
                                     maximumKey));
        } catch (...) {
            Call::current()->capture(frame);
            throw;
        }
    }
    for (jint i = 0; i < patchCount; ++i) {
        LocalFrame frame(env, 96);
        if (!frame.valid()) {
            Call::current()->capture(frame);
            throw JavaException{};
        }
        try {
            inputs_.push_back(readOverride(env,
                                           list.at(patches, i),
                                           list,
                                           aggregateKeys,
                                           maximumDurations,
                                           work,
                                           memory,
                                           nullptr,
                                           nullptr,
                                           maximumKey));
        } catch (...) {
            Call::current()->capture(frame);
            throw;
        }
    }
    if ((selected_ && list.count(selection) != keyCount) || list.count(patches) != patchCount)
        throw Refusal{Kind::invalidSettings};
    keys_.reserve(names_.size());
    overrides_.reserve(inputs_.size());
    for (const auto& key : names_)
        keys_.emplace_back(key.data(), key.size());
    for (const auto& patch : inputs_)
        overrides_.push_back(patch.view());
}
static constexpr std::array kinds{std::pair{Kind::ready, "NONE"},
                                  std::pair{Kind::invalidSettings, "INVALID"},
                                  std::pair{Kind::duplicateKey, "DUPLICATE_KEY"},
                                  std::pair{Kind::unknownKey, "UNKNOWN_KEY"},
                                  std::pair{Kind::revisionConflict, "REVISION_CONFLICT"},
                                  std::pair{Kind::stale, "STALE"},
                                  std::pair{Kind::unsupported, "UNSUPPORTED"},
                                  std::pair{Kind::entryLimit, "ENTRY_LIMIT"},
                                  std::pair{Kind::keyLimit, "KEY_LIMIT"},
                                  std::pair{Kind::durationLimit, "DURATION_LIMIT"},
                                  std::pair{Kind::workLimit, "WORK_LIMIT"},
                                  std::pair{Kind::memoryLimit, "MEMORY_LIMIT"},
                                  std::pair{Kind::allocationFailure, "ALLOCATION_FAILURE"}};
const char* statusName(Kind value) {
    switch (value) {
        case Kind::ready:
            return "READY";
        case Kind::entryLimit:
        case Kind::keyLimit:
        case Kind::durationLimit:
        case Kind::memoryLimit:
            return "MEMORY_LIMIT";
        case Kind::workLimit:
            return "WORK_LIMIT";
        case Kind::allocationFailure:
            return "ALLOCATION_FAILURE";
        case Kind::stale:
            return "STALE";
        case Kind::unsupported:
            return "UNSUPPORTED";
        default:
            return "INVALID";
    }
}
jobject issueValue(JNIEnv& env, Kind kind) {
    for (const auto& value : kinds)
        if (value.first == kind)
            return enumValue(env,
                             "rgn/navigation/configuration/MovementRequest$Issue",
                             value.second,
                             "Lrgn/navigation/configuration/MovementRequest$Issue;");
    throw std::invalid_argument("Unknown native movement catalogue issue");
}
std::size_t size(jlong value) {
    if (value < 0)
        throw std::invalid_argument("Negative catalogue quota");
    return static_cast<std::size_t>(value);
}
DefinitionReader::DefinitionReader(JNIEnv& env) : env_(env) {
    // P definitions: O(1) class lookups/local refs per batch instead of O(P)
    // repeated lookups. Reading remains O(P), excluding field/model capture.
    // References belong to this call/classloader; no retained global Class cache.
    declared_ = checked(env_, env_.FindClass("rgn/movement/catalogue/MovementCatalogue$Declared"));
    hosted_ = checked(env_, env_.FindClass("rgn/movement/catalogue/MovementCatalogue$Hosted"));
    models_ = checked(env_, env_.FindClass("rgn/internal/jni/movement/NativeModel"));
    requireModel_ =
        checked(env_,
                env_.GetStaticMethodID(
                    models_,
                    "require",
                    "(Lrgn/movement/MovementModel;)Lrgn/internal/jni/movement/NativeModel;"));
}
DefinitionReader::~DefinitionReader() {
    env_.DeleteLocalRef(declared_);
    env_.DeleteLocalRef(hosted_);
    env_.DeleteLocalRef(models_);
}
Definition DefinitionReader::read(jobject value) {
    auto& env = env_;
    Record data(env, value);
    Definition result{readRevision(env, data.object("revision", "Lrgn/support/Revision;")), {}};
    if (env.IsInstanceOf(value, declared_))
        result.value = movement::description(
            env, data.object("description", "Lrgn/movement/MovementDescription;"));
    else if (env.IsInstanceOf(value, hosted_)) {
        const auto owner = env.CallStaticObjectMethod(
            models_, requireModel_, data.object("model", "Lrgn/movement/MovementModel;"));
        pending(env);
        // The resolver returns a typed Java owner only. readPeer still enforces
        // role/thread/closed/engaged state under this Call before capture.
        result.value =
            readPeer<ModelPeer>(env, owner, "rgn/internal/jni/movement/NativeModel").model;
        env.DeleteLocalRef(owner);
    } else
        throw Refusal{Kind::invalidSettings};
    return result;
}
std::pmr::vector<double> durations(JNIEnv& env,
                                   Sequence& list,
                                   jobject source,
                                   std::size_t& available,
                                   rgn::WorkBudget& work,
                                   std::pmr::memory_resource& memory) {
    const auto count = list.count(source);
    if (count < 0)
        throw Refusal{Kind::invalidSettings};
    if (static_cast<std::size_t>(count) > available)
        throw Refusal{Kind::durationLimit};
    available -= static_cast<std::size_t>(count);
    if (!work.consume(static_cast<std::uint64_t>(count)))
        throw Refusal{Kind::workLimit};
    std::pmr::vector<double> result(&memory);
    result.reserve(static_cast<std::size_t>(count));
    const auto type = checked(env, env.FindClass("java/lang/Double"));
    const auto method = checked(env, env.GetMethodID(type, "doubleValue", "()D"));
    // D input scalars: O(D) work/storage, O(1) local refs. Caller bounds D
    // before reserve; source callbacks and JVM/allocator metadata are excluded.
    for (jint index = 0; index < count; ++index) {
        const auto boxed = list.at(source, index);
        requireInstance(env, boxed, type);
        const auto scalar = env.CallDoubleMethod(boxed, method);
        pending(env);
        result.push_back(scalar);
        env.DeleteLocalRef(boxed);
    }
    env.DeleteLocalRef(type);
    if (list.count(source) != count)
        throw Refusal{Kind::invalidSettings};
    return result;
}
jobject durations(JNIEnv& env, std::span<const double> source) {
    if (source.size() > static_cast<std::size_t>(std::numeric_limits<jint>::max()))
        throw std::invalid_argument("Duration output exceeds Java collection size");
    const auto result =
        construct(env, "java/util/ArrayList", "(I)V", static_cast<jint>(source.size()));
    const auto type = checked(env, env.FindClass("java/util/List"));
    const auto append = checked(env, env.GetMethodID(type, "add", "(Ljava/lang/Object;)Z"));
    const auto numberType = checked(env, env.FindClass("java/lang/Double"));
    const auto box =
        checked(env, env.GetStaticMethodID(numberType, "valueOf", "(D)Ljava/lang/Double;"));
    for (const auto scalar : source) {
        LocalFrame frame(env, 8);
        if (!frame.valid()) {
            Call::current()->capture(frame);
            throw JavaException{};
        }
        try {
            const auto boxed = checked(env, env.CallStaticObjectMethod(numberType, box, scalar));
            env.CallBooleanMethod(result, append, boxed);
            pending(env);
        } catch (...) {
            Call::current()->capture(frame);
            throw;
        }
    }
    env.DeleteLocalRef(type);
    env.DeleteLocalRef(numberType);
    return result;
}
}
