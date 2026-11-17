// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/planning/movement_graph.h>
#include "detail/source_preparation.h"
#include "path_preparation.h"

namespace rgn {
namespace {
using navigation_detail::require;
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
NavigationIssue rankingIssue(SearchStatus status) noexcept {
    switch (status) {
        case SearchStatus::found:
            return NavigationIssue::none;
        case SearchStatus::invalidSource:
            return NavigationIssue::invalidInput;
        case SearchStatus::stale:
            return NavigationIssue::stale;
        case SearchStatus::unsupported:
            return NavigationIssue::unsupported;
        case SearchStatus::workLimit:
            return NavigationIssue::workLimit;
        case SearchStatus::memoryLimit:
            return NavigationIssue::memoryLimit;
        case SearchStatus::allocationFailure:
            return NavigationIssue::allocationFailure;
        case SearchStatus::callbackFailure:
            return NavigationIssue::callbackFailure;
        default:
            return NavigationIssue::search;
    }
}
} // namespace

struct NavigationDestinationRanking::Data {
    Data(SearchLimits limits, WorkBudget& work, std::pmr::memory_resource& upstream)
        : memory(limits.maximumBytes, upstream), entries(&memory), work(work), upstream(upstream) {}
    QuotaResource memory;
    std::pmr::vector<DestinationRank> entries;
    NavigationBuilder planner;
    NavigationBuilder::PreparedSource prepared;
    SourceRevision graph, world;
    WorkBudget& work;
    std::pmr::memory_resource& upstream;
    bool busy{}, fault{};
};
NavigationDestinationRanking::NavigationDestinationRanking(std::unique_ptr<Data> data) noexcept
    : data_(std::move(data)) {}
NavigationDestinationRanking::NavigationDestinationRanking(
    NavigationDestinationRanking&&) noexcept = default;
NavigationDestinationRanking&
NavigationDestinationRanking::operator=(NavigationDestinationRanking&&) noexcept = default;
NavigationDestinationRanking::~NavigationDestinationRanking() = default;
std::span<const DestinationRank> NavigationDestinationRanking::entries() const noexcept {
    return data_ ? std::span<const DestinationRank>(data_->entries)
                 : std::span<const DestinationRank>{};
}
NavigationBuild NavigationDestinationRanking::open(std::uint64_t id, SourceRevision revision) {
    if (!data_ || !revision.identity || !revision.revision)
        return {{NavigationIssue::invalidInput}, {}};
    auto& data = *data_;
    if (data.busy) {
        data.fault = true;
        return {{NavigationIssue::invalidInput}, {}};
    }
    if (data.fault || !data.prepared.source)
        return {{NavigationIssue::invalidInput}, {}};
    data.busy = true;
    Leave leave{data.busy};
    // One selection, O(C) charged ID scan for C rows, O(1) additional storage.
    // Avoid a second retained index over the score-ordered result.
    for (const auto& entry : data.entries) {
        if (entry.eligibility != DestinationEligibility::reachable)
            break;
        if (!data.work.consume(1))
            return {{NavigationIssue::workLimit}, {}};
        if (entry.candidate.id != id)
            continue;
        const NavigationBuilder::RankedOpening opening{
            data.prepared, entry.candidate.state, data.graph, data.world};
        auto plan = data.planner.buildStatic(data.prepared.initialState,
                                             data.prepared.initialState,
                                             revision,
                                             data.work,
                                             data.upstream,
                                             {},
                                             nullptr,
                                             &opening);
        if (data.fault)
            return {{NavigationIssue::invalidInput}, {}};
        if (plan.plan)
            data.prepared = {};
        return plan;
    }
    return {{NavigationIssue::invalidInput}, {}};
}

NavigationDestinationBuild
NavigationBuilder::rankPrepared(MovementState initial,
                                std::span<const NavigationDestination> candidates,
                                SourceRevision revision,
                                WorkBudget& work,
                                std::pmr::memory_resource& upstream) const {
    if (busy_) {
        fault_ = true;
        return {{NavigationIssue::invalidInput}, {}};
    }
    busy_ = true;
    Leave leave{busy_};
    NavigationDestinationBuild result;
    result.report.search.revision = revision;
    const auto started = work.used();
    std::unique_ptr<NavigationDestinationRanking::Data> data;
    try {
        require(!fault_ && !candidates.empty() && revision.identity && revision.revision
                    && initial.position.finite() && initial.velocity.finite(),
                NavigationIssue::invalidInput);
        require(body_ && world_ && configuration_ && search_
                    && (ground_ || volume_ || composition_),
                source_ ? NavigationIssue::unsupported : NavigationIssue::invalidSettings);
        require((!ground_ || (ground_->mesh && ground_->sampler)) && (!volume_ || volume_->volume)
                    && (!configuration_->hasMovements() || !movementsSelected_)
                    && (!worldOwner_ || worldOwner_.use_count() > 0)
                    && (!meshOwner_ || meshOwner_.use_count() > 0)
                    && (!samplerOwner_ || samplerOwner_.use_count() > 0)
                    && (!volumeOwner_ || volumeOwner_.use_count() > 0)
                    && (!searchOwner_ || searchOwner_.use_count() > 0),
                NavigationIssue::invalidSettings);
        const auto& settings = configuration_->values();
        if (!search_->contains(settings.strategy))
            throw navigation_detail::Failure{{NavigationIssue::strategy,
                                              SearchSourceStatus::ready,
                                              SearchCreationStatus::unknownStrategy}};
        if (settings.routePreference)
            require(supportsMovementRoute(*settings.routePreference, *world_),
                    NavigationIssue::unsupported);
        navigation_detail::requireFollowingWorld(settings, *world_);
        result.report.world = world_->revision();
        data =
            std::make_unique<NavigationDestinationRanking::Data>(settings.search, work, upstream);
        const auto healthy = [&] {
            require(!fault_, NavigationIssue::invalidInput);
            require(!work.exhausted(), NavigationIssue::workLimit);
            require(!data->memory.exhausted(), NavigationIssue::memoryLimit);
            require(!data->memory.allocationFailed(), NavigationIssue::allocationFailure);
            require(world_->revision() == result.report.world, NavigationIssue::stale);
        };
        require(work.consume(candidates.size()), NavigationIssue::workLimit);
        {
            std::pmr::vector<DestinationCandidate> canonical(&data->memory);
            canonical.resize(candidates.size());
            const RankedEndpoints endpoints{candidates, canonical, data->memory};
            data->prepared = prepareSource(initial, initial, revision, work, upstream, &endpoints);
            result.report.sourceResidentBytes = data->prepared.residentBytes;
            result.report.sourcePeakBytes = data->prepared.peakBytes;
            result.report.sourceControlBytes = data->prepared.controlBytes;
            healthy();
            require(data->prepared.source && data->prepared.source->revision() == revision,
                    NavigationIssue::stale);
            data->entries.resize(candidates.size());
            // The graph is synchronous. A borrowed world keeps the regular
            // builder lifetime contract and acquires no fictitious owner.
            const auto world =
                worldOwner_ ? worldOwner_
                            : std::shared_ptr<MovementWorld>(std::shared_ptr<void>{}, world_);
            const MovementSearchGraph graph(
                data->prepared.source, world, settings.checks, revision, settings.routePreference);
            result.report.search = rankDestinations(graph,
                                                    revision,
                                                    data->prepared.initial,
                                                    canonical,
                                                    data->entries,
                                                    settings.search,
                                                    work,
                                                    data->memory);
            healthy();
            require(result.report.search.status == SearchStatus::found,
                    rankingIssue(result.report.search.status));
            require(graph.revision() == revision, NavigationIssue::stale);
        }
        if (data->entries.front().eligibility == DestinationEligibility::reachable) {
            data->planner.body_ = body_;
            data->planner.world_ = world_;
            data->planner.worldOwner_ = worldOwner_;
            data->planner.configuration_ = configuration_;
            data->planner.search_ = search_;
            data->planner.searchOwner_ = searchOwner_;
            data->graph = revision;
            data->world = result.report.world;
        } else {
            data->prepared = {};
        }
        result.report.peakRankingBytes = data->memory.peak();
        result.ranking = NavigationDestinationRanking(std::move(data));
    } catch (navigation_detail::Failure failure) {
        result.problem = failure.problem;
    } catch (const std::bad_alloc&) {
        result.problem.issue = data && data->memory.exhausted()
                                   ? NavigationIssue::memoryLimit
                                   : NavigationIssue::allocationFailure;
    } catch (...) {
        result.problem.issue = NavigationIssue::callbackFailure;
    }
    if (data)
        result.report.peakRankingBytes = data->memory.peak();
    result.report.work = work.used() - started;
    return result;
}
} // namespace rgn
