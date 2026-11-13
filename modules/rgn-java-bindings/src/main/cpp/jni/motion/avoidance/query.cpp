// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "population.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_motion_avoidance_NativeNeighbors.h"
#include <bit>
#include <vector>

namespace rgn_java::jni::avoidance {
namespace {
std::optional<rgn::MovementBody> excluded(JNIEnv& env, jobject input) {
    const auto type = checked(env, env.FindClass("java/util/OptionalLong"));
    requireInstance(env, input, type);
    const auto present = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    const auto has = env.CallBooleanMethod(input, present);
    pending(env);
    std::optional<rgn::MovementBody> result;
    if (has) {
        const auto get = checked(env, env.GetMethodID(type, "getAsLong", "()J"));
        const auto value = env.CallLongMethod(input, get);
        pending(env);
        result = rgn::MovementBody{std::bit_cast<std::uint64_t>(value)};
    }
    env.DeleteLocalRef(type);
    return result;
}
jobject queryReport(JNIEnv& env,
                    Kind status,
                    const std::optional<rgn::NeighborQueryResult>& native,
                    bool published,
                    std::uint64_t work,
                    std::size_t peak) {
    jobject snapshot{};
    if (native) {
        const auto& v = *native;
        snapshot = construct(
            env,
            "rgn/internal/jni/motion/avoidance/NativeNeighbors$NativeResult",
            "(Lrgn/internal/jni/motion/avoidance/NativeNeighbors$Detail;JJLrgn/internal/jni/motion/avoidance/NativeNeighbors$QueryStatistics;)V",
            detail(env, v.status),
            static_cast<jlong>(v.count),
            static_cast<jlong>(v.requiredCount),
            construct(env,
                      "rgn/internal/jni/motion/avoidance/NativeNeighbors$QueryStatistics",
                      "(JJJ)V",
                      static_cast<jlong>(v.statistics.work),
                      static_cast<jlong>(v.statistics.visitedNodes),
                      static_cast<jlong>(v.statistics.testedBodies)));
    }
    return construct(env,
                     "rgn/internal/jni/motion/avoidance/NativeNeighbors$QueryResult",
                     "(Lrgn/support/Status;ZLjava/util/Optional;JJ)V",
                     publicStatus(env, status),
                     jboolean(published),
                     optional(env, snapshot),
                     static_cast<jlong>(work),
                     static_cast<jlong>(peak));
}
}
}
using namespace rgn_java::jni;
namespace avoidance = rgn_java::jni::avoidance;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_queryValue(
    JNIEnv* env, jclass, jlong handle, jobject input, jlongArray output, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto source =
            reinterpret_cast<avoidance::NeighborsPeer*>(static_cast<std::uintptr_t>(handle))->state;
        Record bounded(*env, limits), query(*env, input);
        rgn::WorkBudget work(avoidance::amount(bounded.wide("work")));
        rgn::QuotaResource memory(avoidance::amount(bounded.wide("maximumTemporaryBytes")),
                                  *std::pmr::new_delete_resource());
        avoidance::Kind kind{avoidance::Kind::invalidInput};
        std::optional<rgn::NeighborQueryResult> native;
        bool published = false;
        std::pmr::vector<jlong> values(&memory);
        try {
            const auto bounds =
                geometry::bounds(*env, query.object("envelope", "Lrgn/geometry/Bounds;"));
            if (!bounds)
                throw avoidance::Refusal{avoidance::Kind::invalidInput};
            const rgn::NeighborQuery request{
                movement::readRevision(*env, query.object("population", "Lrgn/support/Revision;")),
                movement::readRevision(*env, query.object("frame", "Lrgn/support/Revision;")),
                query.number("time"),
                *bounds,
                avoidance::excluded(*env, query.object("excluded", "Ljava/util/OptionalLong;"))};
            required(*env, output);
            const auto count = env->GetArrayLength(output);
            pending(*env);
            if (!work.consume(static_cast<std::uint64_t>(count) * 2))
                throw avoidance::Refusal{avoidance::Kind::workLimit};
            std::pmr::vector<std::size_t> indices(&memory);
            indices.resize(count);
            values.resize(count);
            native = source->source->query(request, indices, work);
            kind = native->status;
            // C output slots/K matches: O(C+K) adapter work and O(C) scratch.
            // Never alias JVM storage as size_t. Query/convert completely before
            // publishing; every refusal preserves the caller array, even after
            // native READY if its conversion credit is exhausted. BVH/VM costs separate.
            if (kind == avoidance::Kind::ready) {
                if (!work.consume(native->count))
                    throw avoidance::Refusal{avoidance::Kind::workLimit};
                for (std::size_t i = 0; i < native->count; ++i)
                    values[i] = static_cast<jlong>(indices[i]);
                published = true;
            }
        } catch (const avoidance::Refusal& e) {
            kind = e.status;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            kind = avoidance::Kind::memoryLimit;
        } catch (const std::bad_alloc&) {
            kind = avoidance::Kind::allocationFailure;
        }
        // Construct the full result before touching caller storage. A report
        // allocation/conversion failure cannot leave an unreported buffer write.
        const auto report =
            avoidance::queryReport(*env, kind, native, published, work.used(), memory.peak());
        if (published) {
            env->SetLongArrayRegion(output, 0, static_cast<jsize>(native->count), values.data());
            pending(*env);
        }
        return report;
    });
}
