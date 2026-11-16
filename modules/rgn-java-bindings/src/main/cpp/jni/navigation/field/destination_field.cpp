// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../values.h"
#include "../context/ground_sampler.h"
#include "../../geometry/ground/values.h"
#include "../../motion/steering/values.h"
#include "../../movement/values.h"
#include "../../movement/world.h"
#include "../../support/text.h"
#include "../../../navigation/field/physical_source.h"
#include "../../../navigation/field/table_wire.h"
#include "rgn_internal_jni_navigation_field_BoundDestinationField.h"
#include <array>
#include <bit>

namespace rgn_java::jni::navigation::field {
namespace {
using rgn::SearchSourceStatus;
struct Memory {
    std::size_t resident{}, peak{}, control{};
};
struct Report {
    rgn::SourceRevision source{}, graph{}, world{};
    rgn::SearchState initial{}, destination{};
    rgn::DestinationFieldStatistics table{};
    Memory sourceMemory{}, geometryMemory{};
    std::size_t ownerBytes{};
};
struct GroundField {
    // The movement source borrows the mesh and sampler. The native graph
    // retains the validation world. Retire these borrowers before dependencies.
    std::unique_ptr<rgn::GroundMesh> mesh;
    std::shared_ptr<rgn::GroundStateSampler> sampler;
    std::optional<destination::PhysicalSource> source;
    std::optional<rgn::DestinationField> table;
    rgn::DestinationFieldStatistics statistics{};
    std::size_t ownerBytes{};
};
struct PhysicalPeer {
    std::shared_ptr<const GroundField> field;
};
PhysicalPeer& physicalPeer(jlong handle) {
    return *reinterpret_cast<PhysicalPeer*>(static_cast<std::uintptr_t>(handle));
}
constexpr auto ownerClass = "rgn/internal/jni/navigation/field/BoundDestinationField";
jobject owner(JNIEnv& env, jlong address, jobject report) {
    return construct(
        env, ownerClass, "(JLrgn/navigation/field/DestinationField$Report;)V", address, report);
}
jlong bits(std::uint64_t value) noexcept {
    return std::bit_cast<jlong>(value);
}
rgn::SearchState id(jlong value) noexcept {
    return {std::bit_cast<std::uint64_t>(value)};
}
const char* sourceStatus(SearchSourceStatus value) {
    constexpr std::array names{"READY",
                               "MISSING_DATA",
                               "UNSUPPORTED",
                               "INVALID",
                               "WORK_LIMIT",
                               "MEMORY_LIMIT",
                               "MEMORY_LIMIT",
                               "STALE",
                               "ALLOCATION_FAILURE",
                               "CALLBACK_FAILURE",
                               "NUMERIC_RANGE"};
    return names.at(static_cast<std::size_t>(value));
}
bool valid(rgn::SourceRevision revision) noexcept {
    return revision.identity && revision.revision;
}
rgn::SourceRevision readRevision(JNIEnv& env, Record& record, const char* name) {
    return movement::readRevision(env, record.object(name, "Lrgn/support/Revision;"));
}
jobject memory(JNIEnv& env, Memory value) {
    return construct(env,
                     "rgn/navigation/field/DestinationTable$Memory",
                     "(JJJ)V",
                     static_cast<jlong>(value.resident),
                     static_cast<jlong>(value.peak),
                     static_cast<jlong>(value.control));
}
jobject reportValue(JNIEnv& env, const Report& report, std::uint64_t work) {
    const auto revisions = construct(env,
                                     "rgn/navigation/field/DestinationField$Revisions",
                                     "(Lrgn/support/Revision;Lrgn/support/Revision;)V",
                                     movement::revision(env, report.source),
                                     movement::revision(env, report.graph));
    const auto& table = report.table;
    return construct(
        env,
        "rgn/navigation/field/DestinationField$Report",
        "(Lrgn/navigation/field/DestinationField$Revisions;Lrgn/support/Revision;JJJJLrgn/navigation/field/DestinationTable$Memory;Lrgn/navigation/field/DestinationTable$Memory;Lrgn/navigation/field/DestinationTable$Memory;J)V",
        revisions,
        movement::revision(env, report.world),
        bits(report.initial.value),
        bits(report.destination.value),
        bits(work),
        static_cast<jlong>(table.states),
        memory(env, {table.residentBytes, table.peakBytes, table.quotaControlBytes}),
        memory(env, report.sourceMemory),
        memory(env, report.geometryMemory),
        static_cast<jlong>(report.ownerBytes));
}
struct Refusal {
    const char* status;
};

template <class Convert>
void each(JNIEnv& env, jobject list, jint count, Convert convert) {
    const auto listType = checked(env, env.FindClass("java/util/List"));
    requireInstance(env, list, listType);
    const auto iterate =
        checked(env, env.GetMethodID(listType, "iterator", "()Ljava/util/Iterator;"));
    const auto iterator = checked(env, env.CallObjectMethod(list, iterate));
    const auto type = checked(env, env.FindClass("java/util/Iterator"));
    requireInstance(env, iterator, type);
    const auto hasNext = checked(env, env.GetMethodID(type, "hasNext", "()Z"));
    const auto next = checked(env, env.GetMethodID(type, "next", "()Ljava/lang/Object;"));
    const auto hasMore = [&] {
        const auto more = env.CallBooleanMethod(iterator, hasNext);
        pending(env);
        return more;
    };
    // N elements: O(N) iterator calls, O(1) local frame capacity and no
    // retained input object. Avoid indexed reads of linked lists. Host
    // iterator cost is separate; PMR bounds the native conversion payload.
    for (jint index = 0; index < count; ++index) {
        LocalFrame frame(env, 48);
        if (!frame.valid()) {
            Call::current()->capture(frame);
            throw JavaException{};
        }
        try {
            if (!hasMore())
                throw Refusal{"INVALID"};
            convert(checked(env, env.CallObjectMethod(iterator, next)));
        } catch (...) {
            Call::current()->capture(frame);
            throw;
        }
    }
    if (hasMore())
        throw Refusal{"INVALID"};
}

rgn::GroundBuildResult meshValue(JNIEnv& env,
                                 Record& mesh,
                                 jint count,
                                 rgn::SourceRevision revision,
                                 Record& limits,
                                 rgn::WorkBudget& work,
                                 std::pmr::memory_resource& conversion) {
    const auto bounds = geometry::bounds(env, mesh.object("localBounds", "Lrgn/geometry/Bounds;"));
    if (!bounds)
        return {rgn::GroundBuildStatus::invalidInput, {}, {}};
    std::pmr::vector<rgn::Triangle> triangles(&conversion);
    triangles.reserve(static_cast<std::size_t>(count));
    const auto type = checked(env, env.FindClass("rgn/geometry/Triangle"));
    each(env, mesh.object("triangles", "Ljava/util/List;"), count, [&](jobject item) {
        requireInstance(env, item, type);
        Record value(env, item);
        triangles.push_back({geometry::vector(env, value.object("a", "Lrgn/geometry/Vec3;")),
                             geometry::vector(env, value.object("b", "Lrgn/geometry/Vec3;")),
                             geometry::vector(env, value.object("c", "Lrgn/geometry/Vec3;"))});
    });
    return rgn::RecastGroundBuilder().build(
        {triangles,
         {geometry::vector(env, mesh.object("origin", "Lrgn/geometry/Vec3;")),
          ground::up(env, mesh.object("up", "Lrgn/navigation/ground/GroundRequest$Up;"))},
         *bounds,
         revision},
        ground::settings(mesh),
        {size(limits.wide("meshTemporaryBytes")),
         size(limits.wide("meshRetainedBytes")),
         size(limits.wide("meshCells"))},
        work,
        *std::pmr::new_delete_resource());
}

jobject build(JNIEnv& env,
              jclass type,
              jobject request,
              jobject revisionInput,
              jint triangleCount,
              jint moveCount,
              jobject sampler,
              jobject world,
              jlong wireBytes) {
    Record input(env, request), revisions(env, revisionInput);
    Record limits(env, input.object("limits", "Lrgn/navigation/ground/GroundRequest$Limits;"));
    rgn::WorkBudget work(size(limits.wide("work")));
    Report report;
    report.ownerBytes = sizeof(GroundField) + sizeof(PhysicalPeer);
    std::unique_ptr<PhysicalPeer> peer;
    auto* call = Call::current();
    const auto finish = [&]() -> jobject {
        const auto sourceRevision = readRevision(env, revisions, "source");
        const auto graphRevision = readRevision(env, revisions, "graph");
        const auto worldRevision = readRevision(env, input, "world");
        const rgn::MovementBody body{std::bit_cast<std::uint64_t>(input.wide("body"))};
        const auto gravity = geometry::vector(env, input.object("gravity", "Lrgn/geometry/Vec3;"));
        if (!valid(sourceRevision) || !valid(graphRevision) || !valid(worldRevision) || !body.value
            || !gravity.finite() || triangleCount <= 0 || moveCount <= 0)
            return status(env, "INVALID");
        if (!work.consume(triangleCount) || !work.consume(moveCount))
            return status(env, "WORK_LIMIT");
        auto& upstream = *std::pmr::new_delete_resource();
        rgn::QuotaResource conversion(size(limits.wide("inputBytes")), upstream);
        Record meshRecord(env, input.object("mesh", "Lrgn/navigation/ground/GroundRequest$Mesh;"));
        auto mesh =
            meshValue(env, meshRecord, triangleCount, worldRevision, limits, work, conversion);
        const auto& raster = mesh.statistics;
        report.geometryMemory = {
            raster.retainedBytes, raster.peakRetainedBytes, raster.controlBytes};
        if (!mesh.mesh)
            return status(env, ground::statusName(mesh.status));

        auto field = std::make_shared<GroundField>();
        field->mesh = std::move(mesh.mesh);
        field->sampler = captureGroundSampler(env, sampler);
        auto capturedWorld = std::make_shared<movement::World>(env, world);
        report.ownerBytes += groundSamplerControlBytes() + movement::World::controlBytes();
        std::pmr::vector<rgn::MovementChoice> choices(&conversion);
        std::pmr::vector<double> durations(&conversion);
        choices.reserve(static_cast<std::size_t>(moveCount));
        durations.reserve(static_cast<std::size_t>(moveCount));
        const auto describe =
            checked(env,
                    env.GetStaticMethodID(
                        type,
                        "description",
                        "(Lrgn/movement/CubicMovement;)Lrgn/movement/MovementDescription;"));
        const auto moveType = checked(env, env.FindClass("rgn/movement/CubicMovement"));
        each(env, input.object("moves", "Ljava/util/List;"), moveCount, [&](jobject item) {
            requireInstance(env, item, moveType);
            const auto parameters = checked(env, env.CallStaticObjectMethod(type, describe, item));
            Record choice(env, item);
            const auto model = rgn::MovementBuilder(movement::description(env, parameters))
                                   .build(readRevision(env, choice, "model"), {});
            if (!model.model)
                throw Refusal{model.status == rgn::MovementStatus::allocationFailure
                                  ? "ALLOCATION_FAILURE"
                                  : "INVALID"};
            durations.push_back(choice.number("duration"));
            choices.push_back(
                {model.model, choice.number("generationDistance"), {&durations.back(), 1}});
        });
        const std::array anchors{
            movement::readState(env, input.object("start", "Lrgn/movement/State;")),
            movement::readState(env, input.object("goal", "Lrgn/movement/State;"))};
        Record settings(env,
                        input.object("settings", "Lrgn/navigation/ground/GroundRequest$Settings;"));
        auto source = rgn::buildGroundMovementSource(
            *field->mesh,
            *field->sampler,
            choices,
            body,
            {settings.number("edgeSpacing"), settings.number("projectionDistance")},
            {size(limits.wide("sourceStates")), size(limits.wide("sourceBytes"))},
            sourceRevision,
            work,
            upstream,
            anchors);
        report.sourceMemory = {source.statistics.residentBytes,
                               source.statistics.peakBytes,
                               source.statistics.controlBytes};
        if (!source.source)
            return status(env, sourceStatus(source.status));
        report.source = sourceRevision;
        report.graph = graphRevision;
        report.world = worldRevision;
        report.destination = {anchors[0] == anchors[1] ? 0U : 1U};
        field->source.emplace(std::move(source.source),
                              movement::shareWorld(capturedWorld),
                              rgn::MovementChecks{size(limits.wide("checkBytes")),
                                                  settings.number("positionError"),
                                                  settings.number("velocityError")},
                              graphRevision);
        auto built = field->source->build(report.destination,
                                          {size(limits.wide("searchStates")),
                                           size(limits.wide("queueEntries")),
                                           size(limits.wide("searchBytes"))},
                                          work,
                                          upstream);
        report.table = built.statistics;
        if (built.field && !call->failed()) {
            field->table = std::move(built.field);
            field->statistics = built.statistics;
            field->ownerBytes = report.ownerBytes;
            peer = std::make_unique<PhysicalPeer>(PhysicalPeer{std::move(field)});
        }
        return searchStatusValue(env, built.status);
    };
    jobject outcome;
    try {
        outcome = finish();
    } catch (const Refusal& refused) {
        outcome = status(env, refused.status);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        outcome = status(env, "MEMORY_LIMIT");
    } catch (const std::bad_alloc&) {
        pending(env);
        outcome = status(env, "ALLOCATION_FAILURE");
    }
    const auto cause = call->cause();
    if (call->failed())
        outcome = status(env, "CALLBACK_FAILURE");
    const auto facts = reportValue(env, report, work.used());
    const auto publish = [&](jobject value) {
        return construct(
            env,
            "rgn/navigation/field/DestinationField$Build",
            "(Lrgn/support/Status;Ljava/util/Optional;Ljava/util/Optional;JLjava/util/Optional;)V",
            outcome,
            optional(env, value),
            optional(env, facts),
            wireBytes,
            optional(env, cause));
    };
    const auto value =
        peer ? publishPeer(env,
                           std::move(peer),
                           [&](jlong address) { return publish(owner(env, address, facts)); })
             : publish(nullptr);
    call->resultOwnsCause(cause);
    return value;
}

rgn::SteeringGuideEpoch readEpoch(JNIEnv& env, Record& observation) {
    Record epoch(
        env, observation.object("epoch", "Lrgn/motion/steering/modes/SideSteering$GuideEpoch;"));
    return {
        steering::readEpoch(env, epoch.object("steering", "Lrgn/motion/steering/Steering$Epoch;")),
        readRevision(env, epoch, "guide")};
}
jobject driveValue(JNIEnv& env, const rgn::SteeringDriveRequest& drive) {
    const auto* velocity = std::get_if<rgn::SteeringVelocityTarget>(&drive.target);
    if (!velocity)
        return nullptr;
    return construct(
        env,
        "rgn/motion/steering/Steering$Drive",
        "(Ljava/lang/String;Lrgn/motion/steering/Steering$Epoch;Lrgn/motion/steering/Steering$DriveTarget;)V",
        textValue(env, drive.strategy),
        steering::epochValue(env, drive.epoch),
        construct(env,
                  "rgn/motion/steering/Steering$Velocity",
                  "(Lrgn/geometry/Vec3;)V",
                  geometry::vector(env, velocity->velocity)));
}
} // namespace
} // namespace rgn_java::jni::navigation::field

using namespace rgn_java::jni;
namespace field = navigation::field;

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_field_BoundDestinationField_layout(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env, [&] {
        const auto table = rgn_java::destination::tableWireLayout();
        const auto physical = rgn_java::destination::physicalWireLayout();
        return construct(*env,
                         "rgn/internal/jni/navigation/field/BoundDestinationField$Layout",
                         "(JJJJJJJJJ)V",
                         field::bits(physical.ground),
                         field::bits(physical.triangle),
                         field::bits(physical.move),
                         field::bits(table.graph.revision),
                         field::bits(table.report),
                         field::bits(table.lookup),
                         field::bits(physical.state),
                         field::bits(physical.observation),
                         field::bits(physical.follow));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_field_BoundDestinationField_groundValue(JNIEnv* env,
                                                                         jclass type,
                                                                         jobject request,
                                                                         jobject revisions,
                                                                         jint triangles,
                                                                         jint moves,
                                                                         jobject sampler,
                                                                         jobject world,
                                                                         jlong wireBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        return field::build(
            *env, type, request, revisions, triangles, moves, sampler, world, wireBytes);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_field_BoundDestinationField_shareValue(
    JNIEnv* env, jclass, jlong handle, jobject report) {
    return invoke<jobject>(*env, [&] {
        return publishPeer(*env,
                           std::make_unique<field::PhysicalPeer>(field::physicalPeer(handle)),
                           [&](jlong address) { return field::owner(*env, address, report); });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_field_BoundDestinationField_statisticsValue(JNIEnv* env,
                                                                             jclass,
                                                                             jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& value = *field::physicalPeer(handle).field;
        return field::tableStatistics(*env,
                                      value.table->destination(),
                                      rgn::SearchStatus::found,
                                      value.table->revision(),
                                      value.statistics,
                                      value.ownerBytes);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_field_BoundDestinationField_lookupValue(
    JNIEnv* env, jclass, jlong handle, jlong state, jobject revision, jlong work, jlong wireBytes) {
    return invoke<jobject>(*env, [&] {
        return field::tableLookup(
            *env, *field::physicalPeer(handle).field->table, state, revision, work, wireBytes);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_field_BoundDestinationField_stateValue(
    JNIEnv* env, jclass, jlong handle, jlong state, jlong work, jlong scratch, jlong wireBytes) {
    return invoke<jobject>(*env, [&] {
        const auto value = field::physicalPeer(handle).field->source->state(
            field::id(state), {navigation::size(work), navigation::size(scratch)});
        const auto* code =
            value.result.status == rgn::SearchSourceStatus::ready && !value.result.state
                ? "NATIVE_FAILURE"
                : field::sourceStatus(value.result.status);
        return construct(
            *env,
            "rgn/navigation/field/DestinationField$StateResult",
            "(Lrgn/support/Status;Ljava/util/Optional;JJJ)V",
            status(*env, code),
            optional(*env,
                     value.result.state ? movement::state(*env, *value.result.state) : nullptr),
            field::bits(value.work),
            field::bits(value.scratchPeakBytes),
            wireBytes);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_field_BoundDestinationField_followValue(JNIEnv* env,
                                                                         jclass,
                                                                         jlong handle,
                                                                         jlong state,
                                                                         jobject location,
                                                                         jobject current,
                                                                         jdouble speed,
                                                                         jlong work,
                                                                         jlong scratch,
                                                                         jlong wireBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record sampled(*env, location), observed(*env, current);
        const auto from =
            movement::readObservation(*env, sampled.object("body", "Lrgn/movement/Observation;"));
        const auto now =
            movement::readObservation(*env, observed.object("body", "Lrgn/movement/Observation;"));
        const auto& fieldValue = *field::physicalPeer(handle).field;
        const auto value =
            fieldValue.source->follow(*fieldValue.table,
                                      {{from, field::readEpoch(*env, sampled)}, field::id(state)},
                                      {now, field::readEpoch(*env, observed)},
                                      speed,
                                      {navigation::size(work), navigation::size(scratch)});
        const auto kind = value.result.status;
        const auto drive =
            value.result.drive ? field::driveValue(*env, *value.result.drive) : nullptr;
        const auto code = kind == rgn::SteeringStatus::ready && !drive ? "NATIVE_FAILURE"
                                                                       : steering::statusName(kind);
        return construct(
            *env,
            "rgn/motion/steering/SteeringTargets$Outcome",
            "(Lrgn/support/Status;Lrgn/motion/steering/Steering$Issue;Ljava/util/Optional;JJJ)V",
            status(*env, code),
            steering::fixedIssueValue(*env,
                                      kind == rgn::SteeringStatus::allocationFailure
                                              || kind == rgn::SteeringStatus::callbackFailure
                                          ? rgn::SteeringStatus::ready
                                          : kind),
            optional(*env, drive),
            field::bits(value.work),
            wireBytes,
            jlong{0});
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_field_BoundDestinationField_closeValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &field::physicalPeer(handle);
        return JNI_TRUE;
    });
}
