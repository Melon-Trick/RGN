// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "catalogue.h"
#include "../model.h"
#include "../values.h"
#include "../../support/objects.h"
#include "../../support/text.h"
#include "rgn_internal_jni_movement_catalogue_NativeCatalogue.h"
#include <rgn/support/quota_resource.h>
#include <array>
#include <limits>

namespace rgn_java::jni::movement::catalogue {
namespace {
using Kind = rgn::MovementCatalogueStatus;
constexpr std::array kinds{std::pair{Kind::ready, "NONE"},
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
const char* outcome(Kind value) {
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
struct Refusal {
    Kind kind;
};
std::size_t size(jlong value) {
    if (value < 0)
        throw std::invalid_argument("Negative catalogue quota");
    return static_cast<std::size_t>(value);
}
Kind textFailure(TextFailure value) {
    switch (value) {
        case TextFailure::invalid:
            return Kind::invalidSettings;
        case TextFailure::workLimit:
            return Kind::workLimit;
        case TextFailure::memoryLimit:
            return Kind::keyLimit;
    }
    return Kind::invalidSettings;
}
jobject report(JNIEnv& env, Kind kind, rgn::SourceRevision revision, const Facts& facts) {
    const auto& s = facts.statistics;
    const auto stats = construct(env,
                                 "rgn/movement/catalogue/MovementCatalogue$Statistics",
                                 "(Lrgn/support/Revision;JJJJJJJJJJJJ)V",
                                 movement::revision(env, revision),
                                 static_cast<jlong>(s.entries),
                                 static_cast<jlong>(s.keyBytes),
                                 static_cast<jlong>(s.durations),
                                 static_cast<jlong>(s.sharedEntries),
                                 static_cast<jlong>(s.externalModels),
                                 static_cast<jlong>(s.residentBytes),
                                 static_cast<jlong>(s.peakBytes),
                                 static_cast<jlong>(s.quotaControlBytes),
                                 static_cast<jlong>(s.work),
                                 static_cast<jlong>(facts.work),
                                 static_cast<jlong>(facts.conversionPeak),
                                 static_cast<jlong>(sizeof(Peer)));
    const char* issue = nullptr;
    for (const auto& entry : kinds)
        if (entry.first == kind) {
            issue = entry.second;
            break;
        }
    if (!issue)
        throw std::invalid_argument("Unknown catalogue issue");
    return construct(
        env,
        "rgn/movement/catalogue/MovementCatalogue$Report",
        "(Lrgn/support/Status;Lrgn/navigation/configuration/MovementRequest$Issue;Ljava/util/Optional;J)V",
        status(env, outcome(kind)),
        enumValue(env,
                  "rgn/navigation/configuration/MovementRequest$Issue",
                  issue,
                  "Lrgn/navigation/configuration/MovementRequest$Issue;"),
        optional(env, stats),
        jlong{0});
}
jobject build(JNIEnv& env,
              Kind kind,
              rgn::SourceRevision revision,
              Facts facts,
              std::optional<rgn::MovementCatalogue> value = {}) {
    const auto copied = report(env, kind, revision, facts);
    const auto finish = [&](jobject owner) {
        return construct(env,
                         "rgn/internal/jni/movement/catalogue/NativeCatalogue$Build",
                         "(Lrgn/movement/catalogue/MovementCatalogue$Report;Ljava/util/Optional;)V",
                         copied,
                         optional(env, owner));
    };
    if (!value)
        return finish(nullptr);
    return publishPeer(env, std::make_unique<Peer>(Peer{*value, facts}), [&](jlong handle) {
        return finish(
            construct(env, "rgn/internal/jni/movement/catalogue/NativeCatalogue", "(J)V", handle));
    });
}
class Sequence {
public:
    explicit Sequence(JNIEnv& env)
        : env_(env), type_(checked(env, env.FindClass("java/util/List"))) {
        size_ = checked(env, env.GetMethodID(type_, "size", "()I"));
        get_ = checked(env, env.GetMethodID(type_, "get", "(I)Ljava/lang/Object;"));
    }
    ~Sequence() {
        env_.DeleteLocalRef(type_);
    }
    Sequence(const Sequence&) = delete;
    Sequence& operator=(const Sequence&) = delete;
    jint count(jobject value) {
        required(env_, value);
        const auto count = env_.CallIntMethod(value, size_);
        pending(env_);
        if (count < 0)
            throw Refusal{Kind::invalidSettings};
        return count;
    }
    jobject at(jobject value, jint index) {
        return checked(env_, env_.CallObjectMethod(value, get_, index));
    }

private:
    JNIEnv& env_;
    jclass type_;
    jmethodID size_{}, get_{};
};
struct Input {
    explicit Input(std::pmr::memory_resource& memory) : key(&memory), durations(&memory) {}
    std::pmr::vector<char> key;
    std::pmr::vector<double> durations;
    rgn::SourceRevision revision;
    std::variant<rgn::MovementDescription, std::shared_ptr<const rgn::MovementModel>> definition;
    double maximumDistance{};
    rgn::MovementCatalogueInput view() const {
        return {{key.data(), key.size()}, revision, definition, {maximumDistance, durations}};
    }
};
void inputs(JNIEnv& env,
            Sequence& list,
            jobject source,
            jint count,
            std::size_t maximumKey,
            std::size_t& durations,
            rgn::WorkBudget& work,
            std::pmr::memory_resource& memory,
            std::pmr::vector<Input>& output) {
    // R rows: O(1) grant reservation before O(R) descriptor allocation. A
    // refused grant allocates no PMR conversion payload; JNI/VM and collection
    // size callbacks remain excluded. Subsequent key/duration work shares it.
    if (!work.consume(static_cast<std::uint64_t>(count)))
        throw Refusal{Kind::workLimit};
    output.reserve(static_cast<std::size_t>(count));
    const auto declared =
        checked(env, env.FindClass("rgn/movement/catalogue/MovementCatalogue$Declared"));
    const auto hosted =
        checked(env, env.FindClass("rgn/movement/catalogue/MovementCatalogue$Hosted"));
    for (jint index = 0; index < count; ++index) {
        LocalFrame frame(env, 96);
        if (!frame.valid()) {
            Call::current()->capture(frame);
            throw JavaException{};
        }
        try {
            Record row(env, list.at(source, index));
            Input value(memory);
            value.key = readText(env,
                                 static_cast<jstring>(row.object("key", "Ljava/lang/String;")),
                                 maximumKey,
                                 &work,
                                 memory);
            if (value.key.empty())
                throw Refusal{Kind::invalidSettings};
            const auto definition =
                row.object("definition", "Lrgn/movement/catalogue/MovementCatalogue$Definition;");
            Record data(env, definition);
            value.revision = readRevision(env, data.object("revision", "Lrgn/support/Revision;"));
            if (env.IsInstanceOf(definition, declared))
                value.definition = movement::description(
                    env, data.object("description", "Lrgn/movement/MovementDescription;"));
            else if (env.IsInstanceOf(definition, hosted))
                value.definition =
                    readPeer<ModelPeer>(env,
                                        data.object("model", "Lrgn/movement/MovementModel;"),
                                        "rgn/internal/jni/movement/NativeModel")
                        .model;
            else
                throw Refusal{Kind::invalidSettings};
            Record generation(
                env,
                row.object("generation", "Lrgn/movement/catalogue/MovementCatalogue$Generation;"));
            value.maximumDistance = generation.number("maximumDistance");
            const auto numbers = generation.object("durations", "Ljava/util/List;");
            const auto numberCount = list.count(numbers);
            if (static_cast<std::size_t>(numberCount) > durations)
                throw Refusal{Kind::durationLimit};
            durations -= static_cast<std::size_t>(numberCount);
            if (!work.consume(static_cast<std::uint64_t>(numberCount)))
                throw Refusal{Kind::workLimit};
            value.durations.reserve(static_cast<std::size_t>(numberCount));
            const auto numberType = checked(env, env.FindClass("java/lang/Double"));
            const auto numberValue =
                checked(env, env.GetMethodID(numberType, "doubleValue", "()D"));
            for (jint number = 0; number < numberCount; ++number) {
                const auto boxed = list.at(numbers, number);
                const auto scalar = env.CallDoubleMethod(boxed, numberValue);
                pending(env);
                value.durations.push_back(scalar);
                env.DeleteLocalRef(boxed);
            }
            if (list.count(numbers) != numberCount)
                throw Refusal{Kind::invalidSettings};
            output.push_back(std::move(value));
        } catch (...) {
            Call::current()->capture(frame);
            throw;
        }
    }
    env.DeleteLocalRef(declared);
    env.DeleteLocalRef(hosted);
    if (list.count(source) != count)
        throw Refusal{Kind::invalidSettings};
}
Peer& peer(jlong handle) {
    return *reinterpret_cast<Peer*>(static_cast<std::uintptr_t>(handle));
}
jobject readResult(JNIEnv& env, const char* outcome, jobject value = nullptr) {
    return construct(env,
                     "rgn/movement/catalogue/MovementCatalogue$Read",
                     "(Lrgn/support/Status;Ljava/util/Optional;J)V",
                     status(env, outcome),
                     optional(env, value),
                     jlong{0});
}
jobject entry(JNIEnv& env,
              const rgn::CatalogueMovement& value,
              std::size_t maximumKey,
              std::size_t maximumDurations) {
    const auto choice = value.choice();
    if (value.key().size() > maximumKey || choice.durations.size() > maximumDurations
        || choice.durations.size() > static_cast<std::size_t>(std::numeric_limits<jint>::max()))
        return readResult(env, "MEMORY_LIMIT");
    const auto numbers =
        construct(env, "java/util/ArrayList", "(I)V", static_cast<jint>(choice.durations.size()));
    const auto listType = checked(env, env.FindClass("java/util/List"));
    const auto append = checked(env, env.GetMethodID(listType, "add", "(Ljava/lang/Object;)Z"));
    const auto numberType = checked(env, env.FindClass("java/lang/Double"));
    const auto box =
        checked(env, env.GetStaticMethodID(numberType, "valueOf", "(D)Ljava/lang/Double;"));
    for (const auto number : choice.durations) {
        LocalFrame frame(env, 8);
        if (!frame.valid()) {
            Call::current()->capture(frame);
            throw JavaException{};
        }
        try {
            const auto boxed = checked(env, env.CallStaticObjectMethod(numberType, box, number));
            env.CallBooleanMethod(numbers, append, boxed);
            pending(env);
        } catch (...) {
            Call::current()->capture(frame);
            throw;
        }
    }
    env.DeleteLocalRef(listType);
    env.DeleteLocalRef(numberType);
    const auto generation = construct(env,
                                      "rgn/movement/catalogue/MovementCatalogue$Generation",
                                      "(DLjava/util/List;)V",
                                      choice.maximumDistance,
                                      numbers);
    const auto copy = construct(
        env,
        "rgn/movement/catalogue/MovementCatalogue$EntryInfo",
        "(Ljava/lang/String;Lrgn/support/Revision;Lrgn/movement/catalogue/MovementCatalogue$Generation;Ljava/util/Optional;)V",
        textValue(env, value.key()),
        movement::revision(env, value.modelRevision()),
        generation,
        optional(env,
                 value.description() ? movement::description(env, *value.description()) : nullptr));
    return readResult(env, "READY", copy);
}
}
}
using namespace rgn_java::jni;
namespace catalogue = rgn_java::jni::movement::catalogue;
namespace movement = rgn_java::jni::movement;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_createValue(JNIEnv* env,
                                                                     jclass,
                                                                     jobject parent,
                                                                     jobject revision,
                                                                     jobject added,
                                                                     jobject replaced,
                                                                     jobject limits) {
    return invoke<jobject>(*env, [&] {
        std::optional<rgn::MovementCatalogue> base;
        if (parent)
            base = readPeer<catalogue::Peer>(
                       *env, parent, "rgn/internal/jni/movement/catalogue/NativeCatalogue")
                       .value;
        Record cap(*env, limits);
        const rgn::MovementCatalogueLimits bounds{catalogue::size(cap.wide("maximumEntries")),
                                                  catalogue::size(cap.wide("maximumKeyBytes")),
                                                  catalogue::size(cap.wide("maximumDurations")),
                                                  catalogue::size(cap.wide("maximumBytes"))};
        const auto maximumHandle = catalogue::size(cap.wide("maximumHandleBytes"));
        const auto version = movement::readRevision(*env, revision);
        rgn::WorkBudget work(catalogue::size(cap.wide("work")));
        rgn::QuotaResource memory(catalogue::size(cap.wide("conversionBytes")),
                                  *std::pmr::new_delete_resource());
        catalogue::Facts facts{};
        const auto finish = [&](rgn::MovementCatalogueStatus kind,
                                std::optional<rgn::MovementCatalogue> value = {}) {
            facts.work = work.used();
            facts.conversionPeak = memory.peak();
            return catalogue::build(*env, kind, version, facts, std::move(value));
        };
        try {
            if (maximumHandle < sizeof(catalogue::Peer))
                return finish(catalogue::Kind::memoryLimit);
            catalogue::Sequence list(*env);
            const auto addCount = list.count(added), replaceCount = list.count(replaced);
            if (static_cast<std::size_t>(addCount) > bounds.maximumEntries
                || static_cast<std::size_t>(replaceCount)
                       > bounds.maximumEntries - static_cast<std::size_t>(addCount))
                return finish(catalogue::Kind::entryLimit);
            std::pmr::vector<catalogue::Input> newRows(&memory), changedRows(&memory);
            auto durations = bounds.maximumDurations;
            // R input rows/K UTF-8 bytes/D durations: O(R+K+D) conversion and
            // PMR scratch, O(1) JNI local refs per row. Only actual shared model
            // owners escape. Kernel sorting/validation/storage has its own cap
            // and adds work to this SAME grant. VM/allocator overhead excluded.
            catalogue::inputs(*env,
                              list,
                              added,
                              addCount,
                              bounds.maximumKeyBytes,
                              durations,
                              work,
                              memory,
                              newRows);
            catalogue::inputs(*env,
                              list,
                              replaced,
                              replaceCount,
                              bounds.maximumKeyBytes,
                              durations,
                              work,
                              memory,
                              changedRows);
            std::pmr::vector<rgn::MovementCatalogueInput> additions(&memory), replacements(&memory);
            additions.reserve(newRows.size());
            replacements.reserve(changedRows.size());
            for (const auto& row : newRows)
                additions.push_back(row.view());
            for (const auto& row : changedRows)
                replacements.push_back(row.view());
            rgn::MovementCatalogueBuilder builder;
            if (base)
                builder.base(*base);
            auto built = builder.entries(additions)
                             .replace(replacements)
                             .build(version, bounds, work, *std::pmr::new_delete_resource());
            facts.statistics = built.statistics;
            return finish(built.status, std::move(built.catalogue));
        } catch (catalogue::Refusal error) {
            return finish(error.kind);
        } catch (const TextError& error) {
            return finish(catalogue::textFailure(error.failure));
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish(catalogue::Kind::memoryLimit);
        } catch (const std::bad_alloc&) {
            pending(*env);
            return finish(catalogue::Kind::allocationFailure);
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumHandle) {
    return invoke<jobject>(*env, [&] {
        const auto& source = catalogue::peer(handle);
        if (catalogue::size(maximumHandle) < sizeof(catalogue::Peer))
            return catalogue::build(
                *env, catalogue::Kind::memoryLimit, source.value.revision(), {});
        auto facts = source.facts;
        facts.work = 0;
        facts.conversionPeak = 0;
        return catalogue::build(
            *env, catalogue::Kind::ready, source.value.revision(), facts, source.value);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& peer = catalogue::peer(handle);
        return catalogue::report(*env, catalogue::Kind::ready, peer.value.revision(), peer.facts);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_readValue(JNIEnv* env,
                                                                   jclass,
                                                                   jlong handle,
                                                                   jlong index,
                                                                   jstring key,
                                                                   jlong maximumKey,
                                                                   jlong maximumDurations) {
    return invoke<jobject>(*env, [&] {
        const auto& peer = catalogue::peer(handle);
        const auto keyLimit = catalogue::size(maximumKey);
        const auto durationLimit = catalogue::size(maximumDurations);
        try {
            std::shared_ptr<const rgn::CatalogueMovement> found;
            if (key) {
                rgn::QuotaResource memory(keyLimit, *std::pmr::new_delete_resource());
                const auto bytes = readText(*env, key, keyLimit, nullptr, memory);
                if (bytes.empty())
                    return catalogue::readResult(*env, "INVALID");
                found = peer.value.find({bytes.data(), bytes.size()});
            } else if (index >= 0
                       && static_cast<std::uint64_t>(index) < peer.value.entries().size())
                found = peer.value.entries()[static_cast<std::size_t>(index)];
            return found ? catalogue::entry(*env, *found, keyLimit, durationLimit)
                         : catalogue::readResult(*env, "ABSENT");
        } catch (const TextError& error) {
            return catalogue::readResult(*env,
                                         catalogue::outcome(catalogue::textFailure(error.failure)));
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return catalogue::readResult(*env, "MEMORY_LIMIT");
        } catch (const std::bad_alloc&) {
            pending(*env);
            return catalogue::readResult(*env, "ALLOCATION_FAILURE");
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_modelValue(
    JNIEnv* env, jclass, jlong handle, jstring key, jlong maximumKey, jlong maximumHandle) {
    return invoke<jobject>(*env, [&] {
        const auto& peer = catalogue::peer(handle);
        rgn::QuotaResource memory(catalogue::size(maximumKey), *std::pmr::new_delete_resource());
        rgn::SourceRevision revision;
        try {
            const auto bytes = readText(*env, key, catalogue::size(maximumKey), nullptr, memory);
            if (bytes.empty())
                return movement::modelFailure(*env, "INVALID");
            const auto found = peer.value.find({bytes.data(), bytes.size()});
            if (!found)
                return movement::modelFailure(*env, "ABSENT", {}, memory.peak());
            revision = found->modelRevision();
            if (catalogue::size(maximumHandle) < sizeof(movement::ModelPeer))
                return movement::modelFailure(
                    *env, "MEMORY_LIMIT", revision, memory.peak(), sizeof(movement::ModelPeer));
            // O(K log C) lookup; O(1) new peer retains only this shared model,
            // never the directory or borrowed key/durations. Prior storage and
            // VM/refcount costs are excluded from the capture's native bytes.
            return movement::buildModel(*env,
                                        {revision,
                                         rgn::MovementStatus::ready,
                                         0,
                                         memory.peak(),
                                         sizeof(movement::ModelPeer),
                                         sizeof(movement::ModelPeer)},
                                        found->choice().model);
        } catch (const TextError& error) {
            return movement::modelFailure(*env,
                                          catalogue::outcome(catalogue::textFailure(error.failure)),
                                          revision,
                                          memory.peak());
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return movement::modelFailure(*env, "MEMORY_LIMIT", revision, memory.peak());
        } catch (const std::bad_alloc&) {
            pending(*env);
            return movement::modelFailure(*env, "ALLOCATION_FAILURE", revision, memory.peak());
        }
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<jint>(*env, [&] {
        delete &catalogue::peer(handle);
        return jint{};
    });
}
