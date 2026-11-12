// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include "navigation_context.h"
#include "search_query.h"
#include "incremental_registry.h"
#include "navigation_stop.h"
#include <limits>

using namespace rgn;
using namespace rgn_java;

namespace {
struct ContextData {
    explicit ContextData(NavigationContext input) : value(std::move(input)) {}
    NavigationContext value;
};
struct AgentData {
    AgentData(std::shared_ptr<const ContextData> input, MovementBody body)
        : context(std::move(input)), value(context->value.agent(body)) {}
    std::shared_ptr<const ContextData> context;
    AgentPlanRequest value;
    std::optional<NavigationProfile> profile;
    SourceRevision orientationFrame{};
    std::shared_ptr<HostWorld> current, planning;
};
bool validRevision(RgnRevision value) noexcept {
    return value.identity && value.revision;
}

}

struct RgnNavigationContext {
    const std::thread::id owner = std::this_thread::get_id();
    std::shared_ptr<const ContextData> data;
};
struct RgnAgentRequest {
    const std::thread::id owner = std::this_thread::get_id();
    std::shared_ptr<AgentData> data;
};
GroundBuildResult rgn_java::buildContextGroundGeometry(const RgnGroundGeometryInput& input,
                                                       std::span<const RgnTriangle> triangles,
                                                       WorkBudget& work,
                                                       const GroundMesh* resident,
                                                       bool topologyReuse) {
    // Reuse the sole geometry decoder/builder, without giving this geometry
    // setup a body, endpoints, movement catalogue or navigation policy.
    RgnGroundInput geometry{};
    geometry.origin = input.origin;
    geometry.localBounds = input.localBounds;
    geometry.up = input.up;
    geometry.cellSize = input.cellSize;
    geometry.cellHeight = input.cellHeight;
    geometry.bodyHeight = input.bodyHeight;
    geometry.bodyRadius = input.bodyRadius;
    geometry.climb = input.climb;
    geometry.inputError = input.inputError;
    geometry.slopeDegrees = input.slopeDegrees;
    geometry.contourErrorCells = input.contourErrorCells;
    geometry.edgeLengthCells = input.edgeLengthCells;
    geometry.minimumRegionCells = input.minimumRegionCells;
    geometry.mergeRegionCells = input.mergeRegionCells;
    geometry.verticesPerPolygon = input.verticesPerPolygon;
    geometry.meshTemporaryBytes = input.temporaryBytes;
    geometry.meshRetainedBytes = input.retainedBytes;
    geometry.meshCells = input.cells;
    return buildGroundGeometry(geometry,
                               revision(input.revision),
                               triangles,
                               work,
                               *std::pmr::new_delete_resource(),
                               resident,
                               topologyReuse);
}
RgnStatus
rgn_java::captureNavigationContext(NavigationBuilder& builder,
                                   const RgnNavigationContextLimits& limits,
                                   WorkBudget& work,
                                   RgnNavigationContext** output,
                                   RgnNavigationContextReport& report,
                                   std::size_t extraControlBytes,
                                   std::shared_ptr<const SearchRegistry> search,
                                   std::shared_ptr<const IncrementalSearchRegistry> repair) {
    // One shared static registry (selected or integrated) and repair registry, O(1) owners.
    // Kernel capture accounts V variant payload once; geometry/registry/control
    // allocations and host retirement costs are separate, never per-agent copies.
    builder.search(search ? std::move(search) : std::make_shared<const SearchRegistry>())
        .repair(repair ? std::move(repair) : std::make_shared<const IncrementalSearchRegistry>());
    auto captured = builder.capture({limits.maximumChoices,
                                     limits.maximumDurations,
                                     limits.maximumVariants,
                                     limits.maximumBytes},
                                    work,
                                    *std::pmr::new_delete_resource());
    report.captureWork = captured.statistics.work;
    report.residentBytes = captured.statistics.residentBytes;
    report.peakBytes = captured.statistics.peakBytes;
    report.quotaControlBytes = captured.statistics.quotaControlBytes;
    if (!captured.context)
        return wire(captured.problem);
    constexpr auto controls = sizeof(RgnNavigationContext) + sizeof(ContextData);
    if (extraControlBytes > std::numeric_limits<uint64_t>::max() - controls)
        return rgnMemoryLimit;
    auto handle = std::make_unique<RgnNavigationContext>();
    handle->data = std::make_shared<ContextData>(std::move(*captured.context));
    report.transportControlBytes = controls + extraControlBytes;
    *output = handle.release();
    return rgnReady;
}

RgnStatus rgn_java::selectNavigationRegistries(const RgnNavigationRegistries* selection,
                                               SelectedNavigationRegistries& output) noexcept {
    if (!selection)
        return rgnInvalid;
    if (selection->search) {
        const auto status = search_wire::shareRegistry(selection->search, output.search);
        if (status != rgnReady)
            return status;
    }
    if (selection->repair)
        return incremental_wire::shareRegistry(selection->repair, output.repair);
    return rgnReady;
}

namespace {
RgnStatus accessContext(const RgnNavigationContext* context) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!context)
        return rgnInvalid;
    return context->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
RgnStatus accessRequest(const RgnAgentRequest* request) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!request)
        return rgnInvalid;
    return request->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}

template <class Operation>
RgnStatus mutate(RgnAgentRequest* request, Operation operation) noexcept {
    if (const auto status = accessRequest(request); status != rgnReady)
        return status;
    if (request->data.use_count() != 1)
        return rgnAuthorityUnresolved;
    const CallGuard guard;
    try {
        return operation(*request->data);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
RgnStatus endpoint(RgnAgentRequest* request,
                   const RgnState* input,
                   bool goal,
                   std::optional<uint32_t> tag = {}) {
    return mutate(request, [&](AgentData& data) {
        if (!input || !valid(*input))
            return rgnInvalid;
        const auto value = state(*input);
        if (tag) {
            const auto domain = sourceDomain(*tag);
            if (!domain)
                return rgnInvalid;
            if (goal)
                data.value.goal(*domain, value);
            else
                data.value.from(*domain, value);
        } else if (goal) {
            data.value.goal(value);
        } else {
            data.value.from(value);
        }
        return rgnReady;
    });
}
RgnStatus world(RgnAgentRequest* request, const RgnAgentWorldBindings* bindings, bool planning) {
    return mutate(request, [&](AgentData& data) {
        const auto* input = bindings ? bindings->world : nullptr;
        if (!input || !validRevision(input->revision) || !input->validate
            || !vector(input->gravity).finite() || (bindings->following && bindings->snapshotPose)
            || (bindings->following && !validFollowingHost(*bindings->following))
            || (bindings->snapshotPose && !bindings->snapshotPose->sample))
            return rgnInvalid;
        auto next = std::make_shared<HostWorld>(
            RgnGroundHost{nullptr, input->validate, input->user}, input->revision, input->gravity);
        // Fixed descriptors: O(1) adaptation/retained state, at most old+new worlds
        // during publication. Host callbacks are borrowed, not invoked here.
        // Native/standard control allocations and callback work are separate.
        if (bindings->following)
            next->configureFollowing(*bindings->following);
        if (bindings->snapshotPose)
            next->configureSnapshotPose(*bindings->snapshotPose);
        // Pin old values through publication of both native request and adapter.
        auto previous = planning ? data.planning : data.current;
        if (planning) {
            data.value.planning(next);
            data.planning = std::move(next);
        } else {
            data.value.in(next);
            data.current = std::move(next);
        }
        return rgnReady;
    });
}
RgnStatus orientationStatus(const AgentData& data, bool repair) noexcept {
    if (!data.orientationFrame.identity)
        return rgnReady;
    const auto frame = data.current->steeringFrame();
    if (!frame.identity || (repair && !data.planning->samplesPose()))
        return rgnUnsupported;
    return frame == data.orientationFrame ? rgnReady : rgnStale;
}
}
namespace {
RgnStatus contextGround(const RgnGroundGeometryInput* input,
                        const RgnGroundProfileSource* source,
                        const RgnTriangle* triangles,
                        uint64_t triangleCount,
                        RgnGroundSample sampler,
                        void* user,
                        const RgnNavigationContextLimits* limits,
                        RgnNavigationContext** output,
                        RgnNavigationContextReport* report,
                        std::shared_ptr<const SearchRegistry> search,
                        std::shared_ptr<const IncrementalSearchRegistry> repair = {}) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!input || !source || !triangles || !triangleCount || !sampler || !limits || input->reserved
        || !validRevision(input->revision)
        || !validProfileGroundSpacing(source->edgeSpacing, source->projectionDistance))
        return report->status = rgnInvalid;
    if (triangleCount > PTRDIFF_MAX / sizeof(Triangle)
        || triangleCount > limits->inputBytes / sizeof(Triangle))
        return report->status = rgnMemoryLimit;
    const CallGuard guard;
    WorkBudget work(limits->work);
    RgnStatus status;
    try {
        if (!work.consume(triangleCount))
            status = rgnWorkLimit;
        else {
            auto built = buildContextGroundGeometry(*input, {triangles, triangleCount}, work);
            report->geometryRetainedBytes = built.statistics.retainedBytes;
            report->geometryControlBytes = built.statistics.controlBytes;
            if (!built.mesh)
                status = wire(built.status);
            else {
                NavigationBuilder builder;
                builder.ground(std::shared_ptr<GroundMesh>(std::move(built.mesh)),
                               std::make_shared<HostWorld>(RgnGroundHost{sampler, nullptr, user},
                                                           input->revision,
                                                           RgnVec3{}),
                               {source->edgeSpacing, source->projectionDistance},
                               {source->sourceStates, source->sourceBytes});
                status = captureNavigationContext(builder,
                                                  *limits,
                                                  work,
                                                  output,
                                                  *report,
                                                  0,
                                                  std::move(search),
                                                  std::move(repair));
            }
        }
    } catch (const std::bad_alloc&) {
        status = rgnAllocationFailure;
    } catch (...) {
        status = rgnNativeFailure;
    }
    report->work = work.used();
    return report->status = status;
}
}
RgnStatus rgnNavigationContextGround(const RgnGroundGeometryInput* input,
                                     const RgnGroundProfileSource* source,
                                     const RgnTriangle* triangles,
                                     uint64_t triangleCount,
                                     RgnGroundSample sampler,
                                     void* user,
                                     const RgnNavigationContextLimits* limits,
                                     RgnNavigationContext** output,
                                     RgnNavigationContextReport* report) {
    return contextGround(
        input, source, triangles, triangleCount, sampler, user, limits, output, report, {});
}
RgnStatus rgnNavigationContextGroundWithSearchRegistry(const RgnSearchRegistry* registry,
                                                       const RgnGroundGeometryInput* input,
                                                       const RgnGroundProfileSource* source,
                                                       const RgnTriangle* triangles,
                                                       uint64_t triangleCount,
                                                       RgnGroundSample sampler,
                                                       void* user,
                                                       const RgnNavigationContextLimits* limits,
                                                       RgnNavigationContext** output,
                                                       RgnNavigationContextReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    std::shared_ptr<const SearchRegistry> selected;
    if (const auto status = search_wire::shareRegistry(registry, selected); status != rgnReady)
        return refuseContext(status, output, report);
    return contextGround(input,
                         source,
                         triangles,
                         triangleCount,
                         sampler,
                         user,
                         limits,
                         output,
                         report,
                         std::move(selected));
}

namespace {
RgnStatus contextVolume(const RgnRevision* source,
                        const RgnVolumeRegionInput* input,
                        const RgnVolumeVariant* variants,
                        uint64_t variantCount,
                        RgnVolumeClassify classify,
                        void* user,
                        const RgnNavigationContextLimits* limits,
                        RgnNavigationContext** output,
                        RgnNavigationContextReport* report,
                        std::shared_ptr<const SearchRegistry> search,
                        std::shared_ptr<const IncrementalSearchRegistry> repair = {}) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!source || !validRevision(*source) || !input || !variants || !variantCount || !classify
        || !limits || input->reserved)
        return report->status = rgnInvalid;
    if (variantCount > PTRDIFF_MAX / sizeof(VolumeMovementVariant)
        || variantCount > limits->inputBytes / sizeof(VolumeMovementVariant)
        || variantCount > limits->maximumVariants)
        return report->status = rgnMemoryLimit;
    const CallGuard guard;
    WorkBudget work(limits->work);
    RgnStatus status;
    try {
        if (!work.consume(variantCount))
            status = rgnWorkLimit;
        else {
            // V fixed variants: O(V) conversion scratch, capped before allocation.
            // Native capture owns its own bounded copy; geometry has separate caps.
            std::vector<VolumeMovementVariant> converted;
            converted.reserve(variantCount);
            for (const auto& variant : std::span(variants, variantCount))
                converted.push_back({vector(variant.velocity), variant.hostState});
            auto built = buildVolumeGeometry(
                *input, revision(*source), classify, user, work, *std::pmr::new_delete_resource());
            report->geometryRetainedBytes = built.statistics.retainedBytes;
            report->geometryControlBytes = built.statistics.controlBytes;
            if (!built.volume)
                status = wire(built.status);
            else {
                NavigationBuilder builder;
                builder.volume(
                    std::shared_ptr<Volume>(std::move(built.volume)),
                    converted,
                    {input->sourceBytes, input->sourceScratchBytes, input->proposalsPerState});
                status = captureNavigationContext(builder,
                                                  *limits,
                                                  work,
                                                  output,
                                                  *report,
                                                  0,
                                                  std::move(search),
                                                  std::move(repair));
            }
        }
    } catch (const std::bad_alloc&) {
        status = rgnAllocationFailure;
    } catch (...) {
        status = rgnNativeFailure;
    }
    report->work = work.used();
    return report->status = status;
}
}
RgnStatus rgnNavigationContextVolume(const RgnRevision* source,
                                     const RgnVolumeRegionInput* input,
                                     const RgnVolumeVariant* variants,
                                     uint64_t variantCount,
                                     RgnVolumeClassify classify,
                                     void* user,
                                     const RgnNavigationContextLimits* limits,
                                     RgnNavigationContext** output,
                                     RgnNavigationContextReport* report) {
    return contextVolume(
        source, input, variants, variantCount, classify, user, limits, output, report, {});
}
RgnStatus rgnNavigationContextVolumeWithSearchRegistry(const RgnSearchRegistry* registry,
                                                       const RgnRevision* source,
                                                       const RgnVolumeRegionInput* input,
                                                       const RgnVolumeVariant* variants,
                                                       uint64_t variantCount,
                                                       RgnVolumeClassify classify,
                                                       void* user,
                                                       const RgnNavigationContextLimits* limits,
                                                       RgnNavigationContext** output,
                                                       RgnNavigationContextReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    std::shared_ptr<const SearchRegistry> selected;
    if (const auto status = search_wire::shareRegistry(registry, selected); status != rgnReady)
        return refuseContext(status, output, report);
    return contextVolume(source,
                         input,
                         variants,
                         variantCount,
                         classify,
                         user,
                         limits,
                         output,
                         report,
                         std::move(selected));
}

RgnStatus rgnNavigationContextGroundWithRegistries(const RgnNavigationRegistries* registries,
                                                   const RgnGroundGeometryInput* input,
                                                   const RgnGroundProfileSource* source,
                                                   const RgnTriangle* triangles,
                                                   uint64_t triangleCount,
                                                   RgnGroundSample sampler,
                                                   void* user,
                                                   const RgnNavigationContextLimits* limits,
                                                   RgnNavigationContext** output,
                                                   RgnNavigationContextReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    SelectedNavigationRegistries selected;
    if (const auto status = selectNavigationRegistries(registries, selected); status != rgnReady)
        return refuseContext(status, output, report);
    return contextGround(input,
                         source,
                         triangles,
                         triangleCount,
                         sampler,
                         user,
                         limits,
                         output,
                         report,
                         std::move(selected.search),
                         std::move(selected.repair));
}
RgnStatus rgnNavigationContextVolumeWithRegistries(const RgnNavigationRegistries* registries,
                                                   const RgnRevision* source,
                                                   const RgnVolumeRegionInput* input,
                                                   const RgnVolumeVariant* variants,
                                                   uint64_t variantCount,
                                                   RgnVolumeClassify classify,
                                                   void* user,
                                                   const RgnNavigationContextLimits* limits,
                                                   RgnNavigationContext** output,
                                                   RgnNavigationContextReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    SelectedNavigationRegistries selected;
    if (const auto status = selectNavigationRegistries(registries, selected); status != rgnReady)
        return refuseContext(status, output, report);
    return contextVolume(source,
                         input,
                         variants,
                         variantCount,
                         classify,
                         user,
                         limits,
                         output,
                         report,
                         std::move(selected.search),
                         std::move(selected.repair));
}

RgnStatus rgnNavigationContextDestroy(RgnNavigationContext* context) {
    if (const auto status = accessContext(context); status != rgnReady)
        return status;
    if (context->data.use_count() != 1)
        return rgnAuthorityUnresolved;
    const CallGuard guard;
    delete context;
    return rgnReady;
}
RgnStatus rgnNavigationContextAgent(const RgnNavigationContext* context,
                                    uint64_t body,
                                    RgnAgentRequest** output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = nullptr;
    if (const auto status = accessContext(context); status != rgnReady)
        return status;
    const CallGuard guard;
    try {
        auto request = std::make_unique<RgnAgentRequest>();
        request->data = std::make_shared<AgentData>(context->data, MovementBody{body});
        *output = request.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
RgnStatus rgnAgentRequestUsingProfile(RgnAgentRequest* request,
                                      const RgnNavigationProfile* profile) {
    if (const auto status = access(profile); status != rgnReady)
        return status;
    return mutate(request, [&](AgentData& data) {
        auto previous = data.profile;
        data.value.usingProfile(profile->value);
        data.profile = profile->value;
        data.orientationFrame = profile->orientationFrame;
        return rgnReady;
    });
}
RgnStatus rgnAgentRequestBindWorld(RgnAgentRequest* request,
                                   uint32_t role,
                                   const RgnAgentWorldBindings* bindings) {
    if (const auto status = accessRequest(request); status != rgnReady)
        return status;
    if (role != rgnAgentCurrentWorld && role != rgnAgentPlanningWorld)
        return rgnInvalid;
    return world(request, bindings, role == rgnAgentPlanningWorld);
}
RgnStatus rgnAgentRequestIn(RgnAgentRequest* request, const RgnAgentWorldInput* input) {
    const RgnAgentWorldBindings bindings{input, nullptr, nullptr};
    return world(request, &bindings, false);
}
RgnStatus rgnAgentRequestPlanning(RgnAgentRequest* request, const RgnAgentWorldInput* input) {
    const RgnAgentWorldBindings bindings{input, nullptr, nullptr};
    return world(request, &bindings, true);
}
RgnStatus rgnAgentRequestFrom(RgnAgentRequest* request, const RgnState* input) {
    return endpoint(request, input, false);
}
RgnStatus
rgnAgentRequestFromDomain(RgnAgentRequest* request, uint32_t domain, const RgnState* input) {
    return endpoint(request, input, false, domain);
}
RgnStatus rgnAgentRequestAfterStop(RgnAgentRequest* request,
                                   const RgnNavigationStop* proof,
                                   const RgnObservation* observed,
                                   const RgnNavigationStopConnector* connector,
                                   const RgnNavigationStopSetupLimits* limits,
                                   RgnNavigationStopSetupReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!report)
        return rgnInvalid;
    *report = {};
    if (proof) {
        if (const auto status = access(proof); status != rgnReady)
            return report->status = status;
    }
    if (connector) {
        if (const auto status = access(connector->profile); status != rgnReady)
            return report->status = status;
    }
    if (!observed || !valid(*observed) || !limits)
        return report->status = rgnInvalid;
    WorkBudget work(limits->work);
    const auto status = mutate(request, [&](AgentData& data) -> RgnStatus {
        std::optional<NavigationStopConnector> selected;
        if (connector) {
            if (!std::isfinite(connector->duration) || connector->duration <= 0)
                return rgnInvalid;
            std::string_view key;
            if (const auto status = profileKey(connector->movement, limits->maximumKeyBytes, key);
                status != rgnReady)
                return status;
            // M selected entries, K key bytes: O(M + M*K) worst-case lookup,
            // O(1) temporary state and one shared model. Charge one metadata
            // comparison, then K before each equal-length content comparison.
            // No index/history retained; model retirement/host costs excluded.
            for (const auto& movement : connector->profile->value.configuration.movements()) {
                if (!work.consume(1))
                    return rgnWorkLimit;
                const auto candidate = movement.entry->key();
                if (candidate.size() != key.size())
                    continue;
                if (!work.consume(key.size()))
                    return rgnWorkLimit;
                if (candidate == key) {
                    selected = NavigationStopConnector{movement.entry->choice().model,
                                                       connector->duration};
                    break;
                }
            }
            if (!selected)
                return rgnUnsupported;
        }
        if (!work.consume(1))
            return rgnWorkLimit;
        data.value.afterStop(proof ? std::optional{proof->value} : std::nullopt,
                             observation(*observed),
                             std::move(selected));
        return rgnReady;
    });
    report->work = work.used();
    return report->status = status;
}
RgnStatus rgnAgentRequestGoal(RgnAgentRequest* request, const RgnState* input) {
    return endpoint(request, input, true);
}
RgnStatus
rgnAgentRequestGoalDomain(RgnAgentRequest* request, uint32_t domain, const RgnState* input) {
    return endpoint(request, input, true, domain);
}
RgnStatus rgnAgentRequestOpen(const RgnAgentRequest* request,
                              const RgnRevision* version,
                              uint64_t maximumWork,
                              RgnPlan** output,
                              RgnPlanReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (const auto status = accessRequest(request); status != rgnReady)
        return report->status = status;
    const auto& data = *request->data;
    if (!version || !data.profile || !data.current)
        return report->status = rgnInvalid;
    if (const auto status = orientationStatus(data, false); status != rgnReady)
        return report->status = status;
    const CallGuard guard;
    try {
        auto plan =
            std::make_unique<RgnPlan>(data.current, maximumWork, data.profile->configuration);
        plan->navigationInputs = request->data;
        auto built =
            data.value.open(revision(*version), plan->work, *std::pmr::new_delete_resource());
        if (!built.plan)
            return planReport(*report, *plan, wire(built.problem));
        plan->plan = std::move(built.plan);
        const auto status = planReport(*report, *plan, wire(plan->plan->report()));
        if (status == rgnPlanning || status == rgnReady)
            *output = plan.release();
        return status;
    } catch (const std::bad_alloc&) {
        return report->status = rgnAllocationFailure;
    } catch (...) {
        return report->status = rgnNativeFailure;
    }
}
RgnStatus rgnAgentRequestOpenSession(const RgnAgentRequest* request,
                                     const RgnSessionRevisions* versions,
                                     const RgnRevision* version,
                                     uint64_t maximumWork,
                                     RgnPlan** output,
                                     RgnSessionReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (const auto status = accessRequest(request); status != rgnReady)
        return report->plan.status = status;
    const auto& data = *request->data;
    if (!versions || !version || !data.profile || !data.current || !data.planning)
        return report->plan.status = rgnInvalid;
    if (const auto status = orientationStatus(data, true); status != rgnReady)
        return report->plan.status = status;
    const CallGuard guard;
    try {
        const auto& config =
            data.profile->repair ? *data.profile->repair : data.profile->configuration;
        auto plan = std::make_unique<RgnPlan>(data.planning, maximumWork, config);
        plan->navigationInputs = request->data;
        auto built = data.value.openSession(
            {revision(versions->source), revision(versions->graph), revision(*version)},
            plan->work,
            *std::pmr::new_delete_resource());
        if (!built.session)
            return planReport(report->plan, *plan, wire(built));
        auto owner = std::make_unique<IncrementalPlan>();
        owner->live = data.current;
        owner->changedStates = config.values().incremental->maximumChangedStates;
        owner->snapshotRevision = {data.planning->revision().identity,
                                   data.planning->revision().revision};
        owner->session = std::move(built.session);
        plan->incremental = std::move(owner);
        return publishSession(plan, output, *report, wire(plan->incremental->session->report()));
    } catch (const std::bad_alloc&) {
        return report->plan.status = rgnAllocationFailure;
    } catch (...) {
        return report->plan.status = rgnNativeFailure;
    }
}
RgnStatus rgnAgentRequestDestroy(RgnAgentRequest* request) {
    if (const auto status = accessRequest(request); status != rgnReady)
        return status;
    if (request->data.use_count() != 1)
        return rgnAuthorityUnresolved;
    const CallGuard guard;
    delete request;
    return rgnReady;
}
