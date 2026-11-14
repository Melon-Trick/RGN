// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include <array>
#include "../model.h"
#include "../values.h"
#include <limits>

namespace rgn_java::jni::movement::catalogue {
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
