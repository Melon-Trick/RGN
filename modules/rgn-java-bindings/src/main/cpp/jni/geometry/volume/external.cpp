// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "external.h"
#include "values.h"
#include "../values.h"
#include "../../movement/values.h"
#include "../../support/callback_dispatch.h"
#include "../../support/query_context.h"
#include "rgn_internal_jni_geometry_volume_NativeVolume.h"
#include "rgn_internal_jni_geometry_volume_NativeVolumeCallbacks.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <cfenv>
#include <limits>

namespace rgn_java::jni::volume {
namespace {
struct InvalidMetadata {};
bool positive(const rgn::Aabb& bounds) noexcept {
    const auto a = bounds.minimum(), b = bounds.maximum();
    return a.x < b.x && a.y < b.y && a.z < b.z;
}
bool contains(const rgn::Aabb& outer, const rgn::Aabb& inner) noexcept {
    return outer.classify(inner.minimum()) == rgn::PointRelation::inside
           && outer.classify(inner.maximum()) == rgn::PointRelation::inside;
}
std::size_t count(Record& value, const char* field) {
    const auto n = value.wide(field);
    if (n < 0 || static_cast<std::uint64_t>(n) > std::numeric_limits<std::size_t>::max())
        throw InvalidMetadata{};
    return static_cast<std::size_t>(n);
}
struct Metadata {
    rgn::SourceRevision revision;
    rgn::Aabb bounds;
    rgn::Vec3 origin;
    std::uint32_t depth;
    bool known;
    rgn::VolumeBuildStatistics statistics;
    std::size_t declaredBytes;
};
Metadata readMetadata(JNIEnv& env, jobject input) {
    Record value(env, input);
    const auto revision =
        movement::readRevision(env, value.object("revision", "Lrgn/support/Revision;"));
    const auto bounds = geometry::bounds(env, value.object("localBounds", "Lrgn/geometry/Bounds;"));
    const auto origin = geometry::vector(env, value.object("origin", "Lrgn/geometry/Vec3;"));
    const auto depth = value.integer("maximumDepth");
    if (!revision.identity || !revision.revision || !bounds || !positive(*bounds)
        || !origin.finite() || !(origin + bounds->minimum()).finite()
        || !(origin + bounds->maximum()).finite() || depth < 0
        || !enumMatches(
            env,
            value.object("storageKind", "Lrgn/geometry/volume/VolumeGeometry$StorageKind;"),
            "rgn/geometry/volume/VolumeGeometry$StorageKind",
            "EXTERNAL",
            "Lrgn/geometry/volume/VolumeGeometry$StorageKind;"))
        throw InvalidMetadata{};
    Record declared(env,
                    value.object("statistics", "Lrgn/geometry/volume/VolumeGeometry$Statistics;"));
    for (const auto field : {"work",
                             "classifications",
                             "peakTemporaryBytes",
                             "retainedBytes",
                             "peakRetainedBytes",
                             "controlBytes",
                             "descriptorBytes"})
        if (declared.wide(field) != 0)
            throw InvalidMetadata{};
    rgn::VolumeBuildStatistics statistics;
    statistics.cells = count(declared, "cells");
    statistics.branches = count(declared, "branches");
    statistics.leaves = count(declared, "leaves");
    statistics.freeLeaves = count(declared, "freeLeaves");
    statistics.blockedLeaves = count(declared, "blockedLeaves");
    statistics.mixedLeaves = count(declared, "mixedLeaves");
    statistics.unknownLeaves = count(declared, "unknownLeaves");
    const auto deepest = declared.integer("deepestLeaf");
    if (deepest < 0 || deepest > depth)
        throw InvalidMetadata{};
    statistics.deepestLeaf = static_cast<std::uint32_t>(deepest);
    return {revision,
            *bounds,
            origin,
            static_cast<std::uint32_t>(depth),
            value.flag("fullyKnown"),
            statistics,
            count(value, "declaredExternalBytes")};
}
bool knownRegion(bool known, rgn::VolumeRegion region) noexcept {
    return !known
           || (region != rgn::VolumeRegion::unknown && region != rgn::VolumeRegion::mixedUnknown);
}
std::optional<rgn::VolumeCell>
readCell(JNIEnv& env, jobject input, const Metadata& metadata, bool leaf) {
    const auto type = checked(env, env.FindClass("rgn/geometry/volume/VolumeGeometry$Cell"));
    requireInstance(env, input, type);
    env.DeleteLocalRef(type);
    Record value(env, input);
    Record reference(env,
                     value.object("reference", "Lrgn/geometry/volume/VolumeGeometry$CellRef;"));
    const auto revision =
        movement::readRevision(env, reference.object("revision", "Lrgn/support/Revision;"));
    const auto id = reference.wide("value");
    const auto bounds = geometry::bounds(env, value.object("bounds", "Lrgn/geometry/Bounds;"));
    const auto region =
        readRegion(env, value.object("region", "Lrgn/navigation/volume/VolumeHost$Region;"));
    const auto depth = value.integer("depth");
    const bool isLeaf = value.flag("leaf");
    if (revision != metadata.revision || id < 0
        || static_cast<std::uint64_t>(id) > std::numeric_limits<std::uint32_t>::max() || !bounds
        || !positive(*bounds) || !contains(metadata.bounds, *bounds) || depth < 0
        || static_cast<std::uint32_t>(depth) > metadata.depth || (leaf && !isLeaf)
        || !knownRegion(metadata.known, region))
        return {};
    return rgn::VolumeCell{{static_cast<std::uint32_t>(id)},
                           *bounds,
                           region,
                           static_cast<std::uint32_t>(depth),
                           isLeaf};
}
class VisitScope {
public:
    VisitScope(rgn::WorkContext& context,
               const Metadata& input,
               rgn::VolumeCellSink* output,
               const rgn::Aabb* bounds)
        : query(context), metadata(input), sink(output), area(bounds), previous_(active) {
        active = this;
    }
    ~VisitScope() {
        active = previous_;
    }
    static VisitScope* find(JNIEnv& env, jlong token) {
        const auto* scope = QueryScope::find(env, token);
        if (!scope)
            return nullptr;
        if (!active || scope != &active->query || !active->sink || !active->area) {
            raise(env, "java/lang/IllegalStateException", "Inactive Volume visit sink");
            return nullptr;
        }
        return active;
    }
    bool offer(JNIEnv& env, jobject input) {
        if (offering_) {
            raise(env, "java/lang/IllegalStateException", "Nested Volume cell offer");
            throw JavaException{};
        }
        if (stopped || failure != Kind::ready || query.failure() != ResourceFailure::none)
            return false;
        if (!query.context().work.consume(1))
            return false;
        const auto cell = readCell(env, input, metadata, true);
        if (!cell || !area->overlaps(cell->bounds)) {
            failure = Kind::invalidInput;
            return false;
        }
        offering_ = true;
        struct Leave {
            bool& value;
            ~Leave() {
                value = false;
            }
        } leave{offering_};
        ++offered;
        try {
            stopped = !sink->offer(*cell);
            return !stopped;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure = Kind::temporaryMemoryLimit;
        } catch (const std::bad_alloc&) {
            failure = Kind::allocationFailure;
        } catch (...) {
            failure = Kind::callbackFailure;
        }
        return false;
    }
    QueryScope query;
    const Metadata& metadata;
    rgn::VolumeCellSink* sink;
    const rgn::Aabb* area;
    Kind failure{Kind::ready};
    bool stopped{};
    std::size_t offered{};

private:
    VisitScope* previous_;
    bool offering_{};
    static thread_local VisitScope* active;
};
thread_local VisitScope* VisitScope::active{};
struct Result {
    Kind status{Kind::invalidInput};
    std::optional<rgn::VolumeCell> cell;
    rgn::VolumeRegion region{rgn::VolumeRegion::unknown};
    rgn::VolumeQueryStatistics statistics;
};
class ExternalVolume final : public rgn::Volume {
public:
    ExternalVolume(JNIEnv& env,
                   jobject callback,
                   Metadata metadata,
                   std::size_t maximumScratchBytes)
        : dispatch_(env, callback, "rgn/internal/jni/geometry/volume/NativeVolumeCallbacks", 128),
          metadata_(std::move(metadata)), maximumScratchBytes_(maximumScratchBytes) {
        metadata_.statistics.controlBytes = sizeof(ExternalVolume);
        revision_ = dispatch_.method(
            env, "revision", "(Lrgn/geometry/volume/VolumeProvider;)Lrgn/support/Revision;");
        locate_ = dispatch_.method(
            env,
            "locate",
            "(Lrgn/geometry/volume/VolumeProvider;Lrgn/geometry/Vec3;J)Lrgn/geometry/volume/VolumeProvider$CellResult;");
        cell_ = dispatch_.method(
            env,
            "cell",
            "(Lrgn/geometry/volume/VolumeProvider;JJ)Lrgn/geometry/volume/VolumeProvider$CellResult;");
        classify_ = dispatch_.method(
            env,
            "classify",
            "(Lrgn/geometry/volume/VolumeProvider;Lrgn/geometry/Bounds;J)Lrgn/geometry/volume/VolumeProvider$RegionResult;");
        visit_ = dispatch_.method(
            env,
            "visit",
            "(Lrgn/geometry/volume/VolumeProvider;Lrgn/geometry/Bounds;J)Lrgn/geometry/volume/VolumeProvider$VisitResult;");
    }
    rgn::SourceRevision revision() const noexcept override {
        return dispatch_.call(
            rgn::SourceRevision{}, [&](JNIEnv& env, jclass type, jobject callback) {
                const auto value = env.CallStaticObjectMethod(type, revision_, callback);
                pending(env);
                return movement::readRevision(env, value);
            });
    }
    Kind health() const noexcept {
        const auto current = revision();
        if (Call::current() && Call::current()->failed())
            return Kind::callbackFailure;
        if (!current.identity || !current.revision)
            return Kind::invalidInput;
        if (current != metadata_.revision)
            return Kind::stale;
        return std::fegetround() == FE_TONEAREST ? Kind::ready : Kind::numericRange;
    }
    rgn::Aabb bounds() const noexcept override {
        return metadata_.bounds;
    }
    rgn::Vec3 origin() const noexcept override {
        return metadata_.origin;
    }
    rgn::VolumeSettings settings() const noexcept override {
        return rgn::VolumeSettings(metadata_.depth);
    }
    bool fullyKnown() const noexcept override {
        return metadata_.known;
    }
    const rgn::VolumeBuildStatistics& statistics() const noexcept override {
        return metadata_.statistics;
    }
    rgn::VolumeCellResult locate(rgn::Vec3 local, rgn::WorkContext& context) const override {
        if (!local.finite())
            return {Kind::invalidInput, {}, {}};
        if (metadata_.bounds.classify(local) != rgn::PointRelation::inside)
            return {Kind::outside, {}, {}};
        auto result = run(
            maximumScratchBytes_,
            context,
            nullptr,
            nullptr,
            [&](JNIEnv& env, jclass type, jobject callback, VisitScope& scope) {
                return env.CallStaticObjectMethod(
                    type, locate_, callback, geometry::vector(env, local), scope.query.token());
            },
            true,
            true,
            false);
        if (result.status == Kind::ready
            && result.cell->bounds.classify(local) != rgn::PointRelation::inside) {
            result.status = Kind::invalidInput;
            result.cell.reset();
        }
        return {result.status, result.cell, result.statistics};
    }
    rgn::VolumeCellResult
    cell(rgn::VolumeCellId id, std::size_t scratch, rgn::WorkContext& context) const override {
        auto result = run(
            scratch,
            context,
            nullptr,
            nullptr,
            [&](JNIEnv& env, jclass type, jobject callback, VisitScope& scope) {
                return env.CallStaticObjectMethod(
                    type, cell_, callback, static_cast<jlong>(id.value), scope.query.token());
            },
            true,
            false,
            false);
        if (result.status == Kind::ready && result.cell->id != id) {
            result.status = Kind::invalidInput;
            result.cell.reset();
        }
        return {result.status, result.cell, result.statistics};
    }
    rgn::VolumeRegionResult classify(const rgn::Aabb& local,
                                     std::size_t scratch,
                                     rgn::WorkContext& context) const override {
        if (!contains(metadata_.bounds, local))
            return {{Kind::outside, rgn::VolumeRegion::unknown}, {}};
        const auto result = run(
            scratch,
            context,
            nullptr,
            &local,
            [&](JNIEnv& env, jclass type, jobject callback, VisitScope& scope) {
                return env.CallStaticObjectMethod(
                    type, classify_, callback, geometry::bounds(env, local), scope.query.token());
            },
            false,
            false,
            true);
        return {{result.status, result.region}, result.statistics};
    }
    rgn::VolumeVisitResult visit(const rgn::Aabb& local,
                                 rgn::VolumeCellSink& sink,
                                 std::size_t scratch,
                                 rgn::WorkContext& context) const override {
        if (!contains(metadata_.bounds, local))
            return {Kind::outside, {}};
        const auto result = run(
            scratch,
            context,
            &sink,
            &local,
            [&](JNIEnv& env, jclass type, jobject callback, VisitScope& scope) {
                return env.CallStaticObjectMethod(
                    type, visit_, callback, geometry::bounds(env, local), scope.query.token());
            },
            false,
            false,
            false);
        return {result.status, result.statistics};
    }

private:
    template <class Operation>
    Result run(std::size_t scratch,
               rgn::WorkContext& context,
               rgn::VolumeCellSink* sink,
               const rgn::Aabb* area,
               Operation&& operation,
               bool wantsCell,
               bool leaf,
               bool wantsRegion) const {
        Result result;
        result.status = health();
        if (result.status != Kind::ready)
            return result;
        const auto before = context.work.used();
        if (!context.work.consume(1))
            return {Kind::workLimit, {}, {}, {}};
        rgn::QuotaResource memory(std::min(scratch, maximumScratchBytes_), context.memory);
        rgn::WorkContext local{context.work, memory};
        // O(1) retained descriptors / scratch bookkeeping; O(K) conversion for K offers.
        // Host partition traversal, VM/allocator costs and external payload are excluded.
        // No retained cells/tree, hidden grant or query-sized local-reference table.
        VisitScope scope(local, metadata_, sink, area);
        result.status =
            dispatch_.call(Kind::callbackFailure, [&](JNIEnv& env, jclass type, jobject callback) {
                const auto value = operation(env, type, callback, scope);
                pending(env);
                if (scope.query.failure() != ResourceFailure::none)
                    return Kind::callbackFailure;
                Record output(env, value);
                const auto status = readDetail(
                    env, output.object("detail", "Lrgn/geometry/volume/VolumeGeometry$Detail;"));
                const auto visited = output.wide("visitedCells");
                if (visited < 0
                    || static_cast<std::uint64_t>(visited)
                           > std::numeric_limits<std::size_t>::max())
                    return Kind::invalidInput;
                result.statistics.visitedCells = static_cast<std::size_t>(visited);
                if (wantsCell) {
                    const auto cell =
                        optionalValue(env, output.object("cell", "Ljava/util/Optional;"));
                    if (status != Kind::ready)
                        return cell ? Kind::invalidInput : status;
                    if (!cell)
                        return Kind::invalidInput;
                    result.cell = readCell(env, cell, metadata_, leaf);
                    return result.cell ? status : Kind::invalidInput;
                }
                if (wantsRegion) {
                    const auto region =
                        optionalValue(env, output.object("region", "Ljava/util/Optional;"));
                    if (status != Kind::ready)
                        return region ? Kind::invalidInput : status;
                    if (!region)
                        return Kind::invalidInput;
                    result.region = readRegion(env, region);
                    if (!knownRegion(metadata_.known, result.region))
                        return Kind::invalidInput;
                }
                return status;
            });
        const auto current = health();
        if (current != Kind::ready)
            result.status = current;
        if (scope.stopped)
            result.status = Kind::stopped;
        if (scope.failure != Kind::ready)
            result.status = scope.failure;
        switch (scope.query.failure()) {
            case ResourceFailure::none:
                break;
            case ResourceFailure::workLimit:
                result.status = Kind::workLimit;
                break;
            case ResourceFailure::memoryLimit:
                result.status = Kind::temporaryMemoryLimit;
                break;
            case ResourceFailure::allocationFailure:
                result.status = Kind::allocationFailure;
                break;
        }
        if (result.status != Kind::ready) {
            result.cell.reset();
            result.region = rgn::VolumeRegion::unknown;
        }
        result.statistics.work = context.work.used() - before;
        result.statistics.peakTemporaryBytes = memory.peak();
        result.statistics.offeredCells = scope.offered;
        return result;
    }
    CallbackDispatch dispatch_;
    Metadata metadata_;
    std::size_t maximumScratchBytes_;
    jmethodID revision_{}, locate_{}, cell_{}, classify_{}, visit_{};
};
}
rgn::VolumeStatus externalHealth(const rgn::Volume& value) noexcept {
    return static_cast<const ExternalVolume&>(value).health();
}
void requireHealthy(JNIEnv& env, const VolumePeer& value) {
    if (!value.external)
        return;
    const auto status = externalHealth(*value.value);
    if (status == Kind::ready)
        return;
    if (Call::current()->failed())
        throw JavaException{};
    const auto error = construct(env,
                                 "rgn/geometry/GeometryException",
                                 "(Lrgn/support/Status;)V",
                                 jni::status(env, statusName(status)));
    env.Throw(static_cast<jthrowable>(error));
    throw JavaException{};
}
}
using namespace rgn_java::jni;
namespace volume = rgn_java::jni::volume;
std::size_t volume::externalControlBytes() noexcept {
    return sizeof(ExternalVolume);
}
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_geometry_volume_NativeVolume_externalControlValue(JNIEnv* env, jclass) {
    return invokeValue<jlong>(*env,
                              [] { return static_cast<jlong>(volume::externalControlBytes()); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_volume_NativeVolume_attachValue(
    JNIEnv* env, jclass, jobject metadata, jobject callback, jobject limits) {
    return invoke<jobject>(*env, [&] {
        checked(*env, env->EnsureLocalCapacity(128) == JNI_OK ? jboolean{true} : jboolean{false});
        Record bounded(*env, limits);
        if (volume::size(bounded.wide("maximumHandleBytes")) < sizeof(volume::VolumePeer)
            || volume::size(bounded.wide("maximumControlBytes")) < sizeof(volume::ExternalVolume))
            return volume::buildVolume(*env, volume::Kind::retainedMemoryLimit, 0, {});
        try {
            auto input = volume::readMetadata(*env, metadata);
            const auto declared = input.declaredBytes;
            auto value = std::make_shared<volume::ExternalVolume>(
                *env,
                callback,
                std::move(input),
                volume::size(bounded.wide("maximumScratchBytes")));
            const auto issue = value->health();
            const auto facts = value->statistics();
            return volume::buildVolume(*env,
                                       issue,
                                       0,
                                       facts,
                                       issue == volume::Kind::ready ? value : nullptr,
                                       true,
                                       declared);
        } catch (const volume::InvalidMetadata&) {
            return volume::buildVolume(*env, volume::Kind::invalidInput, 0, {});
        }
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_geometry_volume_NativeVolumeCallbacks_offer(
    JNIEnv* env, jclass, jlong token, jobject input) {
    return invokeValue<jboolean>(*env, [&] {
        auto* scope = volume::VisitScope::find(*env, token);
        return static_cast<jboolean>(scope && scope->offer(*env, input));
    });
}
