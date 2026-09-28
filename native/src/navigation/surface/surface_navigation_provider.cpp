#include <beyond_the_stars/navigation/foundation/inspection_writer.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/surface/surface_geometry.h>
#include <beyond_the_stars/navigation/surface/surface_graph.h>
#include <beyond_the_stars/navigation/surface/surface_graph_builder.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/navigation/surface/surface_pathfinder.h>
#include <beyond_the_stars/navigation/surface/surface_query_capabilities.h>
#include <beyond_the_stars/navigation/surface/surface_routing_graph.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/core/query_policy_invocation.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <utility>
#include <vector>

#include "beyond_the_stars/planning/core/i_navigation_provider.h"
#include "beyond_the_stars/planning/incremental/navigation_provider_graph.h"

namespace beyond_the_stars {

bool SurfaceBuildSettings::valid() const noexcept {
    return std::isfinite(maximumProjectionDistance) && maximumProjectionDistance >= 0.0F
           && std::isfinite(edgeWeldTolerance) && edgeWeldTolerance > 0.0F
           && std::isfinite(maximumNormalAngleDegrees) && maximumNormalAngleDegrees >= 0.0F
           && maximumNormalAngleDegrees <= 180.0F && std::isfinite(normalChangeCost)
           && normalChangeCost >= 0.0F && maximumTriangles > 0 && maximumEdges > 0;
}

struct SurfaceNavigationProvider::Implementation {
    mutable std::shared_mutex mutex;
    std::shared_ptr<const surface_detail::SurfaceGraph> graph =
        std::make_shared<const surface_detail::SurfaceGraph>();
};

QueryCapabilities SurfaceNavigationProvider::queryCapabilities() const noexcept {
    return navigation_detail::surfaceQueryCapabilities();
}

NavigationInspection SurfaceNavigationProvider::inspect(const InspectionSettings& settings) const {
    NavigationInspection result;
    result.domain = domain();
    result.supported = inspectionLayer(InspectionLayer::surface)
                       | inspectionLayer(InspectionLayer::partitions)
                       | inspectionLayer(InspectionLayer::regions);
    if (!settings.valid()) {
        result.status = InspectionStatus::invalidRequest;
        return result;
    }
    if (!implementation_)
        return result;
    std::shared_ptr<const surface_detail::SurfaceGraph> graph;
    {
        std::shared_lock lock(implementation_->mutex);
        graph = implementation_->graph;
    }
    if (graph->patches.empty())
        return result;
    result.status = InspectionStatus::success;
    result.source = graph->source;
    result.revision = graph->revision;
    result.available = result.supported;
    inspection_detail::Writer writer(result, settings);
    if (writer.wants(InspectionLayer::partitions))
        writer.box(InspectionLayer::partitions, graph->bounds, result.source);
    if (writer.wants(InspectionLayer::surface)) {
        for (const auto& patch : graph->patches) {
            if (!writer.work(inspectionLayer(InspectionLayer::surface)))
                break;
            if (patch.enabled
                && !writer.append({InspectionPrimitiveKind::triangle,
                                   InspectionLayer::surface,
                                   {patch.triangle.a, patch.triangle.b, patch.triangle.c},
                                   patch.id,
                                   0}))
                break;
        }
    }
    if (writer.wants(InspectionLayer::regions)) {
        try {
            // The same admission resource used by search bounds temporary labels/frontier.
            RetainedMemoryBudget budget(settings.maximumScratchBytes);
            foundation_detail::BudgetMemoryResource scratch(budget);
            if (!writer.work(inspectionLayer(InspectionLayer::regions), graph->patches.size()))
                return result;
            foundation_detail::BudgetVector<std::uint32_t> labels(graph->patches.size(), &scratch);
            foundation_detail::BudgetVector<std::size_t> pending(&scratch);
            std::uint32_t region{};
            for (std::size_t seed = 0; seed < graph->patches.size(); ++seed) {
                if (!writer.work(inspectionLayer(InspectionLayer::regions)))
                    return result;
                if (!graph->patches[seed].enabled || labels[seed] != 0)
                    continue;
                labels[seed] = ++region;
                pending.push_back(seed);
                while (!pending.empty()) {
                    const auto current = pending.back();
                    pending.pop_back();
                    for (const auto& edge : graph->patches[current].neighbours) {
                        if (!writer.work(inspectionLayer(InspectionLayer::regions)))
                            return result;
                        if (graph->patches[edge.patch].enabled && labels[edge.patch] == 0) {
                            labels[edge.patch] = region;
                            pending.push_back(edge.patch);
                        }
                    }
                }
            }
            // No partially labelled component is published on exhaustion.
            for (std::size_t index = 0; index < graph->patches.size(); ++index) {
                if (!writer.work(inspectionLayer(InspectionLayer::regions)))
                    return result;
                const auto& patch = graph->patches[index];
                if (patch.enabled
                    && !writer.append({InspectionPrimitiveKind::triangle,
                                       InspectionLayer::regions,
                                       {patch.triangle.a, patch.triangle.b, patch.triangle.c},
                                       patch.id,
                                       labels[index]}))
                    break;
            }
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            result.status = InspectionStatus::budgetExceeded;
            result.truncated |= inspectionLayer(InspectionLayer::regions);
        }
    }
    return result;
}

SurfaceNavigationProvider::SurfaceNavigationProvider()
    : implementation_(std::make_unique<Implementation>()) {}

SurfaceNavigationProvider::~SurfaceNavigationProvider() = default;
SurfaceNavigationProvider::SurfaceNavigationProvider(SurfaceNavigationProvider&&) noexcept =
    default;
SurfaceNavigationProvider&
SurfaceNavigationProvider::operator=(SurfaceNavigationProvider&&) noexcept = default;

SurfaceBuildResult SurfaceNavigationProvider::build(const GeometryProvider& geometry,
                                                    const SurfaceBuildSettings& settings) {
    if (!implementation_)
        implementation_ = std::make_unique<Implementation>();
    if (!settings.valid()) {
        return {SurfaceBuildStatus::invalidInput, 0, 0, "invalid surface build settings"};
    }

    auto output = surface_detail::SurfaceGraphBuilder::build(geometry, settings);
    if (!output.result)
        return output.result;

    std::unique_lock lock(implementation_->mutex);
    static std::atomic_uint64_t nextSource{1};
    output.graph.source = nextSource.fetch_add(1, std::memory_order_relaxed);
    output.graph.revision = implementation_->graph->revision + 1;
    implementation_->graph =
        std::make_shared<const surface_detail::SurfaceGraph>(std::move(output.graph));
    return output.result;
}

bool SurfaceNavigationProvider::valid() const noexcept {
    if (!implementation_)
        return false;
    std::shared_lock lock(implementation_->mutex);
    return !implementation_->graph->patches.empty() && implementation_->graph->bounds.valid();
}

Aabb SurfaceNavigationProvider::bounds() const noexcept {
    if (!implementation_)
        return {};
    std::shared_lock lock(implementation_->mutex);
    return implementation_->graph->bounds;
}

PathResult
SurfaceNavigationProvider::findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!implementation_) {
        return {PathStatus::invalidRequest, {}, "surface provider is not available"};
    }

    std::shared_ptr<const surface_detail::SurfaceGraph> graph;
    {
        std::shared_lock lock(implementation_->mutex);
        graph = implementation_->graph;
    }
    PathResult result;
    query_detail::QueryPolicyInvocation policy(
        options.policies.generic.get(), options.policies.generic ? &options.execution : nullptr);
    if (policy.failed())
        return policy.finish({});
    try {
        // No provider lock spans allocation or optional Engine cache reclamation. Each call owns
        // its resource; concurrent/nested calls share only the atomic admission ledger.
        std::optional<foundation_detail::BudgetMemoryResource> scratch;
        if (options.execution.memoryBudget)
            scratch.emplace(*options.execution.memoryBudget,
                            foundation_detail::BudgetMemoryResource::Reclamation::allowed);
        result =
            surface_detail::SurfacePathfinder::find(*graph,
                                                    start,
                                                    goal,
                                                    options,
                                                    scratch ? &*scratch : nullptr,
                                                    options.policies.generic ? &policy : nullptr);
        result = policy.validatePath(std::move(result), {domain(), graph->source, graph->revision});
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        return {PathStatus::budgetExceeded, {}, "surface query scratch memory budget exceeded"};
    }
    if (!result)
        return result;

    {
        std::shared_lock lock(implementation_->mutex);
        if (implementation_->graph->revision != graph->revision) {
            return {PathStatus::staleVolume, {}, "surface graph changed during the query"};
        }
    }
    return result;
}

NavigationProviderGraphCapture
SurfaceNavigationProvider::captureRoutingGraph(const QueryOptions& options,
                                               const NavigationIncrementalSettings& limits) const {
    if (!implementation_)
        return {PathStatus::invalidRequest, {}, "surface provider unavailable"};
    std::shared_ptr<const surface_detail::SurfaceGraph> graph;
    {
        std::shared_lock lock(implementation_->mutex);
        graph = implementation_->graph;
    }
    return surface_detail::captureSurfaceRoutingGraph(std::move(graph), options, limits);
}

std::optional<SurfaceProjectionResult>
SurfaceNavigationProvider::project(Vec3 point, float maximumDistance) const {
    if (!implementation_ || !point.finite() || !std::isfinite(maximumDistance))
        return std::nullopt;
    std::shared_ptr<const surface_detail::SurfaceGraph> graph;
    {
        std::shared_lock lock(implementation_->mutex);
        graph = implementation_->graph;
    }
    const float selectedMaximum =
        maximumDistance < 0.0F ? graph->settings.maximumProjectionDistance : maximumDistance;
    float best = selectedMaximum * selectedMaximum;
    const surface_detail::SurfacePatch* selected{};
    Vec3 position{};
    for (const auto& patch : graph->patches) {
        if (!patch.enabled)
            continue;
        const Vec3 candidate = surface_detail::closestPointOnSurfaceTriangle(point, patch.triangle);
        const float squared = distanceSquared(point, candidate);
        if (squared <= best) {
            best = squared;
            selected = &patch;
            position = candidate;
        }
    }
    if (!selected)
        return std::nullopt;
    return SurfaceProjectionResult{selected->id, position, selected->normal, std::sqrt(best)};
}

std::vector<std::optional<SurfaceProjectionResult>>
SurfaceNavigationProvider::projectBatch(std::span<const Vec3> points, float maximumDistance) const {
    std::vector<std::optional<SurfaceProjectionResult>> result;
    result.reserve(points.size());
    for (const Vec3 point : points)
        result.push_back(project(point, maximumDistance));
    return result;
}

bool SurfaceNavigationProvider::setPatchEnabled(SurfacePatchId id, bool enabled) {
    if (!implementation_ || id == 0)
        return false;
    std::unique_lock lock(implementation_->mutex);
    const auto& patches = implementation_->graph->patches;
    const auto found =
        std::find_if(patches.begin(),
                     patches.end(),
                     [id](const surface_detail::SurfacePatch& patch) { return patch.id == id; });
    if (found == patches.end())
        return false;
    if (found->enabled == enabled)
        return true;

    auto next = std::make_shared<surface_detail::SurfaceGraph>(*implementation_->graph);
    const std::size_t index = static_cast<std::size_t>(std::distance(patches.begin(), found));
    next->patches[index].enabled = enabled;
    ++next->revision;
    implementation_->graph = std::move(next);
    return true;
}

std::size_t SurfaceNavigationProvider::setPatchesEnabled(const Aabb& area, bool enabled) {
    if (!implementation_ || !area.valid())
        return 0;
    std::unique_lock lock(implementation_->mutex);
    auto next = std::make_shared<surface_detail::SurfaceGraph>(*implementation_->graph);
    std::size_t changed{};
    for (auto& patch : next->patches) {
        if (patch.enabled != enabled && patch.triangle.bounds().intersects(area)) {
            patch.enabled = enabled;
            ++changed;
        }
    }
    if (changed > 0) {
        ++next->revision;
        implementation_->graph = std::move(next);
    }
    return changed;
}

std::optional<SurfacePatchInfo> SurfaceNavigationProvider::patch(SurfacePatchId id) const {
    if (!implementation_ || id == 0)
        return std::nullopt;
    std::shared_ptr<const surface_detail::SurfaceGraph> graph;
    {
        std::shared_lock lock(implementation_->mutex);
        graph = implementation_->graph;
    }
    const auto found =
        std::find_if(graph->patches.begin(),
                     graph->patches.end(),
                     [id](const surface_detail::SurfacePatch& patch) { return patch.id == id; });
    if (found == graph->patches.end())
        return std::nullopt;
    return SurfacePatchInfo{found->id,
                            found->triangle,
                            found->center,
                            found->normal,
                            found->neighbours.size(),
                            found->enabled};
}

std::vector<SurfacePatchInfo> SurfaceNavigationProvider::patches() const {
    std::vector<SurfacePatchInfo> result;
    if (!implementation_)
        return result;
    std::shared_ptr<const surface_detail::SurfaceGraph> graph;
    {
        std::shared_lock lock(implementation_->mutex);
        graph = implementation_->graph;
    }
    result.reserve(graph->patches.size());
    for (const surface_detail::SurfacePatch& patch : graph->patches) {
        result.push_back({patch.id,
                          patch.triangle,
                          patch.center,
                          patch.normal,
                          patch.neighbours.size(),
                          patch.enabled});
    }
    return result;
}

std::uint64_t SurfaceNavigationProvider::revision() const noexcept {
    if (!implementation_)
        return 0;
    std::shared_lock lock(implementation_->mutex);
    return implementation_->graph->revision;
}

} // namespace beyond_the_stars
