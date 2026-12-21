// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "ground_sampler.h"
#include <bit>
#include "../values.h"
#include "../../support/callback_dispatch.h"
#include "../../support/query_context.h"
#include "../../geometry/ground/values.h"
#include "../../movement/values.h"
#include "../../movement/metadata.h"
#include "rgn_internal_jni_navigation_context_NativeGroundCallbacks.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::navigation {
namespace {
class SampleScope {
public:
    SampleScope(const rgn::GroundMesh& sourceMesh,
                rgn::WorkContext& context,
                rgn::GroundStateSink& sink)
        : query(context), mesh(sourceMesh), sink_(sink), previous_(active) {
        active = this;
    }
    ~SampleScope() {
        active = previous_;
    }
    static SampleScope* find(JNIEnv& env, jlong token) {
        const auto* query = QueryScope::find(env, token);
        if (!query)
            return nullptr;
        if (!active || query != &active->query) {
            raise(env, "java/lang/IllegalStateException", "Ground sink has ended");
            return nullptr;
        }
        return active;
    }
    bool offer(JNIEnv& env, jobject input) {
        if (offering_) {
            raise(env, "java/lang/IllegalStateException", "Nested Ground state offer");
            throw JavaException{};
        }
        if (stopped_ || query.failure() != ResourceFailure::none)
            return false;
        const auto state = movement::readState(env, input);
        offering_ = true;
        struct Leave {
            bool& flag;
            ~Leave() {
                flag = false;
            }
        } leave{offering_};
        // The kernel sink can refuse retained PMR growth by throwing. Keep that
        // native resource outcome local instead of manufacturing a Java OOME.
        // Only sink execution is caught; input/host exceptions retain Call's cause.
        try {
            const bool accepted = sink_.offer(state);
            stopped_ = !accepted;
            return accepted;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure_ = ResourceFailure::memoryLimit;
        } catch (const std::bad_alloc&) {
            failure_ = ResourceFailure::allocationFailure;
        }
        stopped_ = true;
        return false;
    }
    ResourceFailure failure() const noexcept {
        const auto queryFailure = query.failure();
        return queryFailure == ResourceFailure::none ? failure_ : queryFailure;
    }
    QueryScope query;
    const rgn::GroundMesh& mesh;

private:
    rgn::GroundStateSink& sink_;
    SampleScope* previous_;
    bool stopped_{}, offering_{};
    ResourceFailure failure_{ResourceFailure::none};
    static thread_local SampleScope* active;
};
thread_local SampleScope* SampleScope::active{};
template <class Values, class Convert>
jobject lookup(JNIEnv& env, SampleScope& scope, Values values, jlong index, Convert convert) {
    // O(1) borrowed span access / one copied record, no retained table or cursor.
    // One native credit per valid lookup; fixed JNI local capacity is sufficient.
    // Java/allocator/host costs are separate from this cumulative native grant.
    const bool valid = index >= 0 && static_cast<std::uint64_t>(index) < values.size();
    const bool admitted = valid && scope.query.context().work.consume(1);
    return construct(
        env,
        "rgn/navigation/ground/GroundSampling$Lookup",
        "(Lrgn/support/Status;Ljava/util/Optional;)V",
        status(env,
               !valid     ? "INVALID"
               : admitted ? "READY"
                          : "WORK_LIMIT"),
        optional(env, admitted ? convert(values[static_cast<std::size_t>(index)]) : nullptr));
}

class Sampler final : public rgn::GroundStateSampler {
public:
    Sampler(JNIEnv& env, jobject callback)
        : dispatch_(
              env, callback, "rgn/internal/jni/navigation/context/NativeGroundCallbacks", 128) {
        revision_ = dispatch_.method(
            env, "revision", "(Lrgn/navigation/ground/GroundSampling;)Lrgn/support/Revision;");
        sample_ = dispatch_.method(
            env,
            "sample",
            "(Lrgn/navigation/ground/GroundSampling;Lrgn/navigation/ground/GroundSampling$Mesh;JLrgn/geometry/Vec3;J)Lrgn/navigation/search/SearchSpace$Availability;");
    }
    rgn::SourceRevision revision() const noexcept override {
        return dispatch_.call(
            rgn::SourceRevision{}, [&](JNIEnv& env, jclass type, jobject callback) {
                const auto value = env.CallStaticObjectMethod(type, revision_, callback);
                pending(env);
                required(env, value);
                return revisionFields_.read(env, value);
            });
    }
    rgn::SearchSourceStatus sample(const rgn::GroundMesh& mesh,
                                   std::uint32_t polygon,
                                   rgn::Vec3 local,
                                   rgn::GroundStateSink& sink,
                                   rgn::WorkContext& context) override {
        using Status = rgn::SearchSourceStatus;
        try {
            SampleScope scope(mesh, context, sink);
            const auto result = dispatch_.call(
                Status::callbackFailure, [&](JNIEnv& env, jclass type, jobject callback) {
                    const auto value = env.CallStaticObjectMethod(type,
                                                                  sample_,
                                                                  callback,
                                                                  ground::metadata(env, mesh),
                                                                  static_cast<jlong>(polygon),
                                                                  geometry::vector(env, local),
                                                                  scope.query.token());
                    pending(env);
                    if (scope.failure() != ResourceFailure::none)
                        return Status::callbackFailure;
                    required(env, value);
                    return readAvailability(env, value);
                });
            switch (scope.failure()) {
                case ResourceFailure::workLimit:
                    return Status::workLimit;
                case ResourceFailure::memoryLimit:
                    return Status::memoryLimit;
                case ResourceFailure::allocationFailure:
                    return Status::allocationFailure;
                case ResourceFailure::none:
                    return result;
            }
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return Status::memoryLimit;
        } catch (const std::bad_alloc&) {
            return Status::allocationFailure;
        } catch (...) {
            return Status::callbackFailure;
        }
        return Status::callbackFailure;
    }

private:
    CallbackDispatch dispatch_;
    // O(1) space (two IDs included in sizeof(Sampler)). Still ask the
    // owner for every revision, including after a nested sampling callback.
    mutable movement::RevisionFields revisionFields_;
    jmethodID revision_{}, sample_{};
};
class SamplerProvider final : public rgn::GroundSamplerProvider {
public:
    SamplerProvider(JNIEnv& env, jobject callback, std::size_t maximumSamplerBytes)
        : dispatch_(
              env, callback, "rgn/internal/jni/navigation/context/NativeCompositionCallbacks", 128),
          maximumSamplerBytes_(maximumSamplerBytes) {
        acquire_ = dispatch_.method(
            env,
            "acquire",
            "(Lrgn/navigation/ground/GroundSampling$Provider;JJ)Lrgn/navigation/ground/GroundSampling$Acquisition;");
    }
    rgn::GroundSamplerAcquisition acquire(rgn::MovementBody body,
                                          rgn::WorkContext& context) override {
        using Status = rgn::SearchSourceStatus;
        if (maximumSamplerBytes_ < groundSamplerControlBytes())
            return {Status::memoryLimit, {}};
        try {
            QueryScope scope(context);
            const rgn::GroundSamplerAcquisition failed{Status::callbackFailure, {}};
            auto result = dispatch_.call(
                failed,
                [&](JNIEnv& env, jclass type, jobject callback) -> rgn::GroundSamplerAcquisition {
                    const auto value = env.CallStaticObjectMethod(
                        type, acquire_, callback, std::bit_cast<jlong>(body.value), scope.token());
                    pending(env);
                    if (scope.failure() != ResourceFailure::none)
                        return failed;
                    Record acquired(env, value);
                    const auto status = readAvailability(
                        env,
                        acquired.object("status",
                                        "Lrgn/navigation/search/SearchSpace$Availability;"));
                    if (status != Status::ready)
                        return {status, {}};
                    const auto sampler =
                        optionalValue(env, acquired.object("sampler", "Ljava/util/Optional;"));
                    if (!sampler)
                        return {Status::invalid, {}};
                    if (!context.work.consume(1))
                        return {Status::workLimit, {}};
                    return {Status::ready, captureGroundSampler(env, sampler)};
                });
            switch (scope.failure()) {
                case ResourceFailure::workLimit:
                    return {Status::workLimit, {}};
                case ResourceFailure::memoryLimit:
                    return {Status::memoryLimit, {}};
                case ResourceFailure::allocationFailure:
                    return {Status::allocationFailure, {}};
                case ResourceFailure::none:
                    return result;
            }
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return {Status::memoryLimit, {}};
        } catch (const std::bad_alloc&) {
            return {Status::allocationFailure, {}};
        } catch (...) {
            return {Status::callbackFailure, {}};
        }
        return {Status::callbackFailure, {}};
    }

private:
    CallbackDispatch dispatch_;
    std::size_t maximumSamplerBytes_;
    jmethodID acquire_{};
};

}
std::size_t groundProviderControlBytes() noexcept {
    return sizeof(SamplerProvider);
}
std::shared_ptr<rgn::GroundSamplerProvider>
captureGroundProvider(JNIEnv& env, jobject callback, std::size_t maximumSamplerBytes) {
    return std::make_shared<SamplerProvider>(env, callback, maximumSamplerBytes);
}
std::size_t groundSamplerControlBytes() noexcept {
    return sizeof(Sampler);
}
std::shared_ptr<rgn::GroundStateSampler> captureGroundSampler(JNIEnv& env, jobject callback) {
    const auto type = checked(env, env.FindClass("rgn/navigation/ground/GroundSampling"));
    requireInstance(env, callback, type);
    env.DeleteLocalRef(type);
    return std::make_shared<Sampler>(env, callback);
}
}
using namespace rgn_java::jni;
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_navigation_context_NativeGroundCallbacks_offer(
    JNIEnv* env, jclass, jlong token, jobject state) {
    return invokeValue<jboolean>(*env, [&] {
        const auto scope = navigation::SampleScope::find(*env, token);
        return scope && scope->offer(*env, state);
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeGroundCallbacks_vertexValue(JNIEnv* env,
                                                                           jclass,
                                                                           jlong token,
                                                                           jlong index) {
    return invokeValue<jobject>(*env, [&]() -> jobject {
        const auto scope = navigation::SampleScope::find(*env, token);
        if (!scope)
            return nullptr;
        return navigation::lookup(
            *env, *scope, scope->mesh.vertices(), index, [&](const rgn::Vec3& value) {
                return geometry::vector(*env, value);
            });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeGroundCallbacks_polygonValue(JNIEnv* env,
                                                                            jclass,
                                                                            jlong token,
                                                                            jlong index) {
    return invokeValue<jobject>(*env, [&]() -> jobject {
        const auto scope = navigation::SampleScope::find(*env, token);
        if (!scope)
            return nullptr;
        return navigation::lookup(
            *env, *scope, scope->mesh.polygons(), index, [&](const rgn::GroundPolygon& value) {
                return ground::polygon(*env, value);
            });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeGroundCallbacks_cornerValue(JNIEnv* env,
                                                                           jclass,
                                                                           jlong token,
                                                                           jlong index) {
    return invokeValue<jobject>(*env, [&]() -> jobject {
        const auto scope = navigation::SampleScope::find(*env, token);
        if (!scope)
            return nullptr;
        return navigation::lookup(
            *env, *scope, scope->mesh.corners(), index, [&](const rgn::GroundCorner& value) {
                return ground::corner(*env, value);
            });
    });
}
