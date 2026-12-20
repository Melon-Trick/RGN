// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../plan/publication.h"
#include "declared_provider.h"
#include "geometry_provider.h"
#include "provider.h"
#include "route_query.h"
#include "../../support/owner_scope.h"
#include <bit>
#include "../context/source.h"
#include "../search/registry.h"
#include "../detail/memory.h"
#include "../../geometry/values.h"
#include "../../geometry/rotation_values.h"
#include "../../movement/catalogue/catalogue.h"
#include "../../movement/values.h"
#include "../../support/callback_dispatch.h"
#include "../../support/query_context.h"
#include "rgn_internal_jni_navigation_regional_NativeRegionalWorld.h"
#include <rgn/navigation/regional_route.h>
#include <rgn/support/quota_resource.h>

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
    bool exclusiveClose;
};
std::size_t controlBytes() noexcept {
    return sizeof(Peer) + sizeof(State) + movement::World::controlBytes() - sizeof(movement::World);
}
Peer& peer(jlong handle) {
    return *reinterpret_cast<Peer*>(static_cast<std::uintptr_t>(handle));
}
std::shared_ptr<movement::World> readWorld(JNIEnv& env, jobject input) {
    const auto root =
        readPeer<Peer>(env, input, "rgn/internal/jni/navigation/regional/NativeRegionalWorld")
            .value;
    return {root, &root->world};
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
enum class Detail {
    declared,
    geometry,
    source
};
struct Transfer {
    std::size_t bytes;
    Detail detail;
    std::optional<rgn::NavigationSourceDomain> domain;
};
std::optional<rgn::NavigationSourceDomain> optionalDomain(JNIEnv& env, Record& record) {
    const auto declared = optionalValue(env, record.object("domain", "Ljava/util/Optional;"));
    if (!declared)
        return {};
    const auto parsed = readSourceDomain(env, declared);
    if (!parsed)
        throw std::invalid_argument("Unknown navigation source domain");
    return parsed;
}
struct DetailInput {
    jobject callback;
    Detail kind;
    std::optional<rgn::NavigationSourceDomain> domain{};
    bool profiled{};

    bool admitted(JNIEnv& env, const rgn::NavigationConfiguration& configuration) const {
        const auto domains = configuration.values().routingDomains;
        if (!rgn::validRoutingDomains(domains))
            return false;
        if (kind == Detail::geometry)
            return !configuration.hasMovements()
                   || supportsCatalogueProvider(
                       env, callback, "rgn/navigation/regional/RegionalGeometry$ProfiledProvider");
        if (!rgn::allowsRegionalDomain(domains, domain))
            return false;
        if (kind == Detail::declared)
            return !configuration.hasMovements();
        return profiled == configuration.hasMovements();
    }
};
std::optional<DetailInput>
pickDetail(JNIEnv& env, jobject declared, jobject geometry, jobject source) {
    if (int(bool(declared)) + int(bool(geometry)) + int(bool(source)) != 1)
        return std::nullopt;
    if (geometry)
        return DetailInput{geometry, Detail::geometry};
    if (source) {
        // O(1) fixed record and enum reads. Do not invoke the host or start
        // resolving the guide to learn a provider's declared domain.
        Record input(env, source);
        return DetailInput{
            source, Detail::source, optionalDomain(env, input), input.flag("profiled")};
    }
    return DetailInput{declared, Detail::declared};
}
class Provider final : public rgn::RegionalMovementProvider {
public:
    Provider(JNIEnv& env,
             jobject callback,
             std::size_t bytes,
             rgn::MovementBody body,
             const rgn::MovementWorld& world,
             Transfer transfer)
        : dispatch_(
              env, callback, "rgn/internal/jni/navigation/regional/NativeRegionCallbacks", 128),
          bytes_(bytes), body_(body), world_(world), transfer_(transfer) {
        if (transfer_.detail != Detail::source) {
            load_ =
                transfer_.detail == Detail::declared
                    ? dispatch_.method(
                          env,
                          "loadDeclared",
                          "(Lrgn/navigation/regional/RegionalRefinement$Provider;Lrgn/support/Revision;JJ)Lrgn/internal/jni/navigation/regional/NativeRegionCallbacks$DeclaredLoad;")
                    : dispatch_.method(
                          env,
                          "loadGeometry",
                          "(Lrgn/navigation/regional/RegionalGeometry$Provider;Lrgn/support/Revision;JJ)Lrgn/internal/jni/navigation/regional/NativeRegionCallbacks$GeometryLoad;");
            description_ = dispatch_.method(
                env,
                "declaredDescription",
                "(Lrgn/movement/CubicMovement;)Lrgn/movement/MovementDescription;");
            return;
        }
        load_ = dispatch_.method(
            env,
            "load",
            "(Lrgn/internal/jni/navigation/regional/NativeRegionCallbacks$Source;Lrgn/support/Revision;J)Lrgn/navigation/regional/RegionalRefinement$SourceLoad;");
        prepareLoad_ = dispatch_.method(
            env,
            "prepareLoad",
            "(Lrgn/navigation/regional/RegionalRefinement$SourceLoad;)Lrgn/internal/jni/navigation/regional/NativeRegionalWorld$Load;");
    }
    rgn::RegionalMovementLoad load(rgn::SourceRevision revision,
                                   rgn::WorkBudget& work,
                                   std::pmr::memory_resource& memory) override {
        return loadRegion(revision, work, memory, nullptr);
    }
    rgn::RegionalMovementLoad loadSelected(rgn::SourceRevision revision,
                                           const rgn::NavigationConfiguration& configuration,
                                           rgn::WorkBudget& work,
                                           std::pmr::memory_resource& memory) override {
        if (transfer_.detail == Detail::declared)
            return {Status::unsupported, {}};
        return loadRegion(revision, work, memory, &configuration);
    }

private:
    rgn::RegionalMovementLoad loadRegion(rgn::SourceRevision revision,
                                         rgn::WorkBudget& work,
                                         std::pmr::memory_resource& memory,
                                         const rgn::NavigationConfiguration* configuration) {
        if (transfer_.detail != Detail::source) {
            if (bytes_ < sizeof(rgn::LoadedMovementRegion))
                return {Status::memoryLimit, {}};
            return dispatch_.call(
                rgn::RegionalMovementLoad{Status::callbackFailure, {}},
                [&](JNIEnv& env, jclass type, jobject callback) {
                    const auto output = checked(
                        env,
                        env.CallStaticObjectMethod(type,
                                                   load_,
                                                   callback,
                                                   movement::revision(env, revision),
                                                   static_cast<jlong>(transfer_.bytes),
                                                   static_cast<jlong>(work.limit() - work.used())));
                    if (transfer_.detail == Detail::declared)
                        return readDeclaredRegion(env,
                                                  type,
                                                  description_,
                                                  output,
                                                  revision,
                                                  body_,
                                                  transfer_.bytes,
                                                  work,
                                                  memory);
                    return readGeometryRegion(env,
                                              type,
                                              description_,
                                              output,
                                              revision,
                                              world_,
                                              body_,
                                              transfer_.bytes,
                                              work,
                                              memory,
                                              configuration);
                });
        }
        if (!work.consume(1))
            return {Status::workLimit, {}};
        constexpr auto descriptorBytes = sizeof(rgn::LoadedMovementRegion);
        if (bytes_ < descriptorBytes || transfer_.bytes < descriptorBytes)
            return {Status::memoryLimit, {}};
        // The callback's transient scratch is bounded by both the ingress
        // grant and the parent load resource. O(1) quota controls, with no
        // retained allocation or catalogue/graph copy. The captured source
        // instead uses the load resource, which survives the callback.
        rgn::QuotaResource scratch(transfer_.bytes - descriptorBytes, memory);
        rgn::WorkContext context{work, scratch};
        QueryScope scope(context);
        const rgn::RegionalMovementLoad failed{Status::callbackFailure, {}};
        auto result = dispatch_.call(failed, [&](JNIEnv& env, jclass type, jobject callback) {
            try {
                const auto loadedValue = env.CallStaticObjectMethod(
                    type, load_, callback, movement::revision(env, revision), scope.token());
                pending(env);
                if (scope.failure() != ResourceFailure::none)
                    return failed;
                // O(1) descriptor conversion and JNI local storage, after
                // the owner's resource verdict. Provider, VM and allocator
                // costs are separate. Capture still uses the load resource.
                const auto output =
                    checked(env, env.CallStaticObjectMethod(type, prepareLoad_, loadedValue));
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
                const auto domain = optionalDomain(env, loaded);
                if (transfer_.domain && domain && domain != transfer_.domain)
                    return rgn::RegionalMovementLoad{Status::invalid, {}};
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
                    size(loaded.wide("maximumScratchBytes")),
                    size(loaded.wide("maximumCallbackBytes")),
                    memory,
                    configuration);
                return rgn::RegionalMovementLoad{
                    Status::ready,
                    rgn::LoadedMovementRegion{
                        std::move(source),
                        *bounds,
                        geometry::vector(env, loaded.object("translation", "Lrgn/geometry/Vec3;")),
                        *rotation,
                        optionalNumber(env, loaded, "maximumRoundTripError"),
                        optionalNumber(env, loaded, "maximumVelocityRoundTripError"),
                        domain ? domain : transfer_.domain}};
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                return rgn::RegionalMovementLoad{Status::memoryLimit, {}};
            } catch (const std::bad_alloc&) {
                return rgn::RegionalMovementLoad{Status::allocationFailure, {}};
            }
        });
        // Dispatch preserves genuine host exceptions and absorbs only the
        // private scratch-refusal signal. Report the native refusal after
        // unwinding that signal, while this scope still owns its scratch.
        if (const auto* call = Call::current(); call && !call->failed()) {
            switch (scope.failure()) {
                case ResourceFailure::workLimit:
                    return {Status::workLimit, {}};
                case ResourceFailure::memoryLimit:
                    return {Status::memoryLimit, {}};
                case ResourceFailure::allocationFailure:
                    return {Status::allocationFailure, {}};
                case ResourceFailure::none:
                    break;
            }
        }
        return result;
    }

    CallbackDispatch dispatch_;
    std::size_t bytes_;
    rgn::MovementBody body_;
    const rgn::MovementWorld& world_;
    Transfer transfer_;
    jmethodID load_{}, prepareLoad_{}, description_{};
};
std::shared_ptr<rgn::RegionalMovementProvider>
captureProvider(JNIEnv& env,
                jobject input,
                const rgn::NavigationConfiguration& configuration,
                rgn::MovementBody body,
                const rgn::MovementWorld& world,
                std::size_t callbackBytes,
                std::size_t transferBytes,
                std::pmr::memory_resource& memory) {
    Record value(env, input);
    const auto detail = pickDetail(
        env,
        value.object("declared", "Lrgn/navigation/regional/RegionalRefinement$Provider;"),
        value.object("geometry", "Lrgn/navigation/regional/RegionalGeometry$Provider;"),
        value.object("source",
                     "Lrgn/internal/jni/navigation/regional/NativeRegionCallbacks$Source;"));
    if (!detail || !detail->admitted(env, configuration))
        return {};
    return std::allocate_shared<Provider>(std::pmr::polymorphic_allocator<Provider>(&memory),
                                          env,
                                          detail->callback,
                                          callbackBytes,
                                          body,
                                          world,
                                          Transfer{transferBytes, detail->kind, detail->domain});
}
static std::size_t repairPlanControlBytes() noexcept {
    return PlanPeer::controlBytes() + sizeof(RepairAttempt);
}
bool RegionalCaps::admitsRepairControls() const noexcept {
    return handleBytes >= repairPlanControlBytes() && providerBytes >= sizeof(Provider);
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace regional = navigation::regional;
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_controlBytesValue(JNIEnv*, jclass) {
    return regional::controlBytes();
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_repairControlsValue(JNIEnv* env,
                                                                                  jclass) {
    return invokeValue<jobject>(*env, [&] {
        return construct(*env,
                         "rgn/navigation/regional/RegionalRoute$RepairControls",
                         "(JJJ)V",
                         static_cast<jlong>(regional::repairPlanControlBytes()),
                         static_cast<jlong>(sizeof(regional::Provider)),
                         static_cast<jlong>(sizeof(rgn::LoadedMovementRegion)));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_createValue(
    JNIEnv* env,
    jclass,
    jobject world,
    jlong maximumHandleBytes,
    jlong maximumRegionalBytes,
    jboolean exclusiveClose) {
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
        auto root = std::make_unique<regional::Peer>(regional::Peer{
            std::make_shared<regional::State>(*env, world, navigation::size(maximumRegionalBytes)),
            exclusiveClose == JNI_TRUE});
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
using regional::RegionalCaps;
struct RouteOrigin {
    rgn::RegionalRouteTopology& topology;
    rgn::SourceRevision revision;
    rgn::SearchState goal;
};
struct ResolvedStep {
    const rgn::RegionalMovementRequest& request;
    RouteOrigin origin;
};
struct PreparedWindow {
    rgn::NavigationProblem problem;
    std::unique_ptr<navigation::PlanPeer> plan{};
    rgn::RegionalMovementStatistics statistics{};
    std::optional<rgn::SourceRevision> missingRegion{};
};
struct StoppedOpening {
    const rgn::NavigationConfiguration* configuration;
    std::optional<OwnerScope> borrowed{};
    const rgn::MovementExecution* previous{};
    const navigation::RegionalDestination* destination{};
    rgn::MovementObservation observed{};
    jobject connector{};

    // Borrow the real authority synchronously through preparation. The new plan
    // retains the observation and selected model, independently of this owner.
    const char* read(JNIEnv& env, jobject restart, jlong index, rgn::MovementBody body) {
        if (!restart)
            return nullptr;
        Record input(env, restart);
        const auto owner =
            input.object("previous", "Lrgn/internal/jni/navigation/plan/NativePlan;");
        const auto& peer = readPeer<navigation::PlanPeer>(
            env, owner, "rgn/internal/jni/navigation/plan/NativePlan");
        borrowed.emplace(env, owner);
        if (index || !peer.regionalDestination)
            return "INVALID";
        const auto stopped = peer.execution ? peer.execution->stopped() : std::nullopt;
        if (!stopped)
            return "AUTHORITY_UNRESOLVED";
        observed = movement::readObservation(
            env, input.object("observation", "Lrgn/movement/Observation;"));
        if (stopped->body.value != observed.body.value || stopped->body.value != body.value)
            return "INVALID";
        previous = &*peer.execution;
        destination = &*peer.regionalDestination;
        connector = optionalValue(env, input.object("connector", "Ljava/util/Optional;"));
        return nullptr;
    }
    bool matches(navigation::RegionalDestination next) const noexcept {
        return !destination
               || (destination->topologyIdentity == next.topologyIdentity
                   && destination->state == next.state);
    }
};
struct RouteResult {
    jobject status;
    std::uint64_t work;
    bool finalStep{};
    rgn::RegionalMovementStatistics statistics{};
    std::optional<rgn::SourceRevision> missingRegion{};
};
jobject routeResult(JNIEnv& env, const RouteResult& result, jobject plan = nullptr) {
    const auto missing =
        result.missingRegion ? movement::revision(env, *result.missingRegion) : nullptr;
    return construct(env,
                     "rgn/internal/jni/navigation/regional/NativeRegionalWorld$RouteBuild",
                     "(Lrgn/support/Status;JZJJLjava/util/Optional;Ljava/util/Optional;)V",
                     result.status,
                     static_cast<jlong>(result.work),
                     static_cast<jboolean>(result.finalStep),
                     static_cast<jlong>(result.statistics.residentBytes),
                     static_cast<jlong>(result.statistics.peakBytes),
                     optional(env, missing),
                     optional(env, plan));
}
jobject publishWindow(JNIEnv& env, const RouteResult& result, PreparedWindow prepared) {
    return navigation::publishProjectedPlan(
        env,
        prepared.problem,
        std::move(prepared.plan),
        {&result, [](JNIEnv& env, const void* state, jobject build) {
             return routeResult(env, *static_cast<const RouteResult*>(state), build);
         }});
}
rgn::NavigationProblem resolveStopConnector(JNIEnv& env,
                                            const StoppedOpening& opening,
                                            std::size_t maximumKeyBytes,
                                            navigation::PlanPeer& plan,
                                            std::optional<rgn::NavigationStopConnector>& output) {
    if (!opening.connector)
        return {};
    Record input(env, opening.connector);
    const auto model = movement::readRevision(env, input.object("model", "Lrgn/support/Revision;"));
    const auto duration = input.number("duration");
    const auto key = static_cast<jstring>(input.object("key", "Ljava/lang/String;"));
    const auto* selection = opening.configuration;
    if (key) {
        if (!selection || !selection->hasMovements())
            return {rgn::NavigationIssue::unsupported};
        try {
            const auto found = regional::readMovementReference(
                env, key, model, *selection, maximumKeyBytes, plan.work, plan.memory);
            if (!found.entry)
                return {rgn::NavigationIssue::source, found.status};
            const auto admitted =
                rgn::checkRegionalMovementDuration(*found.entry, duration, plan.work);
            if (admitted != rgn::SearchSourceStatus::ready)
                return {rgn::NavigationIssue::source, admitted};
            output.emplace(found.entry->choice().model, duration);
            return {};
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return {rgn::NavigationIssue::memoryLimit};
        } catch (const std::bad_alloc&) {
            return {rgn::NavigationIssue::allocationFailure};
        }
    }
    if (selection && selection->hasMovements())
        return {rgn::NavigationIssue::unsupported};
    const auto description = movement::description(
        env, input.object("description", "Lrgn/movement/MovementDescription;"));
    auto created = rgn::MovementBuilder(description).build(model);
    if (!created.model)
        return {.issue = rgn::NavigationIssue::movement, .movement = created.status};
    output.emplace(std::move(created.model), duration);
    return {};
}

PreparedWindow prepareWindow(JNIEnv* env,
                             jlong handle,
                             rgn::NavigationBuilder& builder,
                             const ResolvedStep& opening,
                             jobject callback,
                             RegionalCaps caps,
                             regional::Transfer transfer,
                             const StoppedOpening* stopped) {
    navigation::reserveLocals(*env);
    const auto root = regional::peer(handle).value;
    auto world = std::shared_ptr<movement::World>(root, &root->world);
    auto owner =
        std::make_unique<navigation::PlanPeer>(world, caps.work, caps.planBytes, root->memory);
    owner->begin();
    root->memory.begin();
    const auto& [input, origin] = opening;
    owner->regionalDestination =
        navigation::RegionalDestination{origin.revision.identity, origin.goal};
    std::optional<rgn::RegionalStopOrigin> departure;
    if (stopped) {
        std::optional<rgn::NavigationStopConnector> connector;
        // Reuse the physical window's transfer cap, memory and grant. Key lookup
        // does not debit the abstract route or retain a copy of the selected name.
        const auto issue = resolveStopConnector(*env, *stopped, transfer.bytes, *owner, connector);
        if (issue.issue != rgn::NavigationIssue::none)
            return {issue, std::move(owner)};
        departure.emplace(*stopped->previous, stopped->observed, std::move(connector));
    }
    builder.body(input.body, movement::shareWorld(world));
    regional::Provider provider(
        *env, callback, caps.callbackBytes, input.body, world->value(), transfer);
    // One/two region leases and two sequence allocator pins: O(1) bridge
    // controls, no copied graph/plan chain. Per-plan and shared aggregate PMR
    // limits both apply; VM/host/control-block allocation costs are separate.
    rgn::RegionalMovementStatistics statistics;
    std::optional<rgn::SourceRevision> missingRegion;
    auto built = builder.buildRegional(provider,
                                       input,
                                       caps.loadBytes,
                                       owner->work,
                                       owner->memory,
                                       statistics,
                                       departure ? &*departure : nullptr,
                                       missingRegion);
    if (root->memory.failure() != rgn::NavigationIssue::none) {
        built.plan.reset();
        built.problem = {root->memory.failure()};
        missingRegion.reset();
    }
    if (origin.topology.revision() != origin.revision) {
        built.plan.reset();
        built.problem = {rgn::NavigationIssue::stale};
        missingRegion.reset();
    }
    owner->value = std::move(built.plan);
    return {built.problem, std::move(owner), statistics, missingRegion};
}
}
namespace {
jobject refineRouteStep(JNIEnv* env,
                        jlong handle,
                        rgn::NavigationBuilder builder,
                        jobject query,
                        jlong index,
                        rgn::SourceRevision window,
                        jobject callback,
                        RegionalCaps caps,
                        std::size_t maximumLookupBytes,
                        regional::Transfer transfer,
                        jobject restart,
                        const rgn::NavigationConfiguration& configuration) {
    navigation::reserveLocals(*env);
    auto& route = readPeer<regional::RouteQuery>(
        *env, query, "rgn/internal/jni/navigation/regional/NativeRegionalRouteQuery");
    OwnerScope borrowed(*env, query);
    if (route.repair)
        return routeResult(*env, {status(*env, "INVALID"), 0});
    StoppedOpening stopped{&configuration};
    if (const auto* issue = stopped.read(*env, restart, index, route.body))
        return routeResult(*env, {status(*env, issue), 0});
    const auto selected = navigation::size(index);
    const auto before = route.work.used();
    const auto lookup =
        regional::resolveStep(route, selected, window, maximumLookupBytes, &configuration);
    const auto spent = route.work.used() - before;
    const auto result = regional::lookupStatus(*env, lookup);
    if (!lookup.step.request)
        return routeResult(*env, {result, spent});
    // The query is borrowed only during this call. One resolved step and
    // the original destination are enough; no guide or path is copied.
    const auto path = route.search.path();
    const auto revision = route.search.topologyRevision();
    const ResolvedStep opening{*lookup.step.request,
                               {*route.topology, revision, path.back().state}};
    if (!stopped.matches({revision.identity, opening.origin.goal}))
        return routeResult(*env, {status(*env, "INVALID"), spent});
    auto prepared = prepareWindow(env,
                                  handle,
                                  builder,
                                  opening,
                                  callback,
                                  caps,
                                  transfer,
                                  stopped.previous ? &stopped : nullptr);
    const RouteResult output{result,
                             spent,
                             path.size() <= 1 || selected == path.size() - 2,
                             prepared.statistics,
                             prepared.missingRegion};
    return publishWindow(*env, output, std::move(prepared));
}
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_refinePhysicalValue(
    JNIEnv* env,
    jclass,
    jlong handle,
    jobject query,
    jlong index,
    jobject input,
    jobject profile,
    jobject selectedSearch,
    jobject declared,
    jobject geometry,
    jobject source,
    jobject restart) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto detail = regional::pickDetail(*env, declared, geometry, source);
        if (!detail)
            return routeResult(*env, {status(*env, "INVALID"), 0});
        const auto physical = regional::readRefinement(*env, input);
        const auto checked = regional::checkWorld(regional::peer(handle).value->world, physical);
        if (checked != rgn::SearchSourceStatus::ready)
            return routeResult(*env, {regional::lookupStatus(*env, {{checked, {}}, {}}), 0});
        const auto resolved = regional::resolveConfiguration(*env, input, profile, physical.window);
        if (!resolved.configuration) {
            const auto* result = resolved.status == rgn::ConfigurationStatus::allocationFailure
                                     ? "ALLOCATION_FAILURE"
                                     : "INVALID";
            return routeResult(*env, {status(*env, result), 0});
        }
        if (!detail->admitted(*env, *resolved.configuration))
            return routeResult(*env, {status(*env, "UNSUPPORTED"), 0});
        auto search = navigation::captureStaticRegistry(*env, selectedSearch);
        if (!search->contains(resolved.configuration->values().strategy))
            return routeResult(*env, {status(*env, "UNSUPPORTED"), 0});
        rgn::NavigationBuilder builder;
        builder.configuration(*resolved.configuration).search(std::move(search));
        return refineRouteStep(
            env,
            handle,
            std::move(builder),
            query,
            index,
            physical.window,
            detail->callback,
            physical.caps,
            physical.maximumLookupBytes,
            regional::Transfer{physical.maximumTransferBytes, detail->kind, detail->domain},
            restart,
            *resolved.configuration);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_refineRepairValue(JNIEnv* env,
                                                                                jclass,
                                                                                jlong handle,
                                                                                jobject query,
                                                                                jlong index,
                                                                                jobject window,
                                                                                jobject declared,
                                                                                jobject geometry,
                                                                                jobject source,
                                                                                jobject restart,
                                                                                jlong anchor) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto detail = regional::pickDetail(*env, declared, geometry, source);
        if (!detail)
            return routeResult(*env, {status(*env, "INVALID"), 0});
        auto& route = readPeer<regional::RouteQuery>(
            *env, query, "rgn/internal/jni/navigation/regional/NativeRegionalRouteQuery");
        OwnerScope borrowed(*env, query);
        const auto root = regional::peer(handle).value;
        const auto& repair = route.repair;
        if (!repair || repair->world.get() != &root->world)
            return routeResult(*env, {status(*env, "INVALID"), 0});
        if (!detail->admitted(*env, repair->configuration))
            return routeResult(*env, {status(*env, "UNSUPPORTED"), 0});
        StoppedOpening stopped{&repair->configuration};
        if (const auto* issue = stopped.read(*env, restart, index, route.body))
            return routeResult(*env, {status(*env, issue), 0});
        repair->world->reset();
        const auto search = route.search.report();
        if (!search || search->status == rgn::SearchStatus::inProgress)
            return routeResult(*env, {status(*env, "ABSENT"), 0});
        if (search->status != rgn::SearchStatus::found)
            return routeResult(*env, {navigation::searchStatusValue(*env, search->status), 0});
        const auto selected = navigation::size(index);
        const auto revision = movement::readRevision(*env, window);
        if (!revision.identity || !revision.revision || !search->pathSize
            || selected >= (search->pathSize == 1 ? 1 : search->pathSize - 1))
            return routeResult(*env, {status(*env, "INVALID"), 0});
        if (repair.use_count() != 1)
            return routeResult(*env, {status(*env, "AUTHORITY_UNRESOLVED"), 0});
        const auto before = route.work.used();
        const auto cached = regional::preparePath(route);
        auto lookupWork = route.work.used() - before;
        if (cached != rgn::SearchSourceStatus::ready)
            return routeResult(*env,
                               {regional::lookupStatus(*env, {{cached, {}}, {}}), lookupWork});
        const auto path = route.search.path();
        const navigation::RegionalDestination destination{route.search.topologyRevision().identity,
                                                          path.back().state};
        const rgn::SearchState start{std::bit_cast<std::uint64_t>(anchor)};
        if (stopped.previous && (path.front().state != start || !stopped.matches(destination)))
            return routeResult(*env, {status(*env, "INVALID"), lookupWork});
        auto plan = std::make_unique<navigation::PlanPeer>(
            repair->world, 0, repair->limits.planBytes, root->memory, repair->grant);
        plan->regionalDestination = destination;
        root->memory.begin();
        const auto ready = status(*env, "READY");
        const bool finalStep = path.size() <= 1 || selected == path.size() - 2;
        std::optional<rgn::RegionalStoppedDeparture> departure;
        if (stopped.previous) {
            std::optional<rgn::NavigationStopConnector> connector;
            const auto issue =
                resolveStopConnector(*env, stopped, repair->maximumTransferBytes, *plan, connector);
            if (issue.issue != rgn::NavigationIssue::none)
                return publishWindow(
                    *env, {ready, lookupWork, finalStep}, {issue, std::move(plan)});
            departure.emplace(*stopped.previous,
                              stopped.observed,
                              start,
                              destination.state,
                              std::move(connector));
        }
        rgn::NavigationBuilder builder;
        builder.body(route.body, movement::shareWorld(repair->world))
            .configuration(repair->configuration)
            .search(repair->search);
        regional::Provider provider(
            *env,
            detail->callback,
            repair->limits.callbackBytes,
            route.body,
            repair->world->value(),
            regional::Transfer{repair->maximumTransferBytes, detail->kind, detail->domain});
        rgn::RegionalMovementStatistics statistics;
        std::optional<rgn::SourceRevision> missingRegion;
        rgn::NavigationIssue aggregate;
        {
            auto refined =
                builder.refineRegional(repair->view,
                                       *search,
                                       path,
                                       selected,
                                       provider,
                                       revision,
                                       {repair->maximumLookupBytes, repair->limits.loadBytes},
                                       plan->memory,
                                       departure ? &*departure : nullptr,
                                       nullptr,
                                       &statistics);
            lookupWork += refined.lookupWork();
            aggregate = root->memory.failure();
            if (aggregate == rgn::NavigationIssue::none) {
                missingRegion = refined.missingRegion();
                // One attempt until ready or destruction, plus an independent
                // shared grant. O(1) bridge state beyond the existing native view.
                plan->regionalAttempt = std::make_unique<regional::RepairAttempt>(
                    regional::RepairAttempt{repair, std::move(refined)});
                plan->settleRegionalAttempt();
            } else {
                statistics.residentBytes = 0;
            }
        }
        const RouteResult result{ready, lookupWork, finalStep, statistics, missingRegion};
        return publishWindow(*env, result, {{aggregate}, std::move(plan), statistics});
    });
}
JNIEXPORT jboolean JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalWorld_destroyValue(JNIEnv* env,
                                                                           jclass,
                                                                           jlong handle) {
    return invoke<jboolean>(*env, [&] {
        auto& owner = regional::peer(handle);
        // The confined peer and its aliasing pins share one control block. The
        // decision is O(1) in windows and plans, with no additional allocation
        // or per-window bookkeeping. Last-owner cleanup has its own cost.
        if (owner.exclusiveClose && owner.value.use_count() != 1)
            return JNI_FALSE;
        delete &owner;
        return JNI_TRUE;
    });
}
