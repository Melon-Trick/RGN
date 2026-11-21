// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/regional_movement.h>
#include <rgn/navigation/configuration.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/joined_movement.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <array>

namespace rgn {
namespace {
using Status = SearchSourceStatus;

struct Failure {
    Status status;
};
void require(bool condition, Status status) {
    if (!condition)
        throw Failure{status};
}
bool valid(SourceRevision revision) noexcept {
    return revision.identity && revision.revision;
}
Status quotaStatus(const WorkBudget& work, const QuotaResource& memory) noexcept {
    if (work.exhausted())
        return Status::workLimit;
    if (memory.exhausted())
        return Status::memoryLimit;
    return memory.allocationFailed() ? Status::allocationFailure : Status::ready;
}
MovementSourceView view(const LoadedMovementRegion& region) noexcept {
    return {*region.source,
            region.translation,
            region.rotation,
            region.maximumRoundTripError,
            region.maximumVelocityRoundTripError};
}
SearchState composed(MovementSourceSlot slot, SearchState local) {
    const auto id = JoinedMovementSource::stateId(slot, local);
    require(bool(id), Status::numericRange);
    return *id;
}
}

SearchSourceStatus checkRegionalMovementDuration(const CatalogueMovement& entry,
                                                 double duration,
                                                 WorkBudget& work) noexcept {
    const auto durations = entry.choice().durations;
    // O(D) charged comparisons for this entry's D durations; O(1) scratch.
    if (!work.consume(durations.size()))
        return Status::workLimit;
    return std::ranges::find(durations, duration) == durations.end() ? Status::unsupported
                                                                     : Status::ready;
}

SearchSourceStatus checkRegionalMovementSelection(const NavigationConfiguration& configuration,
                                                  const MovementModel& model,
                                                  double duration,
                                                  WorkBudget& work) noexcept {
    if (!configuration.hasMovements())
        return Status::ready;
    // M selected entries and D durations of matching entries: O(M + D)
    // charged comparisons and O(1) scratch, excluding model revision callbacks.
    for (const auto& movement : configuration.movements()) {
        if (!work.consume(1))
            return Status::workLimit;
        const auto choice = movement.entry->choice();
        if (choice.model.get() != &model)
            continue;
        if (model.revision() != movement.entry->modelRevision())
            return Status::stale;
        const auto status = checkRegionalMovementDuration(*movement.entry, duration, work);
        if (status != Status::unsupported)
            return status;
    }
    return Status::unsupported;
}

struct RegionalMovementWindow::Storage {
    Storage(std::size_t bytes, std::pmr::memory_resource& upstream) : memory(bytes, upstream) {}

    // Destroy the join before the link/model and region leases, and all
    // allocator-backed payload before its quota resource.
    QuotaResource memory;
    std::optional<NavigationConfiguration> selection;
    std::array<std::shared_ptr<MovementSource>, 2> leases;
    std::array<MovementSourceLink, 1> link{};
    std::optional<JoinedMovementSource> joined;
    RegionalMovementEndpoints endpoints{};
    SourceRevision revision{};
    NavigationRoutingDomains routingDomains{NavigationRoutingDomains::groundAndVolume};
    std::array<std::optional<NavigationSourceDomain>, 2> domains;
    std::optional<GroundCorridorSurface> surface;
};

RegionalMovementWindow::RegionalMovementWindow(std::unique_ptr<Storage> storage) noexcept
    : storage_(std::move(storage)) {}
RegionalMovementWindow::~RegionalMovementWindow() = default;
RegionalMovementWindow::RegionalMovementWindow(RegionalMovementWindow&&) noexcept = default;
RegionalMovementWindow&
RegionalMovementWindow::operator=(RegionalMovementWindow&&) noexcept = default;

MovementSource& RegionalMovementWindow::source() noexcept {
    return *storage_->joined;
}
const RegionalMovementEndpoints& RegionalMovementWindow::endpoints() const noexcept {
    return storage_->endpoints;
}
SourceRevision RegionalMovementWindow::revision() const noexcept {
    return storage_ ? storage_->revision : SourceRevision{};
}
bool RegionalMovementWindow::current() const noexcept {
    return storage_ && storage_->joined->revision() == storage_->revision;
}
std::optional<GroundCorridorSurface> RegionalMovementWindow::corridorSurface() const noexcept {
    return storage_ ? storage_->surface : std::nullopt;
}
std::size_t RegionalMovementWindow::residentBytes() const noexcept {
    return storage_ ? storage_->memory.resident() : 0;
}

NavigationRoutingDomains RegionalMovementWindow::routingDomains() const noexcept {
    return storage_ ? storage_->routingDomains : NavigationRoutingDomains::groundAndVolume;
}

bool RegionalMovementWindow::usesMovementSelection(
    const NavigationConfiguration& value) const noexcept {
    return storage_
           && (storage_->selection ? storage_->selection->sharesMovementSelection(value)
                                   : !value.hasMovements());
}

bool RegionalMovementWindow::sharesMovementSelection(
    const RegionalMovementWindow& other) const noexcept {
    return storage_ && other.storage_
           && (other.storage_->selection ? usesMovementSelection(*other.storage_->selection)
                                         : !storage_->selection);
}

bool RegionalMovementWindow::bindRoutingDomains(NavigationRoutingDomains policy) noexcept {
    if (!storage_ || !validRoutingDomains(policy)
        || !allowsRoutingDomains(storage_->routingDomains, policy)
        || !allowsRegionalDomain(policy, storage_->domains[0])
        || !allowsRegionalDomain(policy, storage_->domains[1]))
        return false;
    storage_->routingDomains = policy;
    return true;
}

RegionalMovementBuild RegionalMovementWindow::build(RegionalMovementProvider& provider,
                                                    const RegionalMovementRequest& request,
                                                    std::size_t maximumLoadBytes,
                                                    WorkBudget& work,
                                                    std::pmr::memory_resource& upstream,
                                                    NavigationRoutingDomains routingDomains,
                                                    const NavigationConfiguration* selection) {
    RegionalMovementBuild result{Status::invalid, {}, {}};
    const auto before = work.used();
    std::unique_ptr<Storage> storage;
    try {
        const auto first = request.initial.region, second = request.terminal.region;
        const bool local = first.identity == second.identity;
        require(valid(first) && valid(second) && valid(request.revision)
                    && validRoutingDomains(routingDomains)
                    && (!local || (first == second && !request.port)),
                Status::invalid);
        require(work.consume(1), Status::workLimit);
        const bool selected = selection && selection->hasMovements();
        if (request.port && request.port->expectedModel) {
            require(selected && bool(request.port->model), Status::unsupported);
            require(request.port->model->revision() == *request.port->expectedModel, Status::stale);
        }
        if (selected && request.port) {
            require(bool(request.port->model), Status::invalid);
            const auto permission = checkRegionalMovementSelection(
                *selection, *request.port->model, request.port->duration, work);
            require(permission == Status::ready, permission);
        }
        const auto initial = composed(MovementSourceSlot::first, request.initial.local);
        const auto terminal = composed(
            local ? MovementSourceSlot::first : MovementSourceSlot::second, request.terminal.local);
        storage = std::make_unique<Storage>(maximumLoadBytes, upstream);
        const auto healthy = [&] {
            const auto status = quotaStatus(work, storage->memory);
            require(status == Status::ready, status);
        };
        std::span<const MovementSourceLink> links;
        if (request.port) {
            storage->link[0] = {composed(MovementSourceSlot::first, request.port->departure),
                                composed(MovementSourceSlot::second, request.port->arrival),
                                request.port->model,
                                request.port->duration};
            links = storage->link;
        }
        const auto load = [&](SourceRevision region) {
            require(work.consume(1), Status::workLimit);
            auto loaded = selected
                              ? provider.loadSelected(region, *selection, work, storage->memory)
                              : provider.load(region, work, storage->memory);
            healthy();
            if (loaded.status == Status::missingData)
                result.missingRegion = region;
            require(loaded.status == Status::ready, loaded.status);
            require(loaded.region && loaded.region->source, Status::invalid);
            require(loaded.region->source->revision() == region, Status::stale);
            // Fixed-size region capability check before composing the source
            // or loading another region. Provider work is accounted separately.
            require(allowsRegionalDomain(routingDomains, loaded.region->domain),
                    Status::unsupported);
            return std::move(*loaded.region);
        };
        auto left = load(first);
        auto secondRegion = local ? std::nullopt : std::optional{load(second)};
        if (local && left.translation == Vec3{} && left.rotation.rotate({1, 0, 0}) == Vec3{1, 0, 0}
            && left.rotation.rotate({0, 1, 0}) == Vec3{0, 1, 0}
            && left.rotation.rotate({0, 0, 1}) == Vec3{0, 0, 1}) {
            if (const auto* ground = dynamic_cast<const GroundMovementSource*>(left.source.get()))
                storage->surface = ground->corridorSurface();
        }
        const auto& right = secondRegion ? *secondRegion : left;
        storage->routingDomains = routingDomains;
        storage->domains = {left.domain, right.domain};
        if (selected)
            storage->selection = *selection;
        require(left.source->revision() == first && right.source->revision() == second,
                Status::stale);
        std::pmr::monotonic_buffer_resource scratch(&storage->memory);
        WorkContext context{work, scratch};
        auto joined =
            local ? JoinedMovementSource::build(view(left), request.body, request.revision, context)
                  : JoinedMovementSource::build(
                        view(left), view(right), links, request.body, request.revision, context);
        require(joined.status == Status::ready, joined.status);
        require(bool(joined.source), Status::invalid);
        // The join owns its transformed views. Retain only the source
        // leases, with O(1) moves and no second copy of the frame or bounds.
        storage->leases[0] = std::move(left.source);
        if (secondRegion)
            storage->leases[1] = std::move(secondRegion->source);
        storage->joined.emplace(std::move(*joined.source));
        const auto state = [&](SearchState id, const Aabb& bounds) {
            auto node = storage->joined->state(id, context);
            scratch.release();
            healthy();
            require(node.status == Status::ready, node.status);
            require(node.state && bounds.classify(node.state->position) == PointRelation::inside,
                    Status::invalid);
            return *node.state;
        };
        // One or two acquisitions and up to four anchor lookups. Window
        // metadata costs O(1) work/storage, excluding the cooperative provider,
        // child state lookups and allocation. It never enumerates local states.
        storage->endpoints = {
            initial,
            terminal,
            {state(initial, left.bounds), state(terminal, right.bounds), request.body},
            request.initial,
            request.terminal};
        if (request.port) {
            (void)state(links.front().from, left.bounds);
            (void)state(links.front().target, right.bounds);
        }
        require(storage->joined->revision() == request.revision, Status::stale);
        storage->revision = request.revision;
        result.status = Status::ready;
    } catch (Failure failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status = Status::allocationFailure;
    } catch (...) {
        result.status = Status::callbackFailure;
    }
    if (storage) {
        if (const auto status = quotaStatus(work, storage->memory); status != Status::ready)
            result.status = status;
        result.statistics.peakBytes = storage->memory.peak();
        if (result.status == Status::ready) {
            result.statistics.residentBytes = storage->memory.resident();
            result.statistics.controlBytes = sizeof(Storage);
            result.window = RegionalMovementWindow(std::move(storage));
        }
    }
    result.statistics.work = work.used() - before;
    return result;
}
} // namespace rgn
