// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/regional_route.h>
#include <rgn/navigation/configuration.h>
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <utility>

namespace rgn {
namespace {
using Status = SearchSourceStatus;

bool valid(SourceRevision revision) noexcept {
    return revision.identity && revision.revision;
}
} // namespace

RegionalRouteStep resolveRegionalStep(RegionalRouteTopology& topology,
                                      const SearchReport& search,
                                      std::span<const SearchPathStep> path,
                                      std::size_t index,
                                      MovementBody body,
                                      SourceRevision windowRevision,
                                      std::size_t maximumScratchBytes,
                                      WorkBudget& work,
                                      std::pmr::memory_resource& upstream,
                                      const NavigationConfiguration* configuration) {
    if (search.status != SearchStatus::found || !valid(search.revision) || !valid(windowRevision)
        || path.empty() || path.size() != search.pathSize || path.front().action
        || index >= (path.size() == 1 ? 1 : path.size() - 1))
        return {Status::invalid, {}};
    const bool singleton = path.size() == 1;
    const auto from = path[index].state;
    const auto& target = path[singleton ? index : index + 1];
    if (!singleton && !target.action)
        return {Status::invalid, {}};

    QuotaResource quota(maximumScratchBytes, upstream);
    std::pmr::monotonic_buffer_resource scratch(&quota);
    WorkContext context{work, scratch};
    const auto health = [&] {
        if (work.exhausted())
            return Status::workLimit;
        if (quota.exhausted())
            return Status::memoryLimit;
        if (quota.allocationFailed())
            return Status::allocationFailure;
        return topology.revision() == search.revision ? Status::ready : Status::stale;
    };
    const auto lookupAnchor = [&](SearchState id) -> RegionalRouteAnchor {
        if (!work.consume(1))
            return {Status::workLimit, {}};
        auto found = topology.anchor(id, context);
        if (const auto status = health(); status != Status::ready)
            return {status, {}};
        if (found.status == Status::ready && (!found.anchor || !valid(found.anchor->region)))
            return {Status::invalid, {}};
        return found;
    };

    try {
        if (const auto status = health(); status != Status::ready)
            return {status, {}};
        // O(1) work and metadata, excluding the host callbacks and allocator.
        // Resolve only the selected step. There is no scan or copy of the path.
        const auto initial = lookupAnchor(from);
        if (initial.status != Status::ready)
            return {initial.status, {}};
        if (singleton)
            return {Status::ready,
                    RegionalMovementRequest{
                        *initial.anchor, *initial.anchor, {}, body, windowRevision}};
        const auto terminal = lookupAnchor(target.state);
        if (terminal.status != Status::ready)
            return {terminal.status, {}};
        if (!work.consume(1))
            return {Status::workLimit, {}};
        auto found =
            configuration && configuration->hasMovements()
                ? topology.linkSelected(from, target.state, *target.action, *configuration, context)
                : topology.link(from, target.state, *target.action, context);
        if (const auto status = health(); status != Status::ready)
            return {status, {}};
        if (found.status != Status::ready)
            return {found.status, {}};

        const bool local = initial.anchor->region.identity == terminal.anchor->region.identity;
        if (local ? (initial.anchor->region != terminal.anchor->region || found.port)
                  : (!found.port || (!found.port->model && !found.port->expectedModel)
                     || (found.port->expectedModel && !valid(*found.port->expectedModel))
                     || !std::isfinite(found.port->duration) || found.port->duration <= 0))
            return {Status::invalid, {}};
        return {
            Status::ready,
            RegionalMovementRequest{
                *initial.anchor, *terminal.anchor, std::move(found.port), body, windowRevision}};
    } catch (const std::bad_alloc&) {
        const auto status = health();
        return {status == Status::ready ? Status::allocationFailure : status, {}};
    } catch (...) {
        const auto status = health();
        return {status == Status::ready ? Status::callbackFailure : status, {}};
    }
}
} // namespace rgn
