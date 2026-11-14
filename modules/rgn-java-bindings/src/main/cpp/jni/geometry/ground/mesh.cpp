// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "controls.h"
#include "geometry_controls.h"
#include "../../navigation/values.h"
#include "../../movement/values.h"
#include "../../support/sequence.h"
#include "rgn_internal_jni_geometry_ground_NativeGroundMesh.h"
#include <rgn/support/quota_resource.h>
#include <limits>
#include <vector>

namespace rgn_java::jni::ground {
namespace {
MeshPeer& peer(jlong handle) {
    return *reinterpret_cast<MeshPeer*>(static_cast<std::uintptr_t>(handle));
}
struct Refusal {
    const char* status;
};
std::size_t inputIndex(jlong value) {
    if (value < 0)
        throw Refusal{"INVALID"};
    return navigation::size(value);
}
std::uint32_t inputId(jlong value) {
    if (value < 0 || static_cast<std::uint64_t>(value) > std::numeric_limits<std::uint32_t>::max())
        throw Refusal{"INVALID"};
    return static_cast<std::uint32_t>(value);
}
std::optional<std::uint32_t> neighbor(JNIEnv& env, jobject option) {
    required(env, option);
    const auto type = checked(env, env.FindClass("java/util/OptionalLong"));
    const auto present = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    const auto get = checked(env, env.GetMethodID(type, "getAsLong", "()J"));
    const bool hasValue = env.CallBooleanMethod(option, present);
    pending(env);
    std::optional<std::uint32_t> result;
    if (hasValue) {
        const auto value = env.CallLongMethod(option, get);
        pending(env);
        result = inputId(value);
    }
    env.DeleteLocalRef(type);
    return result;
}
jobject build(JNIEnv& env,
              const char* outcome,
              std::uint64_t work,
              std::size_t conversionPeak,
              std::optional<RasterFacts> rasterFacts = {},
              std::optional<ImportFacts> importFacts = {},
              std::shared_ptr<const rgn::GroundMesh> value = {}) {
    navigation::reserveLocals(env);
    const auto facts =
        construct(env,
                  "rgn/internal/jni/geometry/ground/NativeGroundMesh$Report",
                  "(Lrgn/support/Status;JJJLjava/util/Optional;Ljava/util/Optional;)V",
                  status(env, outcome),
                  static_cast<jlong>(work),
                  static_cast<jlong>(conversionPeak),
                  static_cast<jlong>(sizeof(MeshPeer)),
                  raster(env, rasterFacts),
                  imported(env, importFacts));
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/geometry/ground/NativeGroundMesh$Build",
            "(Lrgn/internal/jni/geometry/ground/NativeGroundMesh$Report;Ljava/util/Optional;)V",
            facts,
            optional(env, owner));
    };
    if (!value)
        return finish(nullptr);
    return publishPeer(
        env,
        std::make_unique<MeshPeer>(MeshPeer{std::move(value), rasterFacts, importFacts}),
        [&](jlong address) {
            return finish(construct(
                env, "rgn/internal/jni/geometry/ground/NativeGroundMesh", "(J)V", address));
        });
}
template <class Value, class Read>
std::pmr::vector<Value> readList(JNIEnv& env,
                                 jobject list,
                                 std::size_t maximum,
                                 rgn::WorkBudget& work,
                                 std::pmr::memory_resource& memory,
                                 Read read) {
    Sequence sequence(env);
    const auto count = sequence.count(list);
    if (count < 0)
        throw Refusal{"INVALID"};
    if (static_cast<std::size_t>(count) > maximum)
        throw Refusal{"MEMORY_LIMIT"};
    if (!work.consume(static_cast<std::uint64_t>(count)))
        throw Refusal{"WORK_LIMIT"};
    // N records: O(N) work/input bytes, fixed local references per iteration.
    // No source facade retained; native construction owns its separate copy/caps.
    // JVM/allocator/host producer costs are excluded, no per-element global roots.
    std::pmr::vector<Value> result(&memory);
    result.reserve(static_cast<std::size_t>(count));
    for (jint index = 0; index < count; ++index) {
        LocalFrame frame(env, 32);
        checked(env, frame.valid());
        result.push_back(read(sequence.at(list, index)));
    }
    return result;
}
template <class Values, class Convert>
jobject page(JNIEnv& env, Values values, jlong first, jobject limits, Convert convert) {
    navigation::reserveLocals(env);
    Record bounded(env, limits);
    const auto begin = navigation::size(first),
               capacity = navigation::size(bounded.integer("capacity"));
    const bool valid = begin <= values.size();
    const auto count = valid ? std::min(capacity, values.size() - begin) : 0;
    const bool admitted = valid && count <= navigation::size(bounded.wide("work"));
    const auto list =
        construct(env, "java/util/ArrayList", "(I)V", static_cast<jint>(admitted ? count : 0));
    if (admitted) {
        const auto type = checked(env, env.FindClass("java/util/ArrayList"));
        const auto add = checked(env, env.GetMethodID(type, "add", "(Ljava/lang/Object;)Z"));
        // K copied immutable records: O(K) output/time, O(1) native space, local
        // references bounded per item. Preflight writes no partial page on refusal.
        // Output JVM allocation and eventual Java collection destruction excluded.
        for (std::size_t index = 0; index < count; ++index) {
            LocalFrame frame(env, 32);
            checked(env, frame.valid());
            env.CallBooleanMethod(list, add, convert(values[begin + index]));
            pending(env);
        }
        env.DeleteLocalRef(type);
    }
    return construct(env,
                     "rgn/internal/jni/geometry/ground/NativeGroundMesh$Page",
                     "(Lrgn/support/Status;Ljava/util/List;J)V",
                     status(env,
                            !valid     ? "INVALID"
                            : admitted ? "READY"
                                       : "WORK_LIMIT"),
                     list,
                     static_cast<jlong>(admitted ? count : 0));
}
}
}
using namespace rgn_java::jni;
namespace ground = rgn_java::jni::ground;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_geometry_ground_NativeGroundMesh_controlsValue(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env, [&] {
        // O(1) native-value sizes; no allocation or traversal of mesh payload.
        // Layout padding is compiler-owned. These logical footprints exclude
        // VM objects, allocator metadata and the shared native mesh payload.
        const ground::Controls value{
            sizeof(ground::MeshPeer),
            sizeof(rgn::GroundBuildInput) + sizeof(rgn::GroundBuildLimits)
                + sizeof(rgn::GroundSettings) + sizeof(rgn::GroundBuildResult),
            sizeof(rgn::GroundTopologyInput) + sizeof(rgn::GroundImportLimits)
                + sizeof(rgn::GroundImportResult),
            sizeof(rgn::SourceRevision) + sizeof(rgn::GroundFrame) + sizeof(rgn::GroundSettings)
                + sizeof(rgn::GroundBuildStatistics) + 3 * sizeof(std::size_t),
            2 * sizeof(std::size_t) + sizeof(std::uint64_t) + sizeof(rgn::GroundBuildStatus),
            sizeof(rgn::Triangle),
            sizeof(rgn::Vec3),
            sizeof(rgn::GroundPolygon),
            sizeof(rgn::GroundCorner)};
        return generated::copyValue(*env, value);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_geometry_ground_NativeGroundMesh_buildValue(JNIEnv* env,
                                                                  jclass,
                                                                  jobject revision,
                                                                  jobject input,
                                                                  jobject limits,
                                                                  jboolean reuse,
                                                                  jobject resident) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounded(*env, limits), configured(*env, input);
        if (navigation::size(bounded.wide("maximumHandleBytes")) < sizeof(ground::MeshPeer))
            return ground::build(*env, "MEMORY_LIMIT", 0, 0);
        const auto source = movement::readRevision(*env, revision);
        if (!source.identity || !source.revision)
            return ground::build(*env, "INVALID", 0, 0);
        const auto original = optionalValue(*env, resident);
        if (original && !reuse)
            return ground::build(*env, "INVALID", 0, 0);
        const auto previous =
            original ? readPeer<ground::MeshPeer>(
                           *env, original, "rgn/internal/jni/geometry/ground/NativeGroundMesh")
                           .value
                     : nullptr;
        rgn::WorkBudget work(navigation::size(bounded.wide("work")));
        rgn::QuotaResource conversion(navigation::size(bounded.wide("inputBytes")),
                                      *std::pmr::new_delete_resource());
        try {
            const auto triangles = ground::readList<rgn::Triangle>(
                *env,
                configured.object("triangles", "Ljava/util/List;"),
                navigation::size(bounded.wide("maximumTriangles")),
                work,
                conversion,
                [&](jobject item) {
                    Record value(*env, item);
                    return rgn::Triangle{
                        geometry::vector(*env, value.object("a", "Lrgn/geometry/Vec3;")),
                        geometry::vector(*env, value.object("b", "Lrgn/geometry/Vec3;")),
                        geometry::vector(*env, value.object("c", "Lrgn/geometry/Vec3;"))};
                });
            const auto local =
                geometry::bounds(*env, configured.object("localBounds", "Lrgn/geometry/Bounds;"));
            if (!local)
                return ground::build(*env, "INVALID", work.used(), conversion.peak());
            const rgn::GroundBuildInput data{
                triangles,
                {geometry::vector(*env, configured.object("origin", "Lrgn/geometry/Vec3;")),
                 ground::up(*env,
                            configured.object("up", "Lrgn/navigation/ground/GroundRequest$Up;"))},
                *local,
                source};
            const rgn::GroundBuildLimits caps{navigation::size(bounded.wide("temporaryBytes")),
                                              navigation::size(bounded.wide("retainedBytes")),
                                              navigation::size(bounded.wide("cells"))};
            const auto settings = ground::settings(configured);
            rgn::RecastGroundBuilder builder;
            auto result =
                reuse ? builder.buildWithTopologyReuse(data,
                                                       settings,
                                                       caps,
                                                       work,
                                                       *std::pmr::new_delete_resource(),
                                                       previous.get())
                      : builder.build(data, settings, caps, work, *std::pmr::new_delete_resource());
            return ground::build(*env,
                                 ground::statusName(result.status),
                                 work.used(),
                                 conversion.peak(),
                                 ground::RasterFacts{result.status, result.statistics},
                                 {},
                                 std::move(result.mesh));
        } catch (const ground::Refusal& failure) {
            return ground::build(*env, failure.status, work.used(), conversion.peak());
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return ground::build(*env, "MEMORY_LIMIT", work.used(), conversion.peak());
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_ground_NativeGroundMesh_importValue(
    JNIEnv* env, jclass, jobject input, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounded(*env, limits), configured(*env, input);
        if (navigation::size(bounded.wide("maximumHandleBytes")) < sizeof(ground::MeshPeer))
            return ground::build(*env, "MEMORY_LIMIT", 0, 0);
        rgn::WorkBudget work(navigation::size(bounded.wide("work")));
        rgn::QuotaResource conversion(navigation::size(bounded.wide("inputBytes")),
                                      *std::pmr::new_delete_resource());
        try {
            const rgn::GroundImportLimits caps{navigation::size(bounded.wide("maximumVertices")),
                                               navigation::size(bounded.wide("maximumPolygons")),
                                               navigation::size(bounded.wide("maximumCorners")),
                                               navigation::size(bounded.wide("retainedBytes"))};
            const auto vertices = ground::readList<rgn::Vec3>(
                *env,
                configured.object("vertices", "Ljava/util/List;"),
                caps.maximumVertices,
                work,
                conversion,
                [&](jobject item) { return geometry::vector(*env, item); });
            const auto polygons = ground::readList<rgn::GroundPolygon>(
                *env,
                configured.object("polygons", "Ljava/util/List;"),
                caps.maximumPolygons,
                work,
                conversion,
                [&](jobject item) {
                    Record value(*env, item);
                    return rgn::GroundPolygon{
                        ground::inputIndex(value.wide("firstCorner")),
                        ground::inputIndex(value.wide("cornerCount")),
                        geometry::vector(*env, value.object("center", "Lrgn/geometry/Vec3;"))};
                });
            const auto corners = ground::readList<rgn::GroundCorner>(
                *env,
                configured.object("corners", "Ljava/util/List;"),
                caps.maximumCorners,
                work,
                conversion,
                [&](jobject item) {
                    Record value(*env, item);
                    return rgn::GroundCorner{
                        ground::inputId(value.wide("vertex")),
                        ground::neighbor(*env,
                                         value.object("neighbor", "Ljava/util/OptionalLong;"))};
                });
            auto result = rgn::importGroundMesh(
                {vertices,
                 polygons,
                 corners,
                 {geometry::vector(*env, configured.object("origin", "Lrgn/geometry/Vec3;")),
                  ground::up(*env,
                             configured.object("up", "Lrgn/navigation/ground/GroundRequest$Up;"))},
                 ground::settings(
                     *env,
                     configured.object("settings", "Lrgn/geometry/ground/GroundMesh$Settings;")),
                 movement::readRevision(*env,
                                        configured.object("revision", "Lrgn/support/Revision;"))},
                caps,
                work,
                *std::pmr::new_delete_resource());
            return ground::build(
                *env,
                ground::statusName(result.status),
                work.used(),
                conversion.peak(),
                {},
                ground::ImportFacts{result.status, result.issue, result.element, result.statistics},
                std::move(result.mesh));
        } catch (const ground::Refusal& failure) {
            return ground::build(*env, failure.status, work.used(), conversion.peak());
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return ground::build(*env, "MEMORY_LIMIT", work.used(), conversion.peak());
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_ground_NativeGroundMesh_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumHandleBytes) {
    return invoke<jobject>(*env, [&] {
        if (navigation::size(maximumHandleBytes) < sizeof(ground::MeshPeer))
            return ground::build(*env, "MEMORY_LIMIT", 0, 0);
        const auto& value = ground::peer(handle);
        // O(1) shared immutable mesh; inherited phase facts, no new geometry/table.
        // Final-owner retirement, control allocations and JVM costs are excluded.
        return ground::build(*env, "READY", 0, 0, value.raster, value.imported, value.value);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_ground_NativeGroundMesh_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto& value = ground::peer(handle);
        return construct(
            *env,
            "rgn/internal/jni/geometry/ground/NativeGroundMesh$Info",
            "(Lrgn/navigation/ground/GroundSampling$Mesh;Ljava/util/Optional;Ljava/util/Optional;)V",
            ground::metadata(*env, *value.value),
            ground::raster(*env, value.raster),
            ground::imported(*env, value.imported));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_ground_NativeGroundMesh_verticesValue(
    JNIEnv* env, jclass, jlong handle, jlong first, jobject limits) {
    return invoke<jobject>(*env, [&] {
        return ground::page(*env,
                            ground::peer(handle).value->vertices(),
                            first,
                            limits,
                            [&](const rgn::Vec3& value) { return geometry::vector(*env, value); });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_ground_NativeGroundMesh_polygonsValue(
    JNIEnv* env, jclass, jlong handle, jlong first, jobject limits) {
    return invoke<jobject>(*env, [&] {
        return ground::page(
            *env,
            ground::peer(handle).value->polygons(),
            first,
            limits,
            [&](const rgn::GroundPolygon& value) { return ground::polygon(*env, value); });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_geometry_ground_NativeGroundMesh_cornersValue(
    JNIEnv* env, jclass, jlong handle, jlong first, jobject limits) {
    return invoke<jobject>(*env, [&] {
        return ground::page(
            *env,
            ground::peer(handle).value->corners(),
            first,
            limits,
            [&](const rgn::GroundCorner& value) { return ground::corner(*env, value); });
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_geometry_ground_NativeGroundMesh_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &ground::peer(handle);
        return true;
    });
}
