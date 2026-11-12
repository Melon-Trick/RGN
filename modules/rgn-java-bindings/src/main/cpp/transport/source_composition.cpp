// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "rotation.h"
#include "navigation_context.h"
#include "search_query.h"
#include "navigation_profile.h"
#include "geometry/resources.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn_java;
struct Failure {
    RgnStatus status;
};
void require(bool value, RgnStatus status) {
    if (!value)
        throw Failure{status};
}
void charge(WorkBudget& work, uint64_t count = 1) {
    require(work.consume(count), rgnWorkLimit);
}
bool validRevision(RgnRevision value) {
    return value.identity && value.revision;
}
SearchSourceStatus samplingStatus(RgnStatus status) {
    switch (status) {
        case rgnReady:
            return SearchSourceStatus::ready;
        case rgnUnsupported:
            return SearchSourceStatus::unsupported;
        case rgnStale:
            return SearchSourceStatus::stale;
        case rgnMissingData:
            return SearchSourceStatus::missingData;
        case rgnWorkLimit:
            return SearchSourceStatus::workLimit;
        case rgnMemoryLimit:
            return SearchSourceStatus::memoryLimit;
        case rgnAllocationFailure:
            return SearchSourceStatus::allocationFailure;
        case rgnInvalid:
            return SearchSourceStatus::invalid;
        default:
            return SearchSourceStatus::callbackFailure;
    }
}
class BodySampler final : public GroundStateSampler {
public:
    BodySampler(RgnGroundSamplingProvider callbacks, MovementBody body, SourceRevision policy)
        : callbacks_(callbacks), body_(body), policy_(policy) {}
    SourceRevision revision() const noexcept override {
        return policy_;
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              uint32_t polygon,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        const auto point = mesh.frame().toWorld(local);
        if (!point)
            return SearchSourceStatus::numericRange;
        QuotaResource scratch(callbacks_.maximumConversionBytes, context.memory);
        try {
            // C capacity, M emitted states: O(C+M) charged initialization and
            // conversion, O(C) transient wire payload, zero retained buffer.
            // Invalid sentinels require complete records, not partially written
            // data accepted as zero state. Host/model and allocator costs separate.
            if (!context.work.consume(callbacks_.maximumStatesPerSample)
                || !context.work.consume(1))
                return SearchSourceStatus::workLimit;
            std::pmr::vector<RgnState> states(&scratch);
            states.resize(callbacks_.maximumStatesPerSample);
            for (auto& value : states)
                value.reserved = std::numeric_limits<uint32_t>::max();
            const auto worldPoint = wire(*point);
            const RgnRevision policy{policy_.identity, policy_.revision};
            uint64_t count{}, used{};
            auto status = callbacks_.sample(callbacks_.user,
                                            body_.value,
                                            &policy,
                                            polygon,
                                            &worldPoint,
                                            states.data(),
                                            states.size(),
                                            &count,
                                            context.work.limit() - context.work.used(),
                                            &used);
            if (!context.work.consume(used))
                return SearchSourceStatus::workLimit;
            if (status == rgnAbsent && count == 0)
                status = rgnReady;
            if (status != rgnReady)
                return samplingStatus(status);
            if (count > states.size())
                return SearchSourceStatus::callbackFailure;
            for (const auto& value : std::span(states.data(), count)) {
                if (!context.work.consume(1))
                    return SearchSourceStatus::workLimit;
                if (!valid(value) || !vector(value.position).finite()
                    || !vector(value.velocity).finite())
                    return SearchSourceStatus::callbackFailure;
                if (!sink.offer(state(value)))
                    return SearchSourceStatus::invalid;
            }
            return SearchSourceStatus::ready;
        } catch (const std::bad_alloc&) {
            return scratch.exhausted() ? SearchSourceStatus::memoryLimit
                                       : SearchSourceStatus::allocationFailure;
        } catch (...) {
            return SearchSourceStatus::callbackFailure;
        }
    }

private:
    RgnGroundSamplingProvider callbacks_;
    MovementBody body_;
    SourceRevision policy_;
};
class BodySamplers final : public GroundSamplerProvider {
public:
    explicit BodySamplers(RgnGroundSamplingProvider callbacks) : callbacks_(callbacks) {}
    GroundSamplerAcquisition acquire(MovementBody body, WorkContext& context) override {
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        RgnRevision policy{};
        uint64_t used{};
        RgnStatus status;
        try {
            status = callbacks_.acquirePolicy(callbacks_.user,
                                              body.value,
                                              &policy,
                                              context.work.limit() - context.work.used(),
                                              &used);
        } catch (...) {
            return {SearchSourceStatus::callbackFailure, {}};
        }
        if (!context.work.consume(used))
            return {SearchSourceStatus::workLimit, {}};
        if (status != rgnReady)
            return {status == rgnAbsent ? SearchSourceStatus::missingData : samplingStatus(status),
                    {}};
        if (!validRevision(policy))
            return {SearchSourceStatus::callbackFailure, {}};
        // O(1) bound-body control, no policy/model/geometry copy or agent cache.
        // Policy data remains immutable and host-owned; standard control/host
        // payloads are separate from the composition's measured PMR tables.
        return {SearchSourceStatus::ready,
                std::make_shared<BodySampler>(callbacks_, body, revision(policy))};
    }

private:
    RgnGroundSamplingProvider callbacks_;
};
NavigationSourceDomain domain(uint32_t value) {
    const auto decoded = sourceDomain(value);
    require(decoded.has_value(), rgnInvalid);
    return *decoded;
}
void declared(const RgnNavigationSourceComposition& input, uint32_t value) {
    static_cast<void>(domain(value));
    require(value == rgnSourceGround ? input.ground != nullptr : input.volume != nullptr,
            rgnInvalid);
}
void reserve(uint64_t& bytes, uint64_t count, std::size_t size) {
    require(count <= static_cast<uint64_t>(PTRDIFF_MAX) / size && count <= bytes / size,
            rgnMemoryLimit);
    bytes -= count * size;
}
struct Draft {
    explicit Draft(std::pmr::memory_resource& memory)
        : ports(&memory), transfers(&memory), groundKeys(&memory), volumeKeys(&memory),
          variants(&memory) {}
    std::pmr::vector<NavigationSourcePort> ports;
    std::pmr::vector<NavigationSourceTransfer> transfers;
    std::pmr::vector<std::string_view> groundKeys, volumeKeys;
    std::pmr::vector<VolumeMovementVariant> variants;
    NavigationSourceComposition value{};
};
void decode(const RgnNavigationSourceComposition& input,
            const RgnNavigationContextLimits& limits,
            Draft& out,
            WorkBudget& work) {
    charge(work);
    require(input.ground || input.volume, rgnInvalid);
    require(limits.maximumBytes != 0, rgnMemoryLimit);
    declared(input, input.initialDomain);
    declared(input, input.terminalDomain);
    require((!input.portCount || input.ports) && (!input.transferCount || input.transfers),
            rgnInvalid);
    require(input.portCount <= input.limits.maximumPorts
                && input.transferCount <= input.limits.maximumTransfers,
            rgnMemoryLimit);
    auto bytes = limits.inputBytes;
    reserve(bytes, 1, sizeof(RgnNavigationSourceComposition));
    reserve(bytes,
            input.portCount,
            std::max(sizeof(RgnNavigationSourcePort), sizeof(NavigationSourcePort)));
    reserve(bytes,
            input.transferCount,
            std::max(sizeof(RgnNavigationSourceTransfer), sizeof(NavigationSourceTransfer)));
    uint64_t references{}, keyBytes{};
    const auto key = [&](RgnSteeringKey value) {
        require(value.data && value.bytes, rgnInvalid);
        require(references < input.limits.maximumMovementKeys && references < limits.maximumChoices
                    && value.bytes <= input.limits.maximumKeyBytes - keyBytes,
                rgnMemoryLimit);
        reserve(bytes, value.bytes, sizeof(char));
        charge(work, value.bytes);
        charge(work);
        ++references;
        keyBytes += value.bytes;
        return std::string_view(value.data, value.bytes);
    };
    const auto role = [&](const RgnSteeringKey* values,
                          uint64_t count,
                          std::pmr::vector<std::string_view>& output) {
        require(!count || values, rgnInvalid);
        reserve(bytes, count, std::max(sizeof(RgnSteeringKey), sizeof(std::string_view)));
        require(count <= input.limits.maximumMovementKeys - references
                    && count <= limits.maximumChoices - references,
                rgnMemoryLimit);
        output.reserve(count);
        for (const auto value : std::span(values, count))
            output.push_back(key(value));
    };
    // At most two resident geometries: O(1) shared-owner copies, no topology/tree
    // allocation or traversal. Descriptor/table conversion stays under inputBytes;
    // existing payload, reference-count controls, backend builds and hosts are separate.
    if (input.ground) {
        const auto& g = *input.ground;
        reserve(bytes, 1, sizeof(RgnNavigationGroundDomain));
        require(g.geometry && g.source && g.sampling && g.sampling->acquirePolicy
                    && g.sampling->sample,
                rgnInvalid);
        const auto& descriptor = *g.geometry;
        require(
            !descriptor.reserved
                && validProfileGroundSpacing(g.source->edgeSpacing, g.source->projectionDistance),
            rgnInvalid);
        auto callbackBytes = g.sampling->maximumConversionBytes;
        reserve(callbackBytes, g.sampling->maximumStatesPerSample, sizeof(RgnState));
        reserve(bytes,
                1,
                sizeof(RgnGroundMeshSource) + sizeof(RgnGroundProfileSource)
                    + sizeof(RgnGroundSamplingProvider));
        std::shared_ptr<const GroundMesh> mesh;
        if (descriptor.kind == rgnGeometryConstruct) {
            require(!descriptor.resident && descriptor.build && !descriptor.build->reserved
                        && validRevision(descriptor.build->revision) && descriptor.triangles
                        && descriptor.triangleCount,
                    rgnInvalid);
            reserve(bytes, 1, sizeof(RgnGroundGeometryInput));
            reserve(
                bytes, descriptor.triangleCount, std::max(sizeof(RgnTriangle), sizeof(Triangle)));
        } else {
            require(descriptor.kind == rgnGeometryResident && !descriptor.build
                        && !descriptor.triangles && !descriptor.triangleCount,
                    rgnInvalid);
            const auto status = geometry::access(descriptor.resident);
            require(status == rgnReady, status);
            mesh = descriptor.resident->value_;
        }
        role(g.movements, g.movementCount, out.groundKeys);
        out.value.ground =
            NavigationGroundDomain{std::move(mesh),
                                   {},
                                   {g.source->edgeSpacing, g.source->projectionDistance},
                                   {g.source->sourceStates, g.source->sourceBytes},
                                   out.groundKeys};
    }
    if (input.volume) {
        const auto& v = *input.volume;
        reserve(bytes, 1, sizeof(RgnNavigationVolumeDomain));
        require(v.geometry && !v.geometry->reserved && v.source && v.variants && v.variantCount
                    && vector(v.translation).finite(),
                rgnInvalid);
        const auto& descriptor = *v.geometry;
        std::shared_ptr<const Volume> volume;
        reserve(bytes, 1, sizeof(RgnVolumeGeometrySource) + sizeof(RgnVolumeSourceLimits));
        if (descriptor.kind == rgnGeometryConstruct) {
            require(!descriptor.resident && descriptor.build && !descriptor.build->reserved
                        && validRevision(descriptor.build->revision) && descriptor.classify,
                    rgnInvalid);
            reserve(bytes, 1, sizeof(RgnVolumeGeometryInput));
        } else {
            require(descriptor.kind == rgnGeometryResident && !descriptor.build
                        && !descriptor.classify && !descriptor.user,
                    rgnInvalid);
            const auto status = geometry::access(descriptor.resident);
            require(status == rgnReady, status);
            volume = descriptor.resident->value_;
        }
        require(v.variantCount <= limits.maximumVariants, rgnMemoryLimit);
        reserve(bytes,
                v.variantCount,
                std::max(sizeof(RgnVolumeVariant), sizeof(VolumeMovementVariant)));
        role(v.movements, v.movementCount, out.volumeKeys);
        out.variants.reserve(v.variantCount);
        for (const auto& item : std::span(v.variants, v.variantCount)) {
            charge(work);
            require(vector(item.velocity).finite(), rgnInvalid);
            out.variants.push_back({vector(item.velocity), item.hostState});
        }
        out.value.volume = NavigationVolumeDomain{
            std::move(volume),
            out.variants,
            {v.source->bytes, v.source->scratchBytes, v.source->proposalsPerState},
            out.volumeKeys,
            vector(v.translation),
            {},
            {},
            {}};
        if (v.frame) {
            reserve(bytes, 1, sizeof(RgnPlacementRotation));
            charge(work);
            const auto rotation = decodeRotation(v.frame->rotation);
            require(rotation && std::isfinite(v.frame->maximumPositionError)
                        && std::isfinite(v.frame->maximumVelocityError)
                        && v.frame->maximumPositionError >= 0 && v.frame->maximumVelocityError >= 0,
                    rgnInvalid);
            out.value.volume->rotation = *rotation;
            out.value.volume->maximumPositionRoundTripError = v.frame->maximumPositionError;
            out.value.volume->maximumVelocityRoundTripError = v.frame->maximumVelocityError;
        }
    }
    out.ports.reserve(input.portCount);
    for (const auto& item : std::span(input.ports, input.portCount)) {
        charge(work);
        declared(input, item.domain);
        require(!item.reserved && valid(item.state) && vector(item.state.position).finite()
                    && vector(item.state.velocity).finite()
                    && (item.domain == rgnSourceGround || !item.state.hasSupport),
                rgnInvalid);
        out.ports.push_back({domain(item.domain), state(item.state)});
    }
    out.transfers.reserve(input.transferCount);
    for (const auto& item : std::span(input.transfers, input.transferCount)) {
        charge(work);
        require(item.from < out.ports.size() && item.target < out.ports.size()
                    && out.ports[item.from].domain != out.ports[item.target].domain
                    && std::isfinite(item.duration) && item.duration > 0,
                rgnInvalid);
        out.transfers.push_back({item.from, item.target, key(item.movement), item.duration});
    }
    out.value.ports = out.ports;
    out.value.transfers = out.transfers;
    out.value.initialDomain = domain(input.initialDomain);
    out.value.terminalDomain = domain(input.terminalDomain);
    const auto& cap = input.limits;
    out.value.limits = {cap.maximumPorts,
                        cap.maximumTransfers,
                        cap.maximumMovementKeys,
                        cap.maximumKeyBytes,
                        cap.maximumRetainedBytes,
                        cap.maximumScratchBytes};
}
void add(uint64_t& value, std::size_t count) {
    require(count <= std::numeric_limits<uint64_t>::max() - value, rgnMemoryLimit);
    value += count;
}
}

namespace {
RgnStatus compositionContext(const RgnNavigationSourceComposition* input,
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
    if (!input || !limits)
        return report->status = rgnInvalid;
    WorkBudget work(limits->work);
    QuotaResource conversion(limits->inputBytes, *std::pmr::new_delete_resource());
    RgnStatus status;
    try {
        Draft draft(conversion);
        // P ports, T transfers, R keys, K key bytes, V variants: O(P+T+R+K+V)
        // charged setup conversion and O(P+T+R+V) transient native records under
        // inputBytes. Capture owns one retained copy under its own quota; no
        // per-agent geometry/registry copy. Builders/host/control costs separate.
        decode(*input, *limits, draft, work);
        // Decode is callback-free and captures resident owners after checking
        // their threads. All builders/samplers/capture run under the one fence.
        const CallGuard guard;
        if (input->ground) {
            const auto& g = *input->ground;
            const auto& descriptor = *g.geometry;
            if (descriptor.kind == rgnGeometryConstruct) {
                charge(work, descriptor.triangleCount);
                auto mesh = buildContextGroundGeometry(
                    *descriptor.build, {descriptor.triangles, descriptor.triangleCount}, work);
                require(bool(mesh.mesh),
                        mesh.status == GroundBuildStatus::built ? rgnNativeFailure
                                                                : wire(mesh.status));
                add(report->geometryRetainedBytes, mesh.statistics.retainedBytes);
                add(report->geometryControlBytes, mesh.statistics.controlBytes);
                draft.value.ground->mesh = std::shared_ptr<GroundMesh>(std::move(mesh.mesh));
            } else {
                add(report->geometryRetainedBytes, descriptor.resident->statistics_.retainedBytes);
                add(report->geometryControlBytes, descriptor.resident->statistics_.controlBytes);
            }
            draft.value.ground->samplers = std::make_shared<BodySamplers>(*g.sampling);
        }
        if (input->volume) {
            const auto& v = *input->volume;
            const auto& descriptor = *v.geometry;
            if (descriptor.kind == rgnGeometryConstruct) {
                const auto& b = *descriptor.build;
                RgnVolumeRegionInput specification{};
                specification.origin = b.origin;
                specification.localBounds = b.localBounds;
                specification.maximumDepth = b.maximumDepth;
                specification.temporaryBytes = b.temporaryBytes;
                specification.retainedBytes = b.retainedBytes;
                specification.cells = b.cells;
                auto volume = buildVolumeGeometry(specification,
                                                  revision(b.revision),
                                                  descriptor.classify,
                                                  descriptor.user,
                                                  work,
                                                  *std::pmr::new_delete_resource());
                require(bool(volume.volume),
                        volume.status == VolumeStatus::ready ? rgnNativeFailure
                                                             : wire(volume.status));
                add(report->geometryRetainedBytes, volume.statistics.retainedBytes);
                add(report->geometryControlBytes, volume.statistics.controlBytes);
                draft.value.volume->volume = std::shared_ptr<Volume>(std::move(volume.volume));
            } else {
                const auto state = geometry::hostVolumeState(*descriptor.resident);
                require(state == VolumeStatus::ready, wire(state));
                const auto& stats = draft.value.volume->volume->statistics();
                add(report->geometryRetainedBytes, stats.retainedBytes);
                add(report->geometryControlBytes, stats.controlBytes);
            }
        }
        NavigationBuilder builder;
        builder.composition(draft.value);
        status = captureNavigationContext(builder,
                                          *limits,
                                          work,
                                          output,
                                          *report,
                                          input->ground ? sizeof(BodySamplers) : 0,
                                          std::move(search),
                                          std::move(repair));
    } catch (Failure failure) {
        status = failure.status;
    } catch (const std::bad_alloc&) {
        status = conversion.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        status = rgnNativeFailure;
    }
    report->work = work.used();
    return report->status = status;
}
}
RgnStatus rgnNavigationContextComposition(const RgnNavigationSourceComposition* input,
                                          const RgnNavigationContextLimits* limits,
                                          RgnNavigationContext** output,
                                          RgnNavigationContextReport* report) {
    return compositionContext(input, limits, output, report, {});
}
RgnStatus
rgnNavigationContextCompositionWithSearchRegistry(const RgnSearchRegistry* registry,
                                                  const RgnNavigationSourceComposition* input,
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
    return compositionContext(input, limits, output, report, std::move(selected));
}

RgnStatus rgnNavigationContextCompositionWithRegistries(const RgnNavigationRegistries* registries,
                                                        const RgnNavigationSourceComposition* input,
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
    return compositionContext(
        input, limits, output, report, std::move(selected.search), std::move(selected.repair));
}

RgnStatus rgnPlanSourceComposition(const RgnPlan* plan,
                                   RgnNavigationSourceCompositionReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!report)
        return rgnInvalid;
    *report = {};
    if (const auto status = access(plan); status != rgnReady)
        return report->status = status;
    const CallGuard guard;
    const auto value = plan->incremental ? plan->incremental->session->report().sourceComposition
                       : plan->plan      ? plan->plan->report().sourceComposition
                                         : std::optional<NavigationSourceCompositionStatistics>{};
    if (!value)
        return report->status = rgnUnsupported;
    *report = {value->work,
               value->ports,
               value->transfers,
               value->retainedBytes,
               value->peakRetainedBytes,
               value->peakScratchBytes,
               rgnReady,
               0};
    return rgnReady;
}
RgnStatus rgnSessionSourcePorts(const RgnPlan* plan,
                                uint64_t* ids,
                                uint64_t capacity,
                                RgnSessionSourcePortsReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!report)
        return rgnInvalid;
    *report = {};
    if (const auto status = access(plan); status != rgnReady)
        return report->status = status;
    if (!plan->incremental)
        return report->status = rgnUnsupported;
    const CallGuard guard;
    const auto summary = plan->incremental->session->report();
    if (!summary.sourceComposition)
        return report->status = rgnUnsupported;
    const auto ports = plan->incremental->session->sourcePorts();
    report->source = {summary.source.identity, summary.source.revision};
    report->ports = ports.size();
    if (capacity < ports.size())
        return report->status = rgnMemoryLimit;
    if (!ports.empty() && !ids)
        return report->status = rgnInvalid;
    // P immutable IDs: O(P) copy, zero new storage. No query/callback, mutation,
    // inferred child IDs or geometrical coverage certificate. Caller owns output.
    for (std::size_t i = 0; i < ports.size(); ++i)
        ids[i] = ports[i].value;
    return report->status = rgnReady;
}
