// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "catalogue.h"
#include "controls.h"
#include "selection.h"
#include "catalogue_controls.h"
#include "values.h"
#include "../model.h"
#include "../values.h"
#include "../../support/objects.h"
#include "../../support/text.h"
#include "rgn_internal_jni_movement_catalogue_NativeCatalogue.h"
#include <rgn/support/quota_resource.h>
#include <array>
#include <algorithm>
#include <limits>

namespace rgn_java::jni::movement::catalogue {
namespace {
Controls controls() noexcept {
    // Fixed logical native shapes, never JVM/allocator/RSS measurements.
    Controls result{};
    result.peerBytes = sizeof(Peer);
    result.buildBytes = sizeof(Peer) + sizeof(rgn::MovementCatalogueLimits)
                        + sizeof(rgn::MovementCatalogueBuild) + sizeof(rgn::SourceRevision)
                        + 2 * sizeof(std::span<const rgn::MovementCatalogueInput>);
    result.reportBytes = sizeof(Facts) + sizeof(rgn::SourceRevision) + sizeof(Kind);
    result.shareBytes = sizeof(Peer) + sizeof(rgn::MovementCatalogue) + result.reportBytes;
    selectionControls(result);
    result.readBytes = sizeof(rgn::MovementCatalogueInput) + sizeof(Kind) + sizeof(std::size_t);
    result.modelBytes =
        sizeof(movement::ModelFacts) + sizeof(movement::ModelPeer) + sizeof(std::string_view);
    result.durationBytes = sizeof(double);
    return result;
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
    return construct(
        env,
        "rgn/movement/catalogue/MovementCatalogue$Report",
        "(Lrgn/support/Status;Lrgn/navigation/configuration/MovementRequest$Issue;Ljava/util/Optional;J)V",
        status(env, statusName(kind)),
        issueValue(env, kind),
        optional(env, stats),
        static_cast<jlong>(facts.projectionBytes));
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
    DefinitionReader definitions(env);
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
            auto captured = definitions.read(definition);
            value.revision = captured.revision;
            value.definition = std::move(captured.value);
            Record generation(
                env,
                row.object("generation", "Lrgn/movement/catalogue/MovementCatalogue$Generation;"));
            value.maximumDistance = generation.number("maximumDistance");
            const auto numbers = generation.object("durations", "Ljava/util/List;");
            value.durations = catalogue::durations(env, list, numbers, durations, work, memory);
            output.push_back(std::move(value));
        } catch (...) {
            Call::current()->capture(frame);
            throw;
        }
    }
    if (list.count(source) != count)
        throw Refusal{Kind::invalidSettings};
}
Peer& peer(jlong handle) {
    return *reinterpret_cast<Peer*>(static_cast<std::uintptr_t>(handle));
}
jobject
readResult(JNIEnv& env, const char* outcome, std::size_t projectionBytes, jobject value = nullptr) {
    return construct(env,
                     "rgn/movement/catalogue/MovementCatalogue$Read",
                     "(Lrgn/support/Status;Ljava/util/Optional;J)V",
                     status(env, outcome),
                     optional(env, value),
                     static_cast<jlong>(projectionBytes));
}
}
bool beginEntryRead(Projection& projection) noexcept {
    return projection.reserve(controls().readBytes);
}
jobject copyEntry(JNIEnv& env,
                  const rgn::CatalogueMovement& value,
                  std::size_t maximumKey,
                  std::size_t maximumDurations,
                  Projection& projection,
                  rgn::WorkBudget* work) {
    const auto choice = value.choice();
    if (value.key().size() > maximumKey || choice.durations.size() > maximumDurations
        || choice.durations.size() > static_cast<std::size_t>(std::numeric_limits<jint>::max()))
        throw Refusal{Kind::memoryLimit};
    // K output bytes/D durations: O(1) overflow-safe preflight before O(K+D)
    // copying and Java allocation. Fixed frame + lookup key + result share ONE
    // explicit caller cap. O(1) retained accounting; JVM/allocator costs excluded.
    if (!projection.reserve(value.key().size())
        || choice.durations.size() > projection.remaining() / sizeof(double))
        throw Refusal{Kind::memoryLimit};
    projection.reserve(choice.durations.size() * sizeof(double));
    if (work && (!work->consume(value.key().size()) || !work->consume(choice.durations.size())))
        throw Refusal{Kind::workLimit};
    const auto numbers = catalogue::durations(env, choice.durations);
    const auto generation = construct(env,
                                      "rgn/movement/catalogue/MovementCatalogue$Generation",
                                      "(DLjava/util/List;)V",
                                      choice.maximumDistance,
                                      numbers);
    return construct(
        env,
        "rgn/movement/catalogue/MovementCatalogue$EntryInfo",
        "(Ljava/lang/String;Lrgn/support/Revision;Lrgn/movement/catalogue/MovementCatalogue$Generation;Ljava/util/Optional;)V",
        textValue(env, value.key()),
        movement::revision(env, value.modelRevision()),
        generation,
        optional(env,
                 value.description() ? movement::description(env, *value.description()) : nullptr));
}
rgn::MovementCatalogueBuild captureCatalogue(JNIEnv& env,
                                             const std::optional<rgn::MovementCatalogue>& base,
                                             rgn::SourceRevision version,
                                             jobject added,
                                             jobject replaced,
                                             rgn::MovementCatalogueLimits bounds,
                                             rgn::WorkBudget& work,
                                             std::pmr::memory_resource& memory) {
    Sequence list(env);
    const auto addCount = list.count(added), replaceCount = (replaced ? list.count(replaced) : 0);
    if (addCount < 0 || replaceCount < 0)
        throw Refusal{Kind::invalidSettings};
    if (static_cast<std::size_t>(addCount) > bounds.maximumEntries
        || static_cast<std::size_t>(replaceCount)
               > bounds.maximumEntries - static_cast<std::size_t>(addCount))
        throw Refusal{Kind::entryLimit};
    std::pmr::vector<Input> newRows(&memory), changedRows(&memory);
    auto durations = bounds.maximumDurations;
    // R input rows/K UTF-8 bytes/D durations: O(R+K+D) conversion and
    // PMR scratch, O(1) JNI local refs per row. Only actual shared model
    // owners escape. Kernel sorting/validation/storage has its own cap
    // and adds work to this SAME grant. VM/allocator overhead excluded.
    inputs(env, list, added, addCount, bounds.maximumKeyBytes, durations, work, memory, newRows);
    if (replaced)
        inputs(env,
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
    return builder.entries(additions)
        .replace(replacements)
        .build(version, bounds, work, *std::pmr::new_delete_resource());
}
}
using namespace rgn_java::jni;
namespace catalogue = rgn_java::jni::movement::catalogue;
namespace movement = rgn_java::jni::movement;
namespace {
jobject createCatalogue(JNIEnv* env,
                        jobject parent,
                        jobject revision,
                        jobject added,
                        jobject replaced,
                        jobject limits,
                        std::optional<jlong> projectionLimit) {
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
        const auto fixed = catalogue::controls().buildBytes;
        const auto projection = projectionLimit
                                    ? std::optional<std::size_t>(catalogue::size(*projectionLimit))
                                    : std::nullopt;
        const auto scratch = catalogue::size(cap.wide("conversionBytes"));
        rgn::QuotaResource memory(
            projection
                ? std::min(scratch, *projection >= fixed ? *projection - fixed : std::size_t{0})
                : scratch,
            *std::pmr::new_delete_resource());
        catalogue::Facts facts{};
        const auto finish = [&](rgn::MovementCatalogueStatus kind,
                                std::optional<rgn::MovementCatalogue> value = {}) {
            facts.projectionBytes = projection && *projection >= fixed ? fixed + memory.peak() : 0;
            facts.work = work.used();
            facts.conversionPeak = memory.peak();
            return catalogue::build(*env, kind, version, facts, std::move(value));
        };
        try {
            if ((projection && *projection < fixed) || maximumHandle < sizeof(catalogue::Peer))
                return finish(catalogue::Kind::memoryLimit);
            auto built = catalogue::captureCatalogue(
                *env, base, version, added, replaced, bounds, work, memory);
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
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_createValue(JNIEnv* env,
                                                                     jclass,
                                                                     jobject parent,
                                                                     jobject revision,
                                                                     jobject added,
                                                                     jobject replaced,
                                                                     jobject limits) {
    return createCatalogue(env, parent, revision, added, replaced, limits, {});
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_createProjectedValue(
    JNIEnv* env,
    jclass,
    jobject parent,
    jobject revision,
    jobject added,
    jobject replaced,
    jobject limits,
    jlong maximumProjection) {
    return createCatalogue(env, parent, revision, added, replaced, limits, maximumProjection);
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
Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_shareProjectedValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumHandle, jlong maximumProjection) {
    return invoke<jobject>(*env, [&] {
        const auto& source = catalogue::peer(handle);
        const auto fixed = catalogue::controls().shareBytes;
        if (catalogue::size(maximumProjection) < fixed
            || catalogue::size(maximumHandle) < sizeof(catalogue::Peer))
            return catalogue::build(
                *env, catalogue::Kind::memoryLimit, source.value.revision(), {});
        auto facts = source.facts;
        facts.work = 0;
        facts.conversionPeak = 0;
        facts.projectionBytes = fixed;
        return catalogue::build(
            *env, catalogue::Kind::ready, source.value.revision(), facts, source.value);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_inspectProjectedValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumProjection) {
    return invoke<jobject>(*env, [&] {
        const auto& source = catalogue::peer(handle);
        const auto fixed = catalogue::controls().reportBytes;
        if (catalogue::size(maximumProjection) < fixed)
            return catalogue::report(
                *env, catalogue::Kind::memoryLimit, source.value.revision(), {});
        auto facts = source.facts;
        facts.projectionBytes = fixed;
        return catalogue::report(*env, catalogue::Kind::ready, source.value.revision(), facts);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_controlsValue(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env,
                                [&] { return generated::copyValue(*env, catalogue::controls()); });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_readValue(JNIEnv* env,
                                                                   jclass,
                                                                   jlong handle,
                                                                   jlong index,
                                                                   jstring key,
                                                                   jlong maximumKey,
                                                                   jlong maximumDurations,
                                                                   jlong maximumWire) {
    return invoke<jobject>(*env, [&] {
        const auto& peer = catalogue::peer(handle);
        const auto keyLimit = catalogue::size(maximumKey);
        const auto durationLimit = catalogue::size(maximumDurations);
        catalogue::Projection projection{catalogue::size(maximumWire)};
        if (!catalogue::beginEntryRead(projection))
            return catalogue::readResult(*env, "MEMORY_LIMIT", 0);
        try {
            std::shared_ptr<const rgn::CatalogueMovement> found;
            if (key) {
                const auto inputLimit = std::min(keyLimit, projection.remaining());
                rgn::QuotaResource memory(inputLimit, *std::pmr::new_delete_resource());
                const auto bytes = readText(*env, key, inputLimit, nullptr, memory);
                projection.reserve(bytes.size());
                if (bytes.empty())
                    return catalogue::readResult(*env, "INVALID", projection.bytes);
                found = peer.value.find({bytes.data(), bytes.size()});
            } else if (index >= 0
                       && static_cast<std::uint64_t>(index) < peer.value.entries().size())
                found = peer.value.entries()[static_cast<std::size_t>(index)];
            if (!found)
                return catalogue::readResult(*env, "ABSENT", projection.bytes);
            const auto copied =
                catalogue::copyEntry(*env, *found, keyLimit, durationLimit, projection);
            return catalogue::readResult(*env, "READY", projection.bytes, copied);
        } catch (const catalogue::Refusal& error) {
            return catalogue::readResult(*env, catalogue::statusName(error.kind), projection.bytes);
        } catch (const TextError& error) {
            return catalogue::readResult(
                *env,
                catalogue::statusName(catalogue::textFailure(error.failure)),
                projection.bytes);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return catalogue::readResult(*env, "MEMORY_LIMIT", projection.bytes);
        } catch (const std::bad_alloc&) {
            pending(*env);
            return catalogue::readResult(*env, "ALLOCATION_FAILURE", projection.bytes);
        }
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_catalogue_NativeCatalogue_modelValue(JNIEnv* env,
                                                                    jclass,
                                                                    jlong handle,
                                                                    jstring key,
                                                                    jlong maximumKey,
                                                                    jlong maximumHandle,
                                                                    jlong maximumWire) {
    return invoke<jobject>(*env, [&] {
        const auto& peer = catalogue::peer(handle);
        catalogue::Projection projection{catalogue::size(maximumWire)};
        if (!projection.reserve(catalogue::controls().modelBytes))
            return movement::modelFailure(*env, "MEMORY_LIMIT");
        const auto inputLimit = std::min(catalogue::size(maximumKey), projection.remaining());
        rgn::QuotaResource memory(inputLimit, *std::pmr::new_delete_resource());
        rgn::SourceRevision revision;
        const auto failure = [&](const char* outcome, std::size_t handleBytes = 0) {
            return movement::modelFailure(
                *env, outcome, revision, memory.peak(), handleBytes, projection.bytes);
        };
        try {
            const auto bytes = readText(*env, key, inputLimit, nullptr, memory);
            projection.reserve(bytes.size());
            if (bytes.empty())
                return failure("INVALID");
            const auto found = peer.value.find({bytes.data(), bytes.size()});
            if (!found)
                return failure("ABSENT");
            revision = found->modelRevision();
            if (catalogue::size(maximumHandle) < sizeof(movement::ModelPeer))
                return failure("MEMORY_LIMIT", sizeof(movement::ModelPeer));
            // K UTF-8 bytes/C entries: O(K log C) lookup and O(K) bounded scratch;
            // O(1) new peer retains only this model, never directory/key/durations.
            // Fixed+key projection is admitted BEFORE Java publication. Shared
            // prior storage, VM and reference-count control costs are excluded.
            return movement::buildModel(*env,
                                        {revision,
                                         rgn::MovementStatus::ready,
                                         0,
                                         memory.peak(),
                                         sizeof(movement::ModelPeer),
                                         sizeof(movement::ModelPeer)},
                                        found->choice().model,
                                        projection.bytes);
        } catch (const TextError& error) {
            return failure(catalogue::statusName(catalogue::textFailure(error.failure)));
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return failure("MEMORY_LIMIT");
        } catch (const std::bad_alloc&) {
            pending(*env);
            return failure("ALLOCATION_FAILURE");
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
