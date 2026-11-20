// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "geometry_provider.h"
#include "streaming.h"
#include "configuration.h"
#include "../values.h"
#include "../../geometry/ground/values.h"
#include "../../geometry/rotation_values.h"
#include "../../geometry/volume/volume.h"
#include "../../movement/values.h"
#include "../../support/callback_dispatch.h"
#include "../../support/list_cursor.h"
#include "../../support/sequence.h"
#include <rgn/planning/regional_geometry.h>
#include <rgn/support/quota_resource.h>
#include <bit>
#include <cmath>
#include <vector>

namespace rgn_java::jni::navigation::regional {
namespace {
using Status = rgn::SearchSourceStatus;

// Logical transfer costs from the existing x64 public contract. PMR accounts
// for the actual temporary/retained native storage separately.
constexpr auto triangleBytes = 9 * sizeof(double);
constexpr auto stateBytes =
    6 * sizeof(double) + 2 * sizeof(std::uint64_t) + 2 * sizeof(std::uint32_t);
constexpr auto movementBytes =
    8 * sizeof(double) + 2 * sizeof(std::uint64_t) + 4 * sizeof(std::uint32_t);
constexpr auto variantBytes = 3 * sizeof(double) + sizeof(std::uint64_t);
constexpr auto volumeMovementBytes = movementBytes + sizeof(double);

struct Refusal {
    Status status;
};

class Rows {
public:
    Rows(Record& input, Sequence& sequence, const char* field)
        : Rows(sequence, input.object(field, "Ljava/util/List;")) {}
    Rows(Sequence& sequence, jobject value) : value_(value), count_(sequence.count(value_)) {
        if (count_ < 0)
            throw Refusal{Status::invalid};
    }
    std::size_t count() const noexcept {
        return static_cast<std::size_t>(count_);
    }
    void charge(std::size_t& bytes, std::size_t width) const {
        if (count() > bytes / width)
            throw Refusal{Status::memoryLimit};
        bytes -= count() * width;
    }
    template <class Read>
    void each(JNIEnv& env, const char* typeName, Read read) const {
        const auto expected = checked(env, env.FindClass(typeName));
        ListCursor cursor(env, value_);
        // O(N) cursor advances and O(1) temporary JNI references for N rows.
        // Callers reserve native result storage under their window resource.
        for (jint index = 0; index < count_; ++index) {
            LocalFrame frame(env, 64);
            checked(env, frame.valid());
            if (!cursor.hasNext())
                throw Refusal{Status::invalid};
            const auto item = cursor.next();
            requireInstance(env, item, expected);
            read(item);
        }
        if (cursor.hasNext())
            throw Refusal{Status::invalid};
        env.DeleteLocalRef(expected);
    }

private:
    jobject value_;
    jint count_;
};

struct Input {
    JNIEnv& env;
    jclass bridge;
    jmethodID description;
    rgn::SourceRevision revision;
    rgn::MovementBody body;
    std::size_t transferBytes;
    rgn::WorkBudget& work;
    std::pmr::memory_resource& memory;
    const rgn::NavigationConfiguration* configuration;
};

class Choices {
public:
    Choices(Input& input, const Rows& references, std::size_t maximumChoices)
        : durations_(&input.memory), values_(&input.memory) {
        if (references.count() > maximumChoices)
            throw Refusal{Status::memoryLimit};
        references.charge(input.transferBytes, sizeof(rgn::SourceRevision));
        values_.reserve(references.count());
        // R references, M profile entries, K key bytes and D durations: only
        // R choice views plus the current key are staged. Comparison work is
        // debited by the common profile lookup and duplicate checks.
        references.each(
            input.env, "rgn/navigation/regional/RegionalMovementReference", [&](jobject row) {
                Record reference(input.env, row);
                const auto found = readMovementReference(
                    input.env,
                    static_cast<jstring>(reference.object("key", "Ljava/lang/String;")),
                    movement::readRevision(input.env,
                                           reference.object("model", "Lrgn/support/Revision;")),
                    *input.configuration,
                    input.transferBytes,
                    input.work,
                    input.memory);
                if (!found.entry)
                    throw Refusal{found.status};
                auto choice = found.entry->choice();
                const auto checked = rgn::checkDistinctMovementChoice(values_, choice, input.work);
                if (checked != Status::ready)
                    throw Refusal{checked};
                values_.push_back(std::move(choice));
            });
    }
    Choices(Input& input, const Rows& rows, bool controlled)
        : durations_(&input.memory), values_(&input.memory) {
        durations_.reserve(rows.count());
        values_.reserve(rows.count());
        auto& env = input.env;
        rows.each(
            env,
            controlled ? "rgn/navigation/volume/VolumeRequest$Move" : "rgn/movement/CubicMovement",
            [&](jobject row) {
                std::optional<double> acceleration;
                auto cubic = row;
                if (controlled) {
                    Record move(env, row);
                    acceleration = move.number("maximumControlAcceleration");
                    cubic = move.object("movement", "Lrgn/movement/CubicMovement;");
                }
                Record item(env, cubic);
                const auto model =
                    movement::readRevision(env, item.object("model", "Lrgn/support/Revision;"));
                const auto declared = movement::description(
                    env,
                    checked(env,
                            env.CallStaticObjectMethod(input.bridge, input.description, cubic)));
                auto built = rgn::MovementBuilder()
                                 .kinematics(declared.limits, declared.metric)
                                 .objective(declared.objective)
                                 .contacts(declared.contact, declared.endpoints)
                                 .velocityTransfer(std::nullopt)
                                 .controlAcceleration(acceleration)
                                 .build(model);
                if (!built.model)
                    throw Refusal{built.status == rgn::MovementStatus::allocationFailure
                                      ? Status::allocationFailure
                                      : Status::invalid};
                durations_.push_back(item.number("duration"));
                values_.push_back({std::move(built.model),
                                   item.number("generationDistance"),
                                   {&durations_.back(), 1}});
            });
    }
    std::span<const rgn::MovementChoice> values() const noexcept {
        return values_;
    }

private:
    // M choices: O(M) temporary vectors under the window quota, stable
    // duration spans after exact reserve. Core source builders copy choices;
    // immutable model data own their own lifetime for the published plan.
    std::pmr::vector<double> durations_;
    std::pmr::vector<rgn::MovementChoice> values_;
};

std::optional<Choices> readSelectedChoices(Input& input,
                                           Record& detail,
                                           Sequence& sequence,
                                           const Rows& declared,
                                           std::size_t maximumChoices) {
    const auto selected =
        optionalValue(input.env, detail.object("selection", "Ljava/util/Optional;"));
    if (bool(input.configuration) != bool(selected))
        throw Refusal{Status::unsupported};
    if (!selected)
        return {};
    if (declared.count())
        throw Refusal{Status::invalid};
    return std::optional<Choices>(std::in_place, input, Rows(sequence, selected), maximumChoices);
}

void chargeDecode(Input& input, std::uint64_t rows) {
    // The C25 contract charges once for reading rows and once for native input
    // preparation. Keep the same total under the caller's cumulative grant.
    if (!input.work.consume(rows) || !input.work.consume(rows))
        throw Refusal{Status::workLimit};
}

class Sampler final : public rgn::GroundStateSampler {
public:
    Sampler(Input& input, jobject sampler)
        : revision_(input.revision),
          dispatch_(input.env,
                    sampler,
                    "rgn/internal/jni/navigation/regional/NativeRegionCallbacks",
                    64) {
        sample_ = dispatch_.method(
            input.env,
            "sampleGround",
            "(Lrgn/navigation/ground/GroundHost$Sampler;ILrgn/geometry/Vec3;J)Lrgn/navigation/ground/GroundHost$Sample;");
    }
    rgn::SourceRevision revision() const noexcept override {
        return revision_;
    }
    Status sample(const rgn::GroundMesh& mesh,
                  std::uint32_t polygon,
                  rgn::Vec3 local,
                  rgn::GroundStateSink& sink,
                  rgn::WorkContext& context) override {
        const auto world = mesh.frame().toWorld(local);
        if (!world)
            return Status::numericRange;
        if (!context.work.consume(1))
            return Status::workLimit;
        return dispatch_.call(
            Status::callbackFailure, [&](JNIEnv& env, jclass type, jobject sampler) {
                const auto result =
                    checked(env,
                            env.CallStaticObjectMethod(
                                type,
                                sample_,
                                sampler,
                                std::bit_cast<jint>(polygon),
                                geometry::vector(env, *world),
                                static_cast<jlong>(context.work.limit() - context.work.used())));
                Record sampled(env, result);
                const auto used = sampled.wide("work");
                if (used < 0)
                    return Status::callbackFailure;
                if (!context.work.consume(static_cast<std::uint64_t>(used)))
                    return Status::workLimit;
                const auto status = sampled.object("status", "Lrgn/support/Status;");
                const auto is = [&](const char* name) {
                    return enumMatches(
                        env, status, "rgn/support/Status", name, "Lrgn/support/Status;");
                };
                if (is("READY")) {
                    const auto state =
                        movement::readState(env, sampled.object("state", "Lrgn/movement/State;"));
                    return state.position.finite() && state.velocity.finite() && sink.offer(state)
                               ? Status::ready
                               : Status::invalid;
                }
                if (is("ABSENT"))
                    return Status::ready;
                if (is("UNSUPPORTED"))
                    return Status::unsupported;
                if (is("STALE"))
                    return Status::stale;
                if (is("MISSING_DATA"))
                    return Status::missingData;
                if (is("WORK_LIMIT"))
                    return Status::workLimit;
                return Status::callbackFailure;
            });
    }

private:
    rgn::SourceRevision revision_;
    CallbackDispatch dispatch_;
    jmethodID sample_{};
};

Status sourceStatus(rgn::GroundBuildStatus result) {
    using enum rgn::GroundBuildStatus;
    switch (result) {
        case built:
            return Status::ready;
        case empty:
        case invalidInput:
        case invalidSettings:
            return Status::invalid;
        case precisionLoss:
        case numericRange:
            return Status::numericRange;
        case workLimit:
            return Status::workLimit;
        case cellLimit:
        case temporaryMemoryLimit:
        case retainedMemoryLimit:
            return Status::memoryLimit;
        case allocationFailure:
            return Status::allocationFailure;
        default:
            return Status::callbackFailure;
    }
}
Status sourceStatus(rgn::VolumeStatus result) {
    using enum rgn::VolumeStatus;
    switch (result) {
        case ready:
            return Status::ready;
        case outside:
        case invalidInput:
        case invalidSettings:
            return Status::invalid;
        case numericRange:
            return Status::numericRange;
        case workLimit:
            return Status::workLimit;
        case cellLimit:
        case temporaryMemoryLimit:
        case retainedMemoryLimit:
            return Status::memoryLimit;
        case allocationFailure:
            return Status::allocationFailure;
        case stale:
            return Status::stale;
        case missingData:
            return Status::missingData;
        case unsupported:
            return Status::unsupported;
        default:
            return Status::callbackFailure;
    }
}

rgn::GroundBuildResult
buildGround(Input& input, Record& mesh, rgn::GroundBuildLimits limits, const Rows& rows) {
    auto& env = input.env;
    const auto bounds = geometry::bounds(env, mesh.object("localBounds", "Lrgn/geometry/Bounds;"));
    if (!bounds)
        return {rgn::GroundBuildStatus::invalidInput, {}, {}};
    std::pmr::vector<rgn::Triangle> triangles(&input.memory);
    triangles.reserve(rows.count());
    rows.each(env, "rgn/geometry/Triangle", [&](jobject value) {
        Record row(env, value);
        triangles.push_back({geometry::vector(env, row.object("a", "Lrgn/geometry/Vec3;")),
                             geometry::vector(env, row.object("b", "Lrgn/geometry/Vec3;")),
                             geometry::vector(env, row.object("c", "Lrgn/geometry/Vec3;"))});
    });
    return rgn::RecastGroundBuilder{}.build(
        {triangles,
         {geometry::vector(env, mesh.object("origin", "Lrgn/geometry/Vec3;")),
          ground::up(env, mesh.object("up", "Lrgn/navigation/ground/GroundRequest$Up;"))},
         *bounds,
         input.revision},
        ground::settings(mesh),
        limits,
        input.work,
        input.memory);
}

rgn::RegionalGeometryBuild
readGround(Input& input, Record& detail, std::optional<rgn::RegionalGeometryLease> lease) {
    auto& env = input.env;
    Record limits(
        env, detail.object("limits", "Lrgn/navigation/regional/RegionalGeometry$GroundLimits;"));
    Sequence sequence(env);
    const Rows anchors(detail, sequence, "anchors"), moves(detail, sequence, "moves");
    if (!anchors.count())
        return {Status::invalid, {}};
    if (moves.count() > size(limits.wide("movementChoices")))
        return {Status::memoryLimit, {}};
    std::optional<Record> mesh;
    std::optional<Rows> triangles;
    if (!lease) {
        mesh.emplace(env, detail.object("mesh", "Lrgn/navigation/ground/GroundRequest$Mesh;"));
        triangles.emplace(*mesh, sequence, "triangles");
        triangles->charge(input.transferBytes, triangleBytes);
    }
    anchors.charge(input.transferBytes, stateBytes);
    moves.charge(input.transferBytes, movementBytes);
    chargeDecode(input, (triangles ? triangles->count() : 0) + anchors.count() + moves.count());
    auto choices =
        readSelectedChoices(input, detail, sequence, moves, size(limits.wide("movementChoices")));
    std::unique_ptr<rgn::GroundMesh> geometry;
    if (!lease) {
        auto built = buildGround(input,
                                 *mesh,
                                 {size(limits.wide("meshTemporaryBytes")),
                                  size(limits.wide("meshRetainedBytes")),
                                  size(limits.wide("meshCells"))},
                                 *triangles);
        if (!built.mesh)
            return {sourceStatus(built.status), {}};
        geometry = std::move(built.mesh);
    }
    std::pmr::vector<rgn::MovementState> states(&input.memory);
    states.reserve(anchors.count());
    anchors.each(env, "rgn/movement/State", [&](jobject item) {
        auto state = movement::readState(env, item);
        if (!state.position.finite() || !state.velocity.finite())
            throw Refusal{Status::invalid};
        states.push_back(state);
    });
    if (!choices)
        choices.emplace(input, moves, false);
    Sampler sampler(input, detail.object("sampler", "Lrgn/navigation/ground/GroundHost$Sampler;"));
    const auto prepare = [&](auto value) {
        return rgn::buildRegionalGroundSource(
            std::move(value),
            sampler,
            states,
            choices->values(),
            input.body,
            {detail.number("edgeSpacing"), detail.number("projectionDistance")},
            {size(limits.wide("sourceStates")), size(limits.wide("sourceBytes"))},
            input.revision,
            input.work,
            input.memory);
    };
    return lease ? prepare(std::move(*lease)) : prepare(std::move(geometry));
}

rgn::RegionalGeometryBuild
readVolume(Input& input, Record& detail, std::optional<rgn::RegionalGeometryLease> lease) {
    auto& env = input.env;
    Record limits(
        env, detail.object("limits", "Lrgn/navigation/regional/RegionalGeometry$VolumeLimits;"));
    Sequence sequence(env);
    const Rows variants(detail, sequence, "variants"), moves(detail, sequence, "moves");
    if (!variants.count())
        return {Status::invalid, {}};
    variants.charge(input.transferBytes, variantBytes);
    moves.charge(input.transferBytes, volumeMovementBytes);
    chargeDecode(input, variants.count() + moves.count());
    auto choices =
        readSelectedChoices(input,
                            detail,
                            sequence,
                            moves,
                            input.configuration ? input.configuration->movements().size() : 0);
    const auto entry = movement::readState(env, detail.object("entry", "Lrgn/movement/State;"));
    const auto exit = movement::readState(env, detail.object("exit", "Lrgn/movement/State;"));
    if (entry == exit || !entry.position.finite() || !entry.velocity.finite()
        || !exit.position.finite() || !exit.velocity.finite())
        return {Status::invalid, {}};
    std::unique_ptr<rgn::Volume> geometry;
    if (!lease) {
        auto built = volume::buildSparse(
            env,
            input.revision,
            detail.object("domain", "Lrgn/navigation/volume/VolumeRequest$Domain;"),
            detail.object("classifier", "Lrgn/navigation/volume/VolumeHost$Classifier;"),
            {size(limits.wide("temporaryBytes")),
             size(limits.wide("retainedBytes")),
             size(limits.wide("cells"))},
            input.work,
            input.memory);
        if (!built.volume)
            return {sourceStatus(built.status), {}};
        geometry = std::move(built.volume);
    }
    std::pmr::vector<rgn::VolumeMovementVariant> states(&input.memory);
    states.reserve(variants.count());
    variants.each(env, "rgn/navigation/volume/VolumeRequest$Variant", [&](jobject item) {
        Record row(env, item);
        states.push_back({geometry::vector(env, row.object("velocity", "Lrgn/geometry/Vec3;")),
                          std::bit_cast<std::uint64_t>(row.wide("hostState"))});
    });
    if (!choices)
        choices.emplace(input, moves, true);
    const auto prepare = [&](auto value) {
        return rgn::buildRegionalVolumeSource(std::move(value),
                                              entry,
                                              exit,
                                              states,
                                              choices->values(),
                                              input.body,
                                              {size(limits.wide("sourceBytes")),
                                               size(limits.wide("sourceScratchBytes")),
                                               size(limits.wide("proposalsPerState"))},
                                              input.revision,
                                              input.work,
                                              input.memory);
    };
    return lease ? prepare(std::move(*lease)) : prepare(std::move(geometry));
}
}

rgn::RegionalGeometryProduct buildStreamingGeometry(JNIEnv& env,
                                                    jobject geometry,
                                                    const rgn::RegionalGeometryKey& key,
                                                    rgn::RegionalGeometryReservation reservation,
                                                    rgn::WorkBudget& work,
                                                    std::pmr::memory_resource& memory) {
    const auto ground = key.domain == rgn::NavigationSourceDomain::ground;
    const auto control = ground ? rgn::RecastGroundBuilder::controlBytes()
                                : rgn::SparseVolumeBuilder::controlBytes();
    if (reservation.maximumExternalBytes < control)
        return {Status::memoryLimit, {}};
    try {
        const auto type =
            checked(env,
                    env.FindClass(ground ? "rgn/navigation/regional/RegionalStreaming$Ground"
                                         : "rgn/navigation/regional/RegionalStreaming$Volume"));
        requireInstance(env, geometry, type);
        Record detail(env, geometry);
        Record limits(
            env,
            detail.object("limits", "Lrgn/navigation/regional/RegionalStreaming$GeometryLimits;"));
        const auto temporary = size(limits.wide("temporaryBytes"));
        const auto retained = size(limits.wide("retainedBytes"));
        const auto cells = size(limits.wide("cells"));
        if (ground) {
            Record mesh(env, detail.object("mesh", "Lrgn/navigation/ground/GroundRequest$Mesh;"));
            Sequence sequence(env);
            const Rows rows(mesh, sequence, "triangles");
            Input input{env,
                        nullptr,
                        nullptr,
                        key.region,
                        {},
                        reservation.maximumResourceBytes,
                        work,
                        memory,
                        nullptr};
            rows.charge(input.transferBytes, triangleBytes);
            chargeDecode(input, rows.count());
            auto built = buildGround(input, mesh, {temporary, retained, cells}, rows);
            return {sourceStatus(built.status), std::move(built.mesh)};
        }
        auto built = volume::buildSparse(
            env,
            key.region,
            detail.object("domain", "Lrgn/navigation/volume/VolumeRequest$Domain;"),
            detail.object("classifier", "Lrgn/navigation/volume/VolumeHost$Classifier;"),
            {temporary, retained, cells},
            work,
            memory);
        return {sourceStatus(built.status), std::move(built.volume)};
    } catch (const Refusal& refusal) {
        return {refusal.status, {}};
    }
}

rgn::RegionalMovementLoad readGeometryRegion(JNIEnv& env,
                                             jclass bridge,
                                             jmethodID description,
                                             jobject result,
                                             rgn::SourceRevision requested,
                                             const rgn::MovementWorld& world,
                                             rgn::MovementBody body,
                                             std::size_t maximumTransferBytes,
                                             rgn::WorkBudget& work,
                                             std::pmr::memory_resource& memory,
                                             const rgn::NavigationConfiguration* configuration) {
    try {
        Record load(env, result);
        const auto used = load.wide("work");
        if (used < 0)
            return {Status::invalid, {}};
        if (!work.consume(static_cast<std::uint64_t>(used)))
            return {Status::workLimit, {}};
        const auto status = readAvailability(
            env, load.object("status", "Lrgn/navigation/search/SearchSpace$Availability;"));
        if (status != Status::ready)
            return {status, {}};
        Record region(env,
                      load.object("region", "Lrgn/navigation/regional/RegionalGeometry$Region;"));
        const auto revision =
            movement::readRevision(env, region.object("revision", "Lrgn/support/Revision;"));
        if (revision != requested)
            return {Status::stale, {}};
        const auto bounds = geometry::bounds(env, region.object("bounds", "Lrgn/geometry/Bounds;"));
        const auto translation =
            geometry::vector(env, region.object("translation", "Lrgn/geometry/Vec3;"));
        if (!bounds || !translation.finite())
            return {Status::invalid, {}};
        rgn::RigidRotation rotation;
        std::optional<double> positionError, velocityError;
        if (const auto placement =
                optionalValue(env, region.object("rotation", "Ljava/util/Optional;"))) {
            Record frame(env, placement);
            const auto decoded =
                geometry::readRotation(env, frame.object("rotation", "Lrgn/geometry/Rotation;"));
            positionError = frame.number("maximumPositionError");
            velocityError = frame.number("maximumVelocityError");
            if (!decoded || !std::isfinite(*positionError) || *positionError < 0
                || !std::isfinite(*velocityError) || *velocityError < 0)
                return {Status::invalid, {}};
            rotation = *decoded;
        }
        const auto source =
            region.object("source", "Lrgn/navigation/regional/RegionalGeometry$Source;");
        Record detail(env, source);
        const auto groundType =
            checked(env, env.FindClass("rgn/navigation/regional/RegionalGeometry$Ground"));
        const bool ground = env.IsInstanceOf(source, groundType);
        const auto domain =
            ground ? rgn::NavigationSourceDomain::ground : rgn::NavigationSourceDomain::volume;
        std::optional<rgn::RegionalGeometryLease> lease;
        if (const auto owner = load.object(
                "stream", "Lrgn/internal/jni/navigation/regional/NativeRegionalStreaming;")) {
            if (!work.consume(1))
                return {Status::workLimit, {}};
            auto acquired = lookupStreamingGeometry(
                env,
                owner,
                load.object("key", "Lrgn/navigation/regional/RegionalStreaming$Key;"),
                requested,
                world.revision(),
                domain,
                work);
            if (acquired.status != Status::ready)
                return {acquired.status, {}};
            lease.emplace(std::move(acquired.geometry));
        }
        Input input{env,
                    bridge,
                    description,
                    revision,
                    body,
                    maximumTransferBytes,
                    work,
                    memory,
                    configuration};
        auto built = ground ? readGround(input, detail, std::move(lease))
                            : readVolume(input, detail, std::move(lease));
        if (!built.source)
            return {built.status, {}};
        return {Status::ready,
                rgn::LoadedMovementRegion{std::move(built.source),
                                          *bounds,
                                          translation,
                                          rotation,
                                          positionError,
                                          velocityError,
                                          domain}};
    } catch (const Refusal& failure) {
        return {failure.status, {}};
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return {Status::memoryLimit, {}};
    } catch (const std::bad_alloc&) {
        return {Status::allocationFailure, {}};
    }
}
}
