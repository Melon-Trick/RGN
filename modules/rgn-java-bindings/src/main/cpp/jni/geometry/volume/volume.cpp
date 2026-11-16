// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "controls.h"
#include "volume_controls.h"
#include "external.h"
#include "../values.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_geometry_volume_NativeVolume.h"
#include <rgn/support/quota_resource.h>
#include <limits>

namespace rgn_java::jni::volume {
namespace {
VolumePeer& peer(jlong handle) {
    return *reinterpret_cast<VolumePeer*>(static_cast<std::uintptr_t>(handle));
}
void reserveLocals(JNIEnv& env) {
    checked(env, env.EnsureLocalCapacity(128) == JNI_OK ? jboolean{true} : jboolean{false});
}
// The callback and JNIEnv are borrowed in the current synchronous entry only.
// O(1) local references per offer/classification, independently of tree size.
// Native tree traversal and cooperative host/JVM/allocator costs are excluded.
template <class Result, class Operation>
Result callback(JNIEnv& env, Result failure, Operation&& operation, jobject* retained = nullptr) {
    auto& call = *Call::current();
    if (call.failed())
        return failure;
    LocalFrame frame(env, 64);
    if (!frame.valid()) {
        call.capture(frame);
        return failure;
    }
    auto result =
        invokeValue<std::optional<Result>>(env, [&] { return std::optional<Result>{operation()}; });
    // Only a terminal visitor reply escapes. O(1) local refs for the whole query
    // beyond the current callback frame, including if a provider ignores stop.
    if (retained && result && *retained && !env.ExceptionCheck())
        *retained = frame.pop(*retained);
    call.capture(frame);
    if (call.failed() || !result) {
        if (retained)
            *retained = nullptr;
        return failure;
    }
    return *result;
}
Kind debit(jlong declaredWork, rgn::WorkBudget& work) {
    if (declaredWork < 0)
        return Kind::callbackFailure;
    return work.consume(static_cast<std::uint64_t>(declaredWork)) ? Kind::ready : Kind::workLimit;
}
class Classifier final : public rgn::VolumeGeometry {
public:
    Classifier(JNIEnv& env, jobject value, rgn::SourceRevision revision)
        : env_(env), value_(value), revision_(revision) {
        const auto type =
            checked(env, env.FindClass("rgn/navigation/volume/VolumeHost$Classifier"));
        requireInstance(env, value, type);
        classify_ = checked(
            env,
            env.GetMethodID(
                type,
                "classify",
                "(Lrgn/geometry/Bounds;J)Lrgn/navigation/volume/VolumeHost$Classification;"));
        env.DeleteLocalRef(type);
    }
    rgn::SourceRevision revision() const noexcept override {
        return revision_;
    }
    rgn::VolumeCheck classify(const rgn::Aabb& bounds, rgn::WorkContext& context) override {
        return callback(
            env_, rgn::VolumeCheck{Kind::callbackFailure, rgn::VolumeRegion::unknown}, [&] {
                const auto value = env_.CallObjectMethod(
                    value_,
                    classify_,
                    geometry::bounds(env_, bounds),
                    static_cast<jlong>(context.work.limit() - context.work.used()));
                pending(env_);
                required(env_, value);
                Record result(env_, value);
                const auto reply =
                    callbackStatus(env_, result.object("status", "Lrgn/support/Status;"));
                const auto charged = debit(result.wide("work"), context.work);
                const auto status = charged == Kind::ready ? reply : charged;
                return rgn::VolumeCheck{
                    status,
                    status == Kind::ready
                        ? readRegion(
                              env_,
                              result.object("region", "Lrgn/navigation/volume/VolumeHost$Region;"))
                        : rgn::VolumeRegion::unknown};
            });
    }

private:
    JNIEnv& env_;
    jobject value_;
    rgn::SourceRevision revision_;
    jmethodID classify_{};
};
class Visitor final : public rgn::VolumeCellSink {
public:
    Visitor(JNIEnv& env, jobject value, rgn::SourceRevision revision, rgn::WorkBudget& work)
        : env_(env), value_(value), revision_(revision), work_(work) {
        const auto type = checked(env, env.FindClass("rgn/geometry/volume/VolumeGeometry$Visitor"));
        requireInstance(env, value, type);
        offer_ = checked(
            env,
            env.GetMethodID(
                type,
                "offer",
                "(Lrgn/geometry/volume/VolumeGeometry$Cell;J)Lrgn/geometry/volume/VolumeGeometry$Visit;"));
        env.DeleteLocalRef(type);
    }
    bool offer(const rgn::VolumeCell& value) override {
        if (status_ != Kind::ready)
            return false;
        if (!work_.consume(1)) {
            status_ = Kind::workLimit;
            return false;
        }
        status_ = callback(
            env_,
            Kind::callbackFailure,
            [&] {
                const auto output =
                    env_.CallObjectMethod(value_,
                                          offer_,
                                          cell(env_, value, revision_),
                                          static_cast<jlong>(work_.limit() - work_.used()));
                pending(env_);
                required(env_, output);
                Record result(env_, output);
                const auto reply = result.object("status", "Lrgn/support/Status;");
                const auto state = callbackStatus(env_, reply);
                if (const auto charged = debit(result.wide("work"), work_); charged != Kind::ready)
                    return charged;
                if (state != Kind::ready)
                    reply_ = reply;
                return state;
            },
            &reply_);
        return status_ == Kind::ready;
    }
    Kind status() const noexcept {
        return status_;
    }
    jobject reply() const noexcept {
        return reply_;
    }

private:
    JNIEnv& env_;
    jobject value_;
    rgn::SourceRevision revision_;
    rgn::WorkBudget& work_;
    jmethodID offer_{};
    Kind status_{Kind::ready};
    jobject reply_{};
};
}
rgn::VolumeBuildResult buildSparse(JNIEnv& env,
                                   rgn::SourceRevision source,
                                   jobject domain,
                                   jobject classifier,
                                   rgn::VolumeBuildLimits caps,
                                   rgn::WorkBudget& work,
                                   std::pmr::memory_resource& memory) {
    if (!source.identity || !source.revision)
        return {Kind::invalidInput, {}, {}};
    Record configured(env, domain);
    const auto bounds =
        geometry::bounds(env, configured.object("localBounds", "Lrgn/geometry/Bounds;"));
    const auto depth = configured.integer("maximumDepth");
    if (!bounds || depth < 0)
        return {Kind::invalidInput, {}, {}};
    const auto origin = geometry::vector(env, configured.object("origin", "Lrgn/geometry/Vec3;"));
    Classifier geometry(env, classifier, source);
    return rgn::SparseVolumeBuilder{}.build(geometry,
                                            {*bounds, origin, source},
                                            rgn::VolumeSettings(static_cast<std::uint32_t>(depth)),
                                            caps,
                                            work,
                                            memory);
}
jobject buildVolume(JNIEnv& env,
                    Kind outcome,
                    std::uint64_t work,
                    const rgn::VolumeBuildStatistics& facts,
                    std::shared_ptr<const rgn::Volume> value,
                    bool external,
                    std::size_t declaredExternalBytes) {
    reserveLocals(env);
    auto& call = *Call::current();
    const auto cause = call.cause();
    if (cause) {
        outcome = Kind::callbackFailure;
        value.reset();
    }
    const auto report = construct(
        env,
        "rgn/internal/jni/geometry/volume/NativeVolume$Report",
        "(Lrgn/support/Status;Lrgn/geometry/volume/VolumeGeometry$Detail;JLrgn/geometry/volume/VolumeGeometry$Statistics;JLjava/util/Optional;)V",
        status(env, statusName(outcome)),
        detail(env, outcome),
        static_cast<jlong>(work),
        statistics(env, facts),
        static_cast<jlong>(sizeof(VolumePeer)),
        optional(env, cause));
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/geometry/volume/NativeVolume$Build",
            "(Lrgn/internal/jni/geometry/volume/NativeVolume$Report;Ljava/util/Optional;)V",
            report,
            optional(env, owner));
    };
    const auto result =
        value ? publishPeer(
                    env,
                    std::make_unique<VolumePeer>(
                        VolumePeer{std::move(value), external, declaredExternalBytes}),
                    [&](jlong address) {
                        return finish(construct(
                            env, "rgn/internal/jni/geometry/volume/NativeVolume", "(J)V", address));
                    })
              : finish(nullptr);
    call.resultOwnsCause(cause);
    return result;
}
namespace {
struct Query {
    Query(Record& input)
        : work(size(input.wide("work"))), scratch(size(input.wide("scratchBytes"))),
          memory(scratch, *std::pmr::new_delete_resource()), context{work, memory} {}
    rgn::WorkBudget work;
    std::size_t scratch;
    rgn::QuotaResource memory;
    rgn::WorkContext context;
};
jobject report(JNIEnv& env,
               const rgn::Volume& volume,
               Kind outcome,
               const rgn::VolumeQueryStatistics& facts,
               const rgn::WorkBudget& work,
               Kind callbackStatus = Kind::ready,
               std::optional<Kind> traversal = {},
               jobject visitorReply = nullptr) {
    reserveLocals(env);
    const auto revision = volume.revision();
    const auto cause = Call::current()->cause();
    if (cause) {
        outcome = Kind::callbackFailure;
        callbackStatus = Kind::callbackFailure;
        visitorReply = nullptr;
    }
    return construct(
        env,
        "rgn/internal/jni/geometry/volume/NativeVolume$QueryReport",
        "(Lrgn/support/Status;Lrgn/geometry/volume/VolumeGeometry$Detail;Lrgn/support/Revision;JJJJLrgn/support/Status;Ljava/util/Optional;)V",
        status(env, statusName(outcome)),
        detail(env, traversal.value_or(outcome)),
        movement::revision(env, revision),
        static_cast<jlong>(work.used()),
        static_cast<jlong>(facts.peakTemporaryBytes),
        static_cast<jlong>(facts.visitedCells),
        static_cast<jlong>(facts.offeredCells),
        visitorReply ? visitorReply : status(env, statusName(callbackStatus)),
        optional(env, cause));
}
jobject cellResult(JNIEnv& env,
                   const rgn::Volume& volume,
                   const rgn::VolumeCellResult& value,
                   const rgn::WorkBudget& work) {
    const auto revision = volume.revision();
    const auto copiedReport = report(env, volume, value.status, value.statistics, work);
    const auto output = construct(
        env,
        "rgn/internal/jni/geometry/volume/NativeVolume$CellResult",
        "(Lrgn/internal/jni/geometry/volume/NativeVolume$QueryReport;Ljava/util/Optional;)V",
        copiedReport,
        optional(env,
                 value.status == Kind::ready && value.cell && !Call::current()->failed()
                     ? cell(env, *value.cell, revision)
                     : nullptr));
    Call::current()->resultOwnsCause(Call::current()->cause());
    return output;
}
}
}

using namespace rgn_java::jni;
namespace volume = rgn_java::jni::volume;
namespace geometry = rgn_java::jni::geometry;
namespace movement = rgn_java::jni::movement;
using volume::Kind;

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_geometry_volume_NativeVolume_controlsValue(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env, [&] {
        // O(1) size calculation, no traversal/copy of a volume or host partition.
        // Logical native footprints include compiler padding, exclude allocations
        // for VM objects, shared_ptr controls and allocator metadata.
        const auto infoBytes = sizeof(rgn::SourceRevision) + sizeof(rgn::Vec3) + sizeof(rgn::Aabb)
                               + sizeof(rgn::VolumeSettings) + 2 * sizeof(bool)
                               + sizeof(rgn::VolumeBuildStatistics) + sizeof(std::size_t);
        const auto locateBytes =
            sizeof(rgn::Vec3) + sizeof(rgn::VolumeCellResult) + sizeof(rgn::SourceRevision);
        const auto cellBytes =
            sizeof(rgn::VolumeCellId) + sizeof(rgn::VolumeCellResult) + sizeof(rgn::SourceRevision);
        const auto classifyBytes = sizeof(rgn::Aabb) + sizeof(rgn::VolumeRegionResult);
        const auto visitBytes = sizeof(rgn::Aabb) + sizeof(rgn::VolumeVisitResult);
        const volume::Controls controls{
            sizeof(volume::VolumePeer),
            volume::externalControlBytes(),
            sizeof(rgn::VolumeBuildInput) + sizeof(rgn::VolumeSettings)
                + sizeof(rgn::VolumeBuildLimits) + sizeof(rgn::VolumeBuildResult),
            infoBytes + sizeof(volume::VolumePeer) + 2 * sizeof(std::size_t),
            infoBytes,
            locateBytes,
            cellBytes,
            classifyBytes,
            visitBytes,
            locateBytes,
            cellBytes,
            classifyBytes,
            visitBytes,
            sizeof(rgn::VolumeCell) + sizeof(rgn::SourceRevision)};
        return generated::copyValue(*env, controls);
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_geometry_volume_NativeVolume_capturedValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jboolean>(*env, [&] {
        // Confined immutable snapshots only: O(1), no copied shared_ptr or
        // callback. This observer is not a multithread synchronization primitive.
        return static_cast<jboolean>(volume::peer(handle).value.use_count() > 1);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_volume_NativeVolume_buildValue(
    JNIEnv* env, jclass, jobject revision, jobject domain, jobject classifier, jobject limits) {
    return invoke<jobject>(*env, [&] {
        volume::reserveLocals(*env);
        Record bounded(*env, limits);
        if (volume::size(bounded.wide("maximumHandleBytes")) < sizeof(volume::VolumePeer))
            return volume::buildVolume(*env, Kind::retainedMemoryLimit, 0, {});
        rgn::WorkBudget work(volume::size(bounded.wide("work")));
        const rgn::VolumeBuildLimits caps{volume::size(bounded.wide("temporaryBytes")),
                                          volume::size(bounded.wide("retainedBytes")),
                                          volume::size(bounded.wide("cells"))};
        const auto source = movement::readRevision(*env, revision);
        auto result = volume::buildSparse(
            *env, source, domain, classifier, caps, work, *std::pmr::new_delete_resource());
        return volume::buildVolume(
            *env, result.status, work.used(), result.statistics, std::move(result.volume));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_volume_NativeVolume_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumHandleBytes) {
    return invoke<jobject>(*env, [&] {
        if (volume::size(maximumHandleBytes) < sizeof(volume::VolumePeer))
            return volume::buildVolume(*env, Kind::retainedMemoryLimit, 0, {});
        const auto& source = volume::peer(handle);
        const auto issue = source.external ? volume::externalHealth(*source.value) : Kind::ready;
        return volume::buildVolume(*env,
                                   issue,
                                   0,
                                   source.value->statistics(),
                                   issue == Kind::ready ? source.value : nullptr,
                                   source.external,
                                   source.declaredExternalBytes);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_geometry_volume_NativeVolume_inspectValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        volume::reserveLocals(*env);
        const auto& source = volume::peer(handle);
        volume::requireHealthy(*env, source);
        return volume::info(*env, *source.value, source.external, source.declaredExternalBytes);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_volume_NativeVolume_locateValue(
    JNIEnv* env, jclass, jlong handle, jobject point, jobject limits) {
    return invoke<jobject>(*env, [&] {
        volume::reserveLocals(*env);
        Record bounded(*env, limits);
        volume::Query query(bounded);
        const auto& value = *volume::peer(handle).value;
        const auto result = value.locate(geometry::vector(*env, point), query.context);
        return volume::cellResult(*env, value, result, query.work);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_volume_NativeVolume_cellValue(
    JNIEnv* env, jclass, jlong handle, jobject reference, jobject limits) {
    return invoke<jobject>(*env, [&] {
        volume::reserveLocals(*env);
        Record bounded(*env, limits), input(*env, reference);
        volume::Query query(bounded);
        const auto& value = *volume::peer(handle).value;
        const auto revision =
            movement::readRevision(*env, input.object("revision", "Lrgn/support/Revision;"));
        const auto id = input.wide("value");
        rgn::VolumeCellResult result{Kind::invalidInput, {}, {}};
        if (revision != value.revision())
            result.status = Kind::stale;
        else if (id >= 0
                 && static_cast<std::uint64_t>(id) <= std::numeric_limits<std::uint32_t>::max())
            result = value.cell({static_cast<std::uint32_t>(id)}, query.scratch, query.context);
        return volume::cellResult(*env, value, result, query.work);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_volume_NativeVolume_classifyValue(
    JNIEnv* env, jclass, jlong handle, jobject bounds, jobject limits) {
    return invoke<jobject>(*env, [&] {
        volume::reserveLocals(*env);
        Record bounded(*env, limits);
        volume::Query query(bounded);
        const auto& value = *volume::peer(handle).value;
        const auto local = geometry::bounds(*env, bounds);
        const auto result =
            local ? value.classify(*local, query.scratch, query.context)
                  : rgn::VolumeRegionResult{{Kind::invalidInput, rgn::VolumeRegion::unknown}, {}};
        const auto copiedReport =
            volume::report(*env, value, result.check.status, result.statistics, query.work);
        const auto output = construct(
            *env,
            "rgn/internal/jni/geometry/volume/NativeVolume$RegionResult",
            "(Lrgn/internal/jni/geometry/volume/NativeVolume$QueryReport;Ljava/util/Optional;)V",
            copiedReport,
            optional(*env,
                     result.check.status == Kind::ready && !Call::current()->failed()
                         ? volume::region(*env, result.check.region)
                         : nullptr));
        Call::current()->resultOwnsCause(Call::current()->cause());
        return output;
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_volume_NativeVolume_visitValue(
    JNIEnv* env, jclass, jlong handle, jobject bounds, jobject callback, jobject limits) {
    return invoke<jobject>(*env, [&] {
        volume::reserveLocals(*env);
        Record bounded(*env, limits);
        volume::Query query(bounded);
        const auto& value = *volume::peer(handle).value;
        const auto local = geometry::bounds(*env, bounds);
        volume::Visitor visitor(*env, callback, value.revision(), query.work);
        const auto result = local ? value.visit(*local, visitor, query.scratch, query.context)
                                  : rgn::VolumeVisitResult{Kind::invalidInput, {}};
        const auto callbackStatus = visitor.status();
        auto outcome = result.status;
        if (callbackStatus == Kind::workLimit)
            outcome = Kind::workLimit;
        else if (outcome != Kind::workLimit && callbackStatus != Kind::ready
                 && callbackStatus != Kind::stopped)
            outcome = Kind::callbackFailure;
        const auto output = volume::report(*env,
                                           value,
                                           outcome,
                                           result.statistics,
                                           query.work,
                                           callbackStatus,
                                           result.status,
                                           visitor.reply());
        Call::current()->resultOwnsCause(Call::current()->cause());
        return output;
    });
}
JNIEXPORT void JNICALL
Java_rgn_internal_jni_geometry_volume_NativeVolume_destroyValue(JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &volume::peer(handle);
        return true;
    });
}
