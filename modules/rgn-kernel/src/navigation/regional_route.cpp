// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/regional_route.h>
#include <algorithm>
#include <bit>
#include <limits>
#include <tuple>
#include <utility>

namespace rgn {
namespace {
using Status = SearchSourceStatus;

struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};

auto key(const RegionalRouteEdge& edge) noexcept {
    return std::tuple{edge.from.value, edge.target.value, edge.action.value};
}
bool valid(SourceRevision revision) noexcept {
    return revision.identity && revision.revision;
}
NavigationReport failed(NavigationProblem problem) noexcept {
    NavigationReport report{};
    report.phase = NavigationPhase::failed;
    report.problem = problem;
    return report;
}
NavigationProblem sourceProblem(Status status) noexcept {
    return {status == Status::stale ? NavigationIssue::stale : NavigationIssue::source, status};
}

class FilteringSink final : public SearchTransitionSink {
public:
    FilteringSink(SearchState from,
                  std::span<const RegionalRouteEdge> exclusions,
                  SearchTransitionSink& output,
                  WorkBudget& work) noexcept
        : from_(from), exclusions_(exclusions), output_(output), work_(work) {}

    bool offer(const SearchTransition& transition) override {
        if (stopped_)
            return false;
        // O(log F) work and O(1) scratch for F retained exclusions. Even an
        // excluded edge consumes work before lookup; a host cannot bypass the
        // cumulative grant by emitting only filtered transitions.
        if (!work_.consume(1 + std::bit_width(exclusions_.size()))) {
            stopped_ = true;
            return false;
        }
        const auto edge = key({from_, transition.target, transition.action});
        if (!std::ranges::binary_search(exclusions_, edge, {}, key))
            stopped_ = !output_.offer(transition);
        return !stopped_;
    }

private:
    SearchState from_;
    std::span<const RegionalRouteEdge> exclusions_;
    SearchTransitionSink& output_;
    WorkBudget& work_;
    bool stopped_{};
};
} // namespace

RegionalRouteRepair::RegionalRouteRepair(RegionalRouteTopology& topology,
                                         MovementWorld& world,
                                         MovementBody body,
                                         const NavigationConfiguration& configuration,
                                         SourceRevision queryRevision,
                                         std::span<RegionalRouteEdge> exclusionStorage,
                                         WorkBudget& work) noexcept
    : topology_(topology), world_(world), body_(body), topologyRevision_(topology.revision()),
      worldRevision_(world.revision()), revision_(queryRevision), configuration_(configuration),
      storage_(exclusionStorage), work_(work) {}

SourceRevision RegionalRouteRepair::revision() const noexcept {
    return valid(revision_) && valid(topologyRevision_) && valid(worldRevision_)
                   && valid(configuration_.provenance().effective)
                   && revision_.identity != topologyRevision_.identity
                   && topology_.revision() == topologyRevision_
                   && world_.revision() == worldRevision_
               ? revision_
               : SourceRevision{};
}

Status RegionalRouteRepair::status(const WorkContext& context) const noexcept {
    if (&context.work != &work_)
        return Status::invalid;
    if (work_.exhausted())
        return Status::workLimit;
    return valid(revision()) ? Status::ready : Status::stale;
}

std::span<const RegionalRouteEdge> RegionalRouteRepair::exclusions() const noexcept {
    return storage_.first(count_);
}

Status RegionalRouteRepair::exhaustionStatus() const noexcept {
    if (!valid(revision()))
        return Status::stale;
    const auto exhausted = topology_.exhaustionStatus();
    return valid(revision()) ? exhausted : Status::stale;
}

SearchEvaluation RegionalRouteRepair::evaluate(SearchState state, WorkContext& context) {
    if (const auto before = status(context); before != Status::ready)
        return {before, false, 0};
    const auto result = topology_.evaluate(state, context);
    const auto after = status(context);
    return after == Status::ready ? result : SearchEvaluation{after, false, 0};
}

Status
RegionalRouteRepair::expand(SearchState state, SearchTransitionSink& sink, WorkContext& context) {
    if (const auto before = status(context); before != Status::ready)
        return before;
    FilteringSink filtered(state, exclusions(), sink, work_);
    const auto result = topology_.expand(
        state, count_ ? static_cast<SearchTransitionSink&>(filtered) : sink, context);
    const auto after = status(context);
    return after == Status::ready ? result : after;
}

RegionalRouteAnchor RegionalRouteRepair::anchor(SearchState state, WorkContext& context) {
    if (const auto before = status(context); before != Status::ready)
        return {before, {}};
    auto result = topology_.anchor(state, context);
    const auto after = status(context);
    return after == Status::ready ? result : RegionalRouteAnchor{after, {}};
}

RegionalRouteLink RegionalRouteRepair::link(SearchState from,
                                            SearchState target,
                                            SearchAction action,
                                            WorkContext& context) {
    if (const auto before = status(context); before != Status::ready)
        return {before, {}};
    if (!work_.consume(std::bit_width(count_)))
        return {Status::workLimit, {}};
    if (std::ranges::binary_search(exclusions(), key({from, target, action}), {}, key))
        return {Status::invalid, {}};
    auto result = configuration_.hasMovements()
                      ? topology_.linkSelected(from, target, action, configuration_, context)
                      : topology_.link(from, target, action, context);
    const auto after = status(context);
    return after == Status::ready ? result : RegionalRouteLink{after, {}};
}

Status RegionalRouteRepair::exclude(const RegionalRouteRefinement& refinement) noexcept {
    if (&refinement.repair_ != this || !refinement.edge_ || !refinement.build_.plan)
        return Status::invalid;
    const auto current = revision();
    if (!valid(current) || current != refinement.revision_)
        return Status::stale;
    const auto report = refinement.build_.plan->report();
    if (report.phase != NavigationPhase::failed || report.problem.issue != NavigationIssue::search
        || report.search.status != SearchStatus::noPath)
        return Status::invalid;
    if (count_ == storage_.size())
        return Status::memoryLimit;
    if (revision_.revision == std::numeric_limits<std::uint64_t>::max())
        return Status::numericRange;
    // Fixed caller storage, no allocation. Charge the worst-case O(F) shift
    // and O(log F) lookup before mutating either the set or its revision.
    if (!work_.consume(1 + count_ + std::bit_width(count_)))
        return Status::workLimit;
    auto active = storage_.first(count_);
    const auto edge = *refinement.edge_;
    const auto position = std::ranges::lower_bound(active, key(edge), {}, key);
    if (position != active.end() && key(*position) == key(edge))
        return Status::invalid;
    std::move_backward(position, active.end(), storage_.begin() + count_ + 1);
    *position = edge;
    ++count_;
    ++revision_.revision;
    return Status::ready;
}

Status RegionalRouteRepair::refreshTopology(SourceRevision published) noexcept {
    if (!valid(revision_) || !valid(topologyRevision_) || !valid(worldRevision_)
        || !valid(configuration_.provenance().effective)
        || revision_.identity == topologyRevision_.identity)
        return Status::invalid;
    if (published.identity != topologyRevision_.identity
        || published.revision <= topologyRevision_.revision || topology_.revision() != published
        || world_.revision() != worldRevision_)
        return Status::stale;
    if (revision_.revision == std::numeric_limits<std::uint64_t>::max())
        return Status::numericRange;
    // O(1) bookkeeping and no allocation. Exclusions are caller-owned
    // trivial records; resetting the active count retires all old evidence.
    // The caller pays separately for the new query and physical refinement.
    if (!work_.consume(1))
        return Status::workLimit;
    topologyRevision_ = published;
    ++revision_.revision;
    count_ = 0;
    return Status::ready;
}

RegionalRouteRefinement::RegionalRouteRefinement(
    RegionalRouteRepair& repair,
    SourceRevision revision,
    std::optional<RegionalRouteEdge> edge,
    NavigationBuild build,
    std::uint64_t lookupWork,
    std::optional<SourceRevision> missingRegion) noexcept
    : repair_(repair), revision_(revision), edge_(edge), build_(std::move(build)),
      lookupWork_(lookupWork), missingRegion_(missingRegion) {}

std::size_t RegionalRouteRefinement::regionalResidentBytes() const noexcept {
    return build_.plan ? build_.plan->regionalResidentBytes() : 0;
}

std::optional<SourceRevision> RegionalRouteRefinement::missingRegion() const noexcept {
    if (missingRegion_ && repair_.revision() == revision_)
        return missingRegion_;
    return {};
}

NavigationReport RegionalRouteRefinement::report() const noexcept {
    if (!build_.plan)
        return failed(build_.problem.issue == NavigationIssue::none
                          ? NavigationProblem{NavigationIssue::invalidInput}
                          : build_.problem);
    return repair_.revision() == revision_ ? build_.plan->report()
                                           : failed(sourceProblem(Status::stale));
}

NavigationReport RegionalRouteRefinement::advance(std::uint64_t maximumExpansions) {
    if (report().phase == NavigationPhase::planning)
        build_.plan->advance(maximumExpansions);
    retireStale();
    return report();
}

NavigationFrameReport RegionalRouteRefinement::advanceFrame(NavigationFrameLimits limits) {
    NavigationFrameReport frame{NavigationFrameStop::settled, limits};
    if (report().phase == NavigationPhase::planning)
        frame = build_.plan->advanceFrame(limits);
    retireStale();
    if (!build_.plan) {
        frame.stop = NavigationFrameStop::settled;
        frame.validationPending = false;
    }
    return frame;
}

void RegionalRouteRefinement::retireStale() noexcept {
    if (build_.plan && repair_.revision() != revision_) {
        build_.plan.reset();
        build_.problem = sourceProblem(Status::stale);
    }
}

std::unique_ptr<NavigationPlan> RegionalRouteRefinement::takePlan() noexcept {
    return report().phase == NavigationPhase::ready ? std::move(build_.plan) : nullptr;
}

NavigationBuild NavigationBuilder::buildRegional(RegionalMovementProvider& provider,
                                                 const RegionalMovementRequest& request,
                                                 std::size_t maximumLoadBytes,
                                                 WorkBudget& work,
                                                 std::pmr::memory_resource& memory,
                                                 RegionalMovementStatistics& statistics,
                                                 const RegionalStopOrigin* departure) const {
    std::optional<SourceRevision> missingRegion;
    return buildRegional(
        provider, request, maximumLoadBytes, work, memory, statistics, departure, missingRegion);
}

NavigationBuild
NavigationBuilder::buildRegional(RegionalMovementProvider& provider,
                                 const RegionalMovementRequest& request,
                                 std::size_t maximumLoadBytes,
                                 WorkBudget& work,
                                 std::pmr::memory_resource& memory,
                                 RegionalMovementStatistics& statistics,
                                 const RegionalStopOrigin* departure,
                                 std::optional<SourceRevision>& missingRegion) const {
    statistics = {};
    missingRegion.reset();
    if (busy_) {
        fault_ = true;
        return {{NavigationIssue::invalidInput}, {}};
    }
    if (fault_ || !body_ || request.body.value != body_->value || !world_)
        return {{NavigationIssue::invalidInput}, {}};
    if (!configuration_ || !search_ || ground_ || volume_ || source_ || movementsSelected_)
        return {{NavigationIssue::invalidSettings}, {}};
    if (!validRoutingDomains(configuration_->values().routingDomains))
        return {{NavigationIssue::unsupported}, {}};
    if (!search_->contains(configuration_->values().strategy))
        return {{NavigationIssue::strategy, Status::ready, SearchCreationStatus::unknownStrategy},
                {}};
    const auto worldRevision = world_->revision();
    StoppedDeparture accepted{};
    if (departure) {
        const auto problem = checkRegionalStop(*departure, worldRevision, work, accepted);
        if (problem.issue != NavigationIssue::none)
            return {problem, {}};
    }
    auto loaded = [&] {
        busy_ = true;
        const Leave leave{busy_};
        return RegionalMovementWindow::build(provider,
                                             request,
                                             maximumLoadBytes,
                                             work,
                                             memory,
                                             configuration_->values().routingDomains,
                                             &*configuration_);
    }();
    statistics = loaded.statistics;
    statistics.residentBytes = 0;
    if (fault_)
        return {{NavigationIssue::invalidInput}, {}};
    if (world_->revision() != worldRevision)
        return {sourceProblem(Status::stale), {}};
    if (!loaded.window) {
        if (loaded.status == Status::missingData)
            missingRegion = loaded.missingRegion;
        return {sourceProblem(loaded.status), {}};
    }
    const auto endpoints = loaded.window->endpoints().request;
    auto built = buildStatic(endpoints.initial,
                             endpoints.terminal,
                             request.revision,
                             work,
                             memory,
                             std::move(loaded.window),
                             departure ? &accepted : nullptr);
    if (built.plan)
        statistics.residentBytes = loaded.statistics.residentBytes;
    return built;
}

RegionalRouteRefinement
NavigationBuilder::refineRegional(RegionalRouteRepair& repair,
                                  const SearchReport& search,
                                  std::span<const SearchPathStep> path,
                                  std::size_t index,
                                  RegionalMovementProvider& provider,
                                  SourceRevision windowRevision,
                                  RegionalRefinementLimits limits,
                                  std::pmr::memory_resource& memory,
                                  const RegionalStoppedDeparture* departure,
                                  std::pmr::memory_resource* windowMemory,
                                  RegionalMovementStatistics* windowStatistics) const {
    if (windowStatistics)
        *windowStatistics = {};
    std::uint64_t lookupWork{};
    const auto failure = [&](NavigationProblem problem,
                             std::optional<SourceRevision> missing = {}) {
        return RegionalRouteRefinement(
            repair, search.revision, {}, {problem, {}}, lookupWork, missing);
    };
    if (busy_) {
        fault_ = true;
        return failure({NavigationIssue::invalidInput});
    }
    if (fault_ || world_ != &repair.world_ || !body_ || body_->value != repair.body_.value)
        return failure({NavigationIssue::invalidInput});
    if (!configuration_ || !search_ || source_ || ground_ || volume_ || movementsSelected_)
        return failure({NavigationIssue::invalidSettings});
    if (configuration_->provenance().effective != repair.configuration_.provenance().effective
        || !configuration_->sharesMovementSelection(repair.configuration_))
        return failure({NavigationIssue::invalidSettings});
    if (!validRoutingDomains(configuration_->values().routingDomains))
        return failure({NavigationIssue::unsupported});
    if (!search_->contains(configuration_->values().strategy))
        return failure(
            {NavigationIssue::strategy, Status::ready, SearchCreationStatus::unknownStrategy});
    std::optional<StoppedDeparture> acceptedDeparture;
    if (departure) {
        if (index != 0 || path.empty() || path.front().state != departure->anchor
            || path.back().state != departure->destination)
            return failure({NavigationIssue::invalidInput});
        const RegionalStopOrigin origin{
            departure->previous, departure->observation, departure->connector};
        const auto problem = checkRegionalStop(
            origin, repair.worldRevision_, repair.work_, acceptedDeparture.emplace());
        if (problem.issue != NavigationIssue::none)
            return failure(problem);
    }

    std::optional<RegionalMovementWindow> window;
    {
        busy_ = true;
        const Leave leave{busy_};
        const auto beforeLookup = repair.work_.used();
        const auto step = resolveRegionalStep(repair,
                                              search,
                                              path,
                                              index,
                                              repair.body_,
                                              windowRevision,
                                              limits.maximumLookupBytes,
                                              repair.work_,
                                              memory);
        // Two O(1) counter reads and one retained scalar. Lookup stays part of
        // the same grant; stop checks and subsequent load/search are excluded.
        lookupWork = repair.work_.used() - beforeLookup;
        if (fault_)
            return failure({NavigationIssue::invalidInput});
        if (step.status != Status::ready)
            return failure(sourceProblem(step.status));
        auto loaded = RegionalMovementWindow::build(provider,
                                                    *step.request,
                                                    limits.maximumLoadBytes,
                                                    repair.work_,
                                                    windowMemory ? *windowMemory : memory,
                                                    configuration_->values().routingDomains,
                                                    &*configuration_);
        if (windowStatistics) {
            *windowStatistics = loaded.statistics;
            windowStatistics->residentBytes = 0;
        }
        if (fault_)
            return failure({NavigationIssue::invalidInput});
        if (repair.revision() != search.revision)
            return failure(sourceProblem(Status::stale));
        if (loaded.status != Status::ready)
            return failure(sourceProblem(loaded.status), loaded.missingRegion);
        window = std::move(loaded.window);
    }
    std::optional<RegionalRouteEdge> edge;
    if (path.size() > 1)
        edge = RegionalRouteEdge{path[index].state, path[index + 1].state, *path[index + 1].action};
    const auto endpoints = window->endpoints().request;
    auto build = buildStatic(endpoints.initial,
                             endpoints.terminal,
                             windowRevision,
                             repair.work_,
                             memory,
                             std::move(window),
                             acceptedDeparture ? &*acceptedDeparture : nullptr);
    if (repair.revision() != search.revision)
        return failure(sourceProblem(Status::stale));
    if (windowStatistics && build.plan)
        windowStatistics->residentBytes = build.plan->regionalResidentBytes();
    return RegionalRouteRefinement(repair, search.revision, edge, std::move(build), lookupWork);
}
} // namespace rgn
