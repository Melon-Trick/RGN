// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../values.h"
#include "../context/ground_sampler.h"
#include "../../geometry/ground/values.h"
#include "../../geometry/volume/values.h"
#include "../../motion/steering/values.h"
#include "../../movement/values.h"
#include "../../movement/world.h"
#include "../../support/text.h"
#include "../../../navigation/field/physical_source.h"
#include "../../../navigation/field/table_wire.h"
#include "rgn_internal_jni_navigation_field_BoundDestinationField.h"
#include <array>
#include <bit>
#include <rgn/planning/volume_movement.h>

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
struct GroundStorage {
    std::unique_ptr<rgn::GroundMesh> mesh;
    std::shared_ptr<rgn::GroundStateSampler> sampler;
};
struct PhysicalField {
    std::optional<destination::PhysicalSource> source;
    std::optional<rgn::DestinationField> table;
    rgn::DestinationFieldStatistics statistics{};
    std::size_t ownerBytes{};
};
template <class Geometry>
struct OwnedField {
    // The source retires before its borrowed geometry and optional sampler.
    Geometry geometry;
    PhysicalField field;
};
struct PhysicalPeer {
    std::shared_ptr<const PhysicalField> field;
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

struct FieldInput {
    rgn::SourceRevision source, graph, world;
    rgn::MovementBody body;
    std::array<rgn::MovementState, 2> anchors;
};

FieldInput readInput(JNIEnv& env, Record& input, jobject revisions) {
    Record keys(env, revisions);
    FieldInput value{readRevision(env, keys, "source"),
                     readRevision(env, keys, "graph"),
                     readRevision(env, input, "world"),
                     {std::bit_cast<std::uint64_t>(input.wide("body"))},
                     {movement::readState(env, input.object("start", "Lrgn/movement/State;")),
                      movement::readState(env, input.object("goal", "Lrgn/movement/State;"))}};
    const auto gravity = geometry::vector(env, input.object("gravity", "Lrgn/geometry/Vec3;"));
    if (!valid(value.source) || !valid(value.graph) || !valid(value.world) || !value.body.value
        || !gravity.finite())
        throw Refusal{"INVALID"};
    return value;
}

void admitInputs(jint first, jint moves, rgn::WorkBudget& work) {
    if (first <= 0 || moves <= 0)
        throw Refusal{"INVALID"};
    if (!work.consume(static_cast<std::uint64_t>(first))
        || !work.consume(static_cast<std::uint64_t>(moves)))
        throw Refusal{"WORK_LIMIT"};
}

class Choices {
public:
    explicit Choices(std::pmr::memory_resource& memory) : values_(&memory), durations_(&memory) {}

    enum class Domain {
        ground,
        volume
    };

    void read(JNIEnv& env, jclass ownerType, jobject values, jint count, Domain domain) {
        values_.reserve(static_cast<std::size_t>(count));
        durations_.reserve(static_cast<std::size_t>(count));
        const bool volume = domain == Domain::volume;
        const auto type = checked(env,
                                  env.FindClass(volume ? "rgn/navigation/volume/VolumeRequest$Move"
                                                       : "rgn/movement/CubicMovement"));
        const auto method = checked(
            env,
            env.GetStaticMethodID(
                ownerType,
                volume ? "volumeDescription" : "description",
                volume
                    ? "(Lrgn/navigation/volume/VolumeRequest$Move;)Lrgn/movement/MovementDescription;"
                    : "(Lrgn/movement/CubicMovement;)Lrgn/movement/MovementDescription;"));
        each(env, values, count, [&](jobject item) {
            requireInstance(env, item, type);
            const auto parameters =
                checked(env, env.CallStaticObjectMethod(ownerType, method, item));
            const auto cubic =
                volume ? Record(env, item).object("movement", "Lrgn/movement/CubicMovement;")
                       : item;
            Record choice(env, cubic);
            const auto revision = readRevision(env, choice, "model");
            const auto duration = choice.number("duration");
            const auto distance = choice.number("generationDistance");
            const auto description = movement::description(env, parameters);
            if (failure_)
                return;
            const auto model = rgn::MovementBuilder(description).build(revision, {});
            if (!model.model) {
                failure_ = model.status == rgn::MovementStatus::allocationFailure
                               ? "ALLOCATION_FAILURE"
                               : "INVALID";
                return;
            }
            durations_.push_back(duration);
            values_.push_back({model.model, distance, {&durations_.back(), 1}});
        });
    }

    std::span<const rgn::MovementChoice> values() const {
        if (failure_)
            throw Refusal{failure_};
        return values_;
    }

private:
    // Reserved once before storing spans, and kept alive until the source
    // copies its choices. O(M) bounded payload for M movement choices.
    std::pmr::vector<rgn::MovementChoice> values_;
    std::pmr::vector<double> durations_;
    const char* failure_{};
};

struct FieldBuild {
    explicit FieldBuild(std::uint64_t credits) : work(credits) {}
    rgn::WorkBudget work;
    Report report;
    std::unique_ptr<PhysicalPeer> peer;
};

template <class Geometry, class Source>
jobject finishField(JNIEnv& env,
                    FieldBuild& building,
                    std::shared_ptr<OwnedField<Geometry>> owner,
                    Source source,
                    const FieldInput& input,
                    rgn::SearchState initial,
                    rgn::SearchState destination,
                    jobject world,
                    rgn::MovementChecks checks,
                    rgn::SearchLimits limits) {
    auto& report = building.report;
    report.sourceMemory = {source.statistics.residentBytes,
                           source.statistics.peakBytes,
                           source.statistics.controlBytes};
    if (!source.source)
        return status(env, sourceStatus(source.status));
    report.source = input.source;
    report.graph = input.graph;
    report.world = input.world;
    report.initial = initial;
    report.destination = destination;
    auto captured = std::make_shared<movement::World>(env, world);
    report.ownerBytes += movement::World::controlBytes();
    auto& field = owner->field;
    field.source.emplace(
        std::move(source.source), movement::shareWorld(captured), checks, input.graph);
    auto built =
        field.source->build(destination, limits, building.work, *std::pmr::new_delete_resource());
    report.table = built.statistics;
    if (built.field && !Call::current()->failed()) {
        field.table = std::move(built.field);
        field.statistics = built.statistics;
        field.ownerBytes = report.ownerBytes;
        // The alias points at the common operations and owns the allocation
        // containing the geometry. No independent lifetime or extra control block.
        building.peer = std::make_unique<PhysicalPeer>(
            PhysicalPeer{std::shared_ptr<const PhysicalField>(std::move(owner), &field)});
    }
    return searchStatusValue(env, built.status);
}

template <class Construct>
jobject publishBuild(JNIEnv& env, jlong wireBytes, FieldBuild& building, Construct constructField) {
    auto* call = Call::current();
    jobject outcome;
    try {
        outcome = constructField();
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
    const auto facts = reportValue(env, building.report, building.work.used());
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
        building.peer
            ? publishPeer(env,
                          std::move(building.peer),
                          [&](jlong address) { return publish(owner(env, address, facts)); })
            : publish(nullptr);
    call->resultOwnsCause(cause);
    return value;
}

rgn::SearchLimits searchLimits(Record& limits) {
    return {size(limits.wide("searchStates")),
            size(limits.wide("queueEntries")),
            size(limits.wide("searchBytes"))};
}

jobject buildGround(JNIEnv& env,
                    jclass type,
                    jobject request,
                    jobject revisionInput,
                    jint triangleCount,
                    jint moveCount,
                    jobject sampler,
                    jobject world,
                    jlong wireBytes) {
    Record input(env, request);
    Record limits(env, input.object("limits", "Lrgn/navigation/ground/GroundRequest$Limits;"));
    FieldBuild building(size(limits.wide("work")));
    using Owner = OwnedField<GroundStorage>;
    building.report.ownerBytes = sizeof(Owner) + sizeof(PhysicalPeer);
    return publishBuild(env, wireBytes, building, [&] {
        auto& work = building.work;
        const auto configured = readInput(env, input, revisionInput);
        admitInputs(triangleCount, moveCount, work);
        auto& upstream = *std::pmr::new_delete_resource();
        rgn::QuotaResource conversion(size(limits.wide("inputBytes")), upstream);
        Record meshRecord(env, input.object("mesh", "Lrgn/navigation/ground/GroundRequest$Mesh;"));
        auto mesh =
            meshValue(env, meshRecord, triangleCount, configured.world, limits, work, conversion);
        const auto& raster = mesh.statistics;
        building.report.geometryMemory = {
            raster.retainedBytes, raster.peakRetainedBytes, raster.controlBytes};
        if (!mesh.mesh)
            return status(env, ground::statusName(mesh.status));

        auto field = std::make_shared<Owner>();
        field->geometry.mesh = std::move(mesh.mesh);
        field->geometry.sampler = captureGroundSampler(env, sampler);
        building.report.ownerBytes += groundSamplerControlBytes();
        Choices choices(conversion);
        choices.read(env,
                     type,
                     input.object("moves", "Ljava/util/List;"),
                     moveCount,
                     Choices::Domain::ground);
        Record settings(env,
                        input.object("settings", "Lrgn/navigation/ground/GroundRequest$Settings;"));
        auto source = rgn::buildGroundMovementSource(
            *field->geometry.mesh,
            *field->geometry.sampler,
            choices.values(),
            configured.body,
            {settings.number("edgeSpacing"), settings.number("projectionDistance")},
            {size(limits.wide("sourceStates")), size(limits.wide("sourceBytes"))},
            configured.source,
            work,
            upstream,
            configured.anchors);
        return finishField(env,
                           building,
                           std::move(field),
                           std::move(source),
                           configured,
                           {0},
                           {configured.anchors[0] == configured.anchors[1] ? 0U : 1U},
                           world,
                           {size(limits.wide("checkBytes")),
                            settings.number("positionError"),
                            settings.number("velocityError")},
                           searchLimits(limits));
    });
}

jobject buildVolumetric(JNIEnv& env,
                        jclass type,
                        jobject request,
                        jobject revisionInput,
                        jint variantCount,
                        jint moveCount,
                        jobject classifier,
                        jobject world,
                        jlong wireBytes) {
    Record input(env, request);
    Record limits(env, input.object("limits", "Lrgn/navigation/volume/VolumeRequest$Limits;"));
    Record preparation(
        env, limits.object("preparation", "Lrgn/movement/preparation/PreparationLimits;"));
    FieldBuild building(size(preparation.wide("work")));
    using Owner = OwnedField<std::unique_ptr<rgn::Volume>>;
    building.report.ownerBytes = sizeof(Owner) + sizeof(PhysicalPeer);
    return publishBuild(env, wireBytes, building, [&] {
        auto& work = building.work;
        const auto configured = readInput(env, input, revisionInput);
        if (configured.anchors[0].support || configured.anchors[1].support)
            return status(env, "INVALID");
        admitInputs(variantCount, moveCount, work);
        auto& upstream = *std::pmr::new_delete_resource();
        rgn::QuotaResource conversion(size(preparation.wide("inputBytes")), upstream);
        std::pmr::vector<rgn::VolumeMovementVariant> variants(&conversion);
        variants.reserve(static_cast<std::size_t>(variantCount));
        const auto variantType =
            checked(env, env.FindClass("rgn/navigation/volume/VolumeRequest$Variant"));
        each(env, input.object("variants", "Ljava/util/List;"), variantCount, [&](jobject item) {
            requireInstance(env, item, variantType);
            Record variant(env, item);
            variants.push_back(
                {geometry::vector(env, variant.object("velocity", "Lrgn/geometry/Vec3;")),
                 std::bit_cast<std::uint64_t>(variant.wide("hostState"))});
        });
        // Snapshot the bounded lists before the classifier can call the host.
        // A model build refusal is reported after geometry, as in the C entry.
        Choices choices(conversion);
        choices.read(env,
                     type,
                     input.object("moves", "Ljava/util/List;"),
                     moveCount,
                     Choices::Domain::volume);
        auto shape = volume::buildSparse(
            env,
            configured.world,
            input.object("domain", "Lrgn/navigation/volume/VolumeRequest$Domain;"),
            classifier,
            {size(limits.wide("volumeTemporaryBytes")),
             size(limits.wide("volumeRetainedBytes")),
             size(limits.wide("volumeCells"))},
            work,
            upstream);
        const auto& tree = shape.statistics;
        building.report.geometryMemory = {
            tree.retainedBytes, tree.peakRetainedBytes, tree.controlBytes};
        if (!shape.volume)
            return status(env,
                          shape.status == rgn::VolumeStatus::stopped
                              ? "NATIVE_FAILURE"
                              : volume::statusName(shape.status));
        auto field = std::make_shared<Owner>();
        field->geometry = std::move(shape.volume);
        auto source = rgn::buildVolumeMovementSource(*field->geometry,
                                                     configured.anchors[0],
                                                     configured.anchors[1],
                                                     variants,
                                                     choices.values(),
                                                     configured.body,
                                                     {size(limits.wide("sourceBytes")),
                                                      size(limits.wide("sourceScratchBytes")),
                                                      size(limits.wide("proposalsPerState"))},
                                                     configured.source,
                                                     work,
                                                     upstream);
        const auto initial = source.initialState, destination = source.goalState;
        Record settings(env,
                        input.object("settings", "Lrgn/navigation/volume/VolumeRequest$Settings;"));
        Record execution(
            env, settings.object("execution", "Lrgn/movement/preparation/PreparationSettings;"));
        return finishField(env,
                           building,
                           std::move(field),
                           std::move(source),
                           configured,
                           initial,
                           destination,
                           world,
                           {size(preparation.wide("checkBytes")),
                            execution.number("positionError"),
                            execution.number("velocityError")},
                           searchLimits(limits));
    });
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
                         "(JJJJJJJJJJJJ)V",
                         field::bits(physical.ground),
                         field::bits(physical.triangle),
                         field::bits(physical.move),
                         field::bits(physical.volume),
                         field::bits(physical.variant),
                         field::bits(physical.volumeMove),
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
        return field::buildGround(
            *env, type, request, revisions, triangles, moves, sampler, world, wireBytes);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_field_BoundDestinationField_volumeValue(JNIEnv* env,
                                                                         jclass type,
                                                                         jobject request,
                                                                         jobject revisions,
                                                                         jint variants,
                                                                         jint moves,
                                                                         jobject classifier,
                                                                         jobject world,
                                                                         jlong wireBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        return field::buildVolumetric(
            *env, type, request, revisions, variants, moves, classifier, world, wireBytes);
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
