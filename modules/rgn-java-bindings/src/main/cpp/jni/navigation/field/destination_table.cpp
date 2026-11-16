// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../values.h"
#include "values.h"
#include "../search/raw/source.h"
#include "../../movement/values.h"
#include "../../../navigation/field/table_wire.h"
#include "rgn_internal_jni_navigation_field_BoundDestinationTable.h"
#include <rgn/planning/destination_field.h>
#include <bit>

namespace rgn_java::jni::navigation::field {
namespace {
using Phase = rgn::SearchStatus;
struct Table {
    const rgn::DestinationField field;
    const rgn::DestinationFieldStatistics statistics;
};
struct Peer {
    const std::shared_ptr<const Table> table;
};
Peer& peer(jlong handle) {
    return *reinterpret_cast<Peer*>(static_cast<std::uintptr_t>(handle));
}
jobject owner(JNIEnv& env, jlong handle) {
    return construct(
        env, "rgn/internal/jni/navigation/field/BoundDestinationTable", "(J)V", handle);
}
} // namespace
jobject tableStatistics(JNIEnv& env,
                        rgn::SearchState destination,
                        Phase phase,
                        rgn::SourceRevision revision,
                        const rgn::DestinationFieldStatistics& value,
                        std::size_t ownerBytes) {
    return construct(
        env,
        "rgn/navigation/field/DestinationTable$Statistics",
        "(Lrgn/support/Revision;JJJLrgn/navigation/search/SearchQuery$Statistics;Lrgn/navigation/field/DestinationTable$Memory;JLrgn/navigation/search/SearchQuery$Phase;)V",
        movement::revision(env, revision),
        std::bit_cast<jlong>(destination.value),
        static_cast<jlong>(value.work),
        static_cast<jlong>(value.states),
        searchStatistics(env, value.traversal),
        construct(env,
                  "rgn/navigation/field/DestinationTable$Memory",
                  "(JJJ)V",
                  static_cast<jlong>(value.residentBytes),
                  static_cast<jlong>(value.peakBytes),
                  static_cast<jlong>(value.quotaControlBytes)),
        static_cast<jlong>(ownerBytes),
        searchPhaseValue(env, phase));
}
jobject tableLookup(JNIEnv& env,
                    const rgn::DestinationField& table,
                    jlong state,
                    jobject revision,
                    jlong credits,
                    jlong wireBytes) {
    rgn::WorkBudget work(navigation::size(credits));
    const auto value = table.lookup(
        {std::bit_cast<std::uint64_t>(state)}, movement::readRevision(env, revision), work);
    auto step = value.step ? construct(env,
                                       "rgn/navigation/field/DestinationTable$Step",
                                       "(JJ)V",
                                       std::bit_cast<jlong>(value.step->target.value),
                                       std::bit_cast<jlong>(value.step->action.value))
                           : nullptr;
    return construct(env,
                     "rgn/navigation/field/DestinationTable$Lookup",
                     "(Lrgn/support/Status;Ljava/util/Optional;JJ)V",
                     navigation::searchStatusValue(env, value.status),
                     optional(env, step),
                     static_cast<jlong>(work.used()),
                     wireBytes);
}
namespace {
jobject build(JNIEnv& env, jobject graph, jobject request, jlong wireBytes) {
    Record input(env, request);
    Record limits(env, input.object("limits", "Lrgn/navigation/search/SearchQuery$Limits;"));
    const rgn::SearchState destination{std::bit_cast<std::uint64_t>(input.wide("destination"))};
    const rgn::SearchLimits search{size(limits.wide("maximumStates")),
                                   size(limits.wide("maximumQueuedEntries")),
                                   size(limits.wide("maximumBytes"))};
    rgn::WorkBudget work(size(input.wide("work")));
    rgn::DestinationFieldBuild built{Phase::invalidSource, {}, {}};
    std::unique_ptr<Peer> result;
    try {
        // The dispatch and revision callbacks are borrowed for this call.
        // Only the compact native table and fixed statistics survive publication.
        auto source = raw::Graph(
            env, graph, size(input.wide("maximumCallbackBytes")), raw::GraphAccounting::wire);
        built = rgn::buildDestinationField(
            source, destination, search, work, *std::pmr::new_delete_resource());
        if (source.invalidMetadata()) {
            built.status = Phase::invalidSource;
            built.field.reset();
        } else if (Call::current()->failed() && built.status == Phase::stale) {
            // The JNI dispatcher stops invoking the graph after its first
            // exception. The subsequent revision probe has no host value;
            // report the original callback failure instead of synthetic stale.
            built.status = Phase::callbackFailure;
        }
        if (built.field) {
            result = std::make_unique<Peer>(
                Peer{std::make_shared<const Table>(Table{*built.field, built.statistics})});
        }
    } catch (const std::bad_alloc&) {
        pending(env);
        built.status = Phase::allocationFailure;
    }
    auto* call = Call::current();
    const auto cause = call->cause();
    const auto revision = built.field ? built.field->revision() : rgn::SourceRevision{};
    const auto facts = tableStatistics(
        env, destination, built.status, revision, built.statistics, sizeof(Table) + sizeof(Peer));
    const auto publish = [&](jobject table) {
        return construct(
            env,
            "rgn/navigation/field/DestinationTable$Build",
            "(Lrgn/support/Status;Ljava/util/Optional;Ljava/util/Optional;JLjava/util/Optional;)V",
            searchStatusValue(env, built.status),
            optional(env, table),
            optional(env, facts),
            wireBytes,
            optional(env, cause));
    };
    auto output = result ? publishPeer(env,
                                       std::move(result),
                                       [&](jlong address) { return publish(owner(env, address)); })
                         : publish(nullptr);
    call->resultOwnsCause(cause);
    return output;
}
}
}

using namespace rgn_java::jni;
namespace field = rgn_java::jni::navigation::field;

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_field_BoundDestinationTable_layout(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env, [&] {
        const auto layout = rgn_java::destination::tableWireLayout();
        return construct(*env,
                         "rgn/internal/jni/navigation/field/BoundDestinationTable$Layout",
                         "(JJJJJJ)V",
                         static_cast<jlong>(layout.graph.revision),
                         static_cast<jlong>(layout.graph.graph),
                         static_cast<jlong>(layout.input),
                         static_cast<jlong>(layout.pointer),
                         static_cast<jlong>(layout.report),
                         static_cast<jlong>(layout.lookup));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_field_BoundDestinationTable_buildValue(
    JNIEnv* env, jclass, jobject graph, jobject request, jlong wireBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        return field::build(*env, graph, request, wireBytes);
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_field_BoundDestinationTable_statisticsValue(JNIEnv* env,
                                                                             jclass,
                                                                             jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& owner = *field::peer(handle).table;
        return field::tableStatistics(*env,
                                      owner.field.destination(),
                                      rgn::SearchStatus::found,
                                      owner.field.revision(),
                                      owner.statistics,
                                      sizeof(field::Table) + sizeof(field::Peer));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_field_BoundDestinationTable_shareValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        return publishPeer(*env,
                           std::make_unique<field::Peer>(field::peer(handle)),
                           [&](jlong address) { return field::owner(*env, address); });
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_field_BoundDestinationTable_lookupValue(JNIEnv* env,
                                                                         jclass,
                                                                         jlong handle,
                                                                         jlong state,
                                                                         jobject revision,
                                                                         jlong credits,
                                                                         jlong wireBytes) {
    return invoke<jobject>(*env, [&] {
        return field::tableLookup(
            *env, field::peer(handle).table->field, state, revision, credits, wireBytes);
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_field_BoundDestinationTable_closeValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &field::peer(handle);
        return JNI_TRUE;
    });
}
