// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../plan/plan.h"
#include "guide.h"
#include "../../support/owner_scope.h"
#include <bit>
#include "../context/source.h"
#include "../profile/profile.h"
#include "../detail/memory.h"
#include "../../geometry/values.h"
#include "../../geometry/rotation_values.h"
#include "../../movement/catalogue/catalogue.h"
#include "../../movement/values.h"
#include "../../support/callback_dispatch.h"
#include "../../support/query_context.h"
#include "RegionalRequest.h"
#include "rgn_internal_jni_navigation_regional_NativeRegionalWorld.h"

namespace rgn_java::jni::navigation::regional {
using Status = rgn::SearchSourceStatus;
struct State {
    State(JNIEnv& env, jobject callback, std::size_t bytes) : memory(bytes), world(env, callback) {}
    // World callbacks and every window die before their shared upstream. An
    // aliasing World pin in PlanPeer retains this root after the handle closes.
    OwnerMemory memory;
    movement::World world;
};
struct Peer {
    std::shared_ptr<State> value;
};
std::size_t controlBytes() noexcept {
    return sizeof(Peer) + sizeof(State) + movement::World::controlBytes() - sizeof(movement::World);
}
Peer& peer(jlong handle) {
    return *reinterpret_cast<Peer*>(static_cast<std::uintptr_t>(handle));
}
std::optional<double> optionalNumber(JNIEnv& env, Record& input, const char* field) {
    const auto value = optionalValue(env, input.object(field, "Ljava/util/Optional;"));
    if (!value)
        return {};
    const auto type = checked(env, env.FindClass("java/lang/Double"));
    requireInstance(env, value, type);
    const auto method = checked(env, env.GetMethodID(type, "doubleValue", "()D"));
    const auto number = env.CallDoubleMethod(value, method);
    pending(env);
    env.DeleteLocalRef(type);
    return number;
}
class Provider final : public rgn::RegionalMovementProvider {
public:
    Provider(JNIEnv& env, jobject callback, std::size_t bytes)
        : dispatch_(
              env, callback, "rgn/internal/jni/navigation/regional/NativeRegionCallbacks", 128),
          bytes_(bytes) {
        load_ = dispatch_.method(
            env,
            "load",
            "(Lrgn/internal/jni/navigation/regional/NativeRegionalWorld$Provider;Lrgn/support/Revision;J)Lrgn/internal/jni/navigation/regional/NativeRegionalWorld$Load;");
    }
    rgn::RegionalMovementLoad load(rgn::SourceRevision revision,
                                   rgn::WorkBudget& work,
                                   std::pmr::memory_resource& memory) override {
        if (!work.consume(1))
            return {Status::workLimit, {}};
        if (bytes_ < sizeof(rgn::LoadedMovementRegion))
            return {Status::memoryLimit, {}};
        rgn::WorkContext context{work, memory};
        QueryScope scope(context);
        auto result = dispatch_.call(
            rgn::RegionalMovementLoad{Status::callbackFailure, {}},
            [&](JNIEnv& env, jclass type, jobject callback) {
                try {
                    auto output = env.CallStaticObjectMethod(
                        type, load_, callback, movement::revision(env, revision), scope.token());
                    pending(env);
                    Record value(env, output);
                    const auto status = readAvailability(
                        env,
                        value.object("status", "Lrgn/navigation/search/SearchSpace$Availability;"));
                    const auto region =
                        optionalValue(env, value.object("region", "Ljava/util/Optional;"));
                    if (status != Status::ready || !region)
                        return rgn::RegionalMovementLoad{
                            status == Status::ready || region ? Status::invalid : status, {}};
                    Record loaded(env, region);
                    Record limits(
                        env,
                        loaded.object(
                            "limits",
                            "Lrgn/internal/jni/navigation/context/NativeContext$SourceLimits;"));
                    if (size(limits.wide("maximumControlBytes")) < movementSourceControlBytes())
                        return rgn::RegionalMovementLoad{Status::memoryLimit, {}};
                    const auto bounds =
                        geometry::bounds(env, loaded.object("bounds", "Lrgn/geometry/Bounds;"));
                    const auto rotation = geometry::readRotation(
                        env, loaded.object("rotation", "Lrgn/geometry/Rotation;"));
                    if (!bounds || !rotation)
                        return rgn::RegionalMovementLoad{Status::invalid, {}};
                    const auto models =
                        readPeer<movement::catalogue::Peer>(
                            env,
                            loaded.object("models",
                                          "Lrgn/internal/jni/movement/catalogue/NativeCatalogue;"),
                            "rgn/internal/jni/movement/catalogue/NativeCatalogue")
                            .value;
                    auto source = captureMovementSource(
                        env,
                        loaded.object("source", "Lrgn/navigation/source/MovementSource;"),
                        models,
                        size(limits.wide("maximumScratchBytes")),
                        size(limits.wide("maximumCallbackBytes")),
                        memory);
                    return rgn::RegionalMovementLoad{
                        Status::ready,
                        rgn::LoadedMovementRegion{
                            std::move(source),
                            *bounds,
                            geometry::vector(env,
                                             loaded.object("translation", "Lrgn/geometry/Vec3;")),
                            *rotation,
                            optionalNumber(env, loaded, "maximumRoundTripError"),
                            optionalNumber(env, loaded, "maximumVelocityRoundTripError")}};
                } catch (const rgn::QuotaResource::LimitExceeded&) {
                    return rgn::RegionalMovementLoad{Status::memoryLimit, {}};
                } catch (const std::bad_alloc&) {
                    return rgn::RegionalMovementLoad{Status::allocationFailure, {}};
                }
            });
        // Latched work/scratch failures dominate READY even if a callback ignores
        // its refused query. Same cumulative grant and window PMR, no fresh budget.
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
        return {Status::invalid, {}};
    }

private:
    CallbackDispatch dispatch_;
    std::size_t bytes_;
    jmethodID load_{};
};
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace regional = navigation::regional;
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_controlBytesValue(JNIEnv*, jclass) {
    return regional::controlBytes();
}
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_providerBytesValue(JNIEnv*, jclass) {
    return sizeof(regional::Provider);
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_createValue(
    JNIEnv* env, jclass, jobject world, jlong maximumHandleBytes, jlong maximumRegionalBytes) {
    return invoke<jobject>(*env, [&] {
        const auto bytes = regional::controlBytes();
        const bool admitted = navigation::size(maximumHandleBytes) >= bytes;
        const auto finish = [&](jobject owner) {
            return construct(*env,
                             "rgn/internal/jni/navigation/regional/NativeRegionalWorld$Build",
                             "(Lrgn/support/Status;JLjava/util/Optional;)V",
                             status(*env, admitted ? "READY" : "MEMORY_LIMIT"),
                             static_cast<jlong>(bytes),
                             optional(*env, owner));
        };
        if (!admitted)
            return finish(nullptr);
        auto root =
            std::make_unique<regional::Peer>(regional::Peer{std::make_shared<regional::State>(
                *env, world, navigation::size(maximumRegionalBytes))});
        if (Call::current()->failed())
            throw JavaException{};
        return publishPeer(*env, std::move(root), [&](jlong address) {
            return finish(construct(
                *env, "rgn/internal/jni/navigation/regional/NativeRegionalWorld", "(J)V", address));
        });
    });
}
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_residentBytesValue(JNIEnv* env,
                                                                                 jclass,
                                                                                 jlong handle) {
    return invoke<jlong>(*env, [&] { return regional::peer(handle).value->memory.resident(); });
}
namespace {
struct RouteInput {
    regional::GuidePeer& guide;
    std::size_t index, maximumLookupBytes;
    rgn::MovementBody body;
    rgn::SourceRevision window;
};
jobject openRegional(JNIEnv* env,
                     jlong handle,
                     jobject profileInput,
                     jobject search,
                     jobject request,
                     jobject callback,
                     jobject limits,
                     const RouteInput* route = nullptr) {
    navigation::reserveLocals(*env);
    Record bounded(*env, limits);
    Record planLimits(
        *env, bounded.object("plan", "Lrgn/internal/jni/navigation/plan/NativePlan$Limits;"));
    if (navigation::size(planLimits.wide("maximumHandleBytes"))
            < navigation::PlanPeer::controlBytes()
        || navigation::size(bounded.wide("maximumProviderBytes")) < sizeof(regional::Provider))
        return navigation::publishPlan(*env, {rgn::NavigationIssue::memoryLimit});
    const auto selected =
        readPeer<profile::ProfilePeer>(
            *env, profileInput, "rgn/internal/jni/navigation/profile/NativeProfile")
            .value;
    const auto registry = readPeer<navigation::RegistryPeer>(
                              *env, search, "rgn/internal/jni/navigation/search/NativeRegistries")
                              .search;
    const auto root = regional::peer(handle).value;
    auto world = std::shared_ptr<movement::World>(root, &root->world);
    auto owner =
        std::make_unique<navigation::PlanPeer>(world,
                                               navigation::size(planLimits.wide("work")),
                                               navigation::size(planLimits.wide("maximumBytes")),
                                               root->memory);
    owner->begin();
    root->memory.begin();
    rgn::RegionalMovementRequest input{};
    if (route) {
        // Native immutable guide storage is shared by all selected refinements.
        // O(1) borrowed path/metadata here; only the selected step is resolved.
        // Host callbacks/kernel checks and loading have their own measured costs.
        auto step = rgn::resolveRegionalStep(route->guide.topology,
                                             route->guide.report,
                                             route->guide.path,
                                             route->index,
                                             route->body,
                                             route->window,
                                             route->maximumLookupBytes,
                                             owner->work,
                                             owner->memory);
        rgn::NavigationProblem issue;
        if (step.status != rgn::SearchSourceStatus::ready || !step.request)
            issue = {rgn::NavigationIssue::source,
                     step.status == rgn::SearchSourceStatus::ready
                         ? rgn::SearchSourceStatus::invalid
                         : step.status};
        if (root->memory.failure() != rgn::NavigationIssue::none)
            issue = {root->memory.failure()};
        if (issue.issue != rgn::NavigationIssue::none)
            return navigation::publishPlan(*env, issue, std::move(owner));
        input = std::move(*step.request);
        owner->regionalDestination = navigation::RegionalDestination{
            route->guide.report.revision.identity, route->guide.path.back().state};
    } else {
        input = generated::readValue<rgn::RegionalMovementRequest>(*env, request);
    }
    rgn::NavigationBuilder builder;
    builder.body(input.body, movement::shareWorld(world))
        .configuration(selected.configuration)
        .search(registry);
    regional::Provider provider(
        *env, callback, navigation::size(bounded.wide("maximumCallbackBytes")));
    // One/two region leases and two sequence allocator pins: O(1) bridge
    // controls, no copied graph/plan chain. Per-plan and shared aggregate PMR
    // limits both apply; VM/host/control-block allocation costs are separate.
    rgn::RegionalMovementStatistics statistics;
    auto built = builder.buildRegional(provider,
                                       input,
                                       navigation::size(bounded.wide("maximumLoadBytes")),
                                       owner->work,
                                       owner->memory,
                                       statistics);
    if (root->memory.failure() != rgn::NavigationIssue::none) {
        built.plan.reset();
        built.problem = {root->memory.failure()};
    }
    if (route && route->guide.topology.revision() != route->guide.report.revision) {
        built.plan.reset();
        built.problem = {rgn::NavigationIssue::stale};
    }
    owner->value = std::move(built.plan);
    return navigation::publishPlan(*env, built.problem, std::move(owner));
}
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_openValue(JNIEnv* env,
                                                                        jclass,
                                                                        jlong handle,
                                                                        jobject profile,
                                                                        jobject search,
                                                                        jobject request,
                                                                        jobject callback,
                                                                        jobject limits) {
    return invoke<jobject>(*env, [&] {
        return openRegional(env, handle, profile, search, request, callback, limits);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_openRouteValue(
    JNIEnv* env,
    jclass,
    jlong handle,
    jobject profile,
    jobject search,
    jobject guide,
    jlong index,
    jlong body,
    jobject window,
    jobject callback,
    jobject limits,
    jlong maximumLookupBytes) {
    return invoke<jobject>(*env, [&] {
        auto& retained = readPeer<regional::GuidePeer>(
            *env, guide, "rgn/internal/jni/navigation/regional/NativeRegionalGuide");
        OwnerScope borrowed(*env, guide);
        const RouteInput route{retained,
                               navigation::size(index),
                               navigation::size(maximumLookupBytes),
                               {std::bit_cast<std::uint64_t>(body)},
                               movement::readRevision(*env, window)};
        return openRegional(env, handle, profile, search, nullptr, callback, limits, &route);
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &regional::peer(handle);
        return true;
    });
}
