// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/volume_movement.h>
#include "detail/volume_shortcut.h"
#include <rgn/planning/volume_search.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace rgn {
namespace {
using Status = SearchSourceStatus;
struct Failure {
    Status status;
};
void require(bool value, Status status) {
    if (!value)
        throw Failure{status};
}
struct Choice {
    std::shared_ptr<const MovementModel> model;
    SourceRevision revision;
    double distance, duration;
};
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
class Source final : public MovementSource, public MovementShortcutSource {
public:
    Source(const Volume& volume,
           MovementState initial,
           MovementState terminal,
           MovementBody body,
           VolumeMovementLimits limits,
           SourceRevision revision,
           std::pmr::memory_resource& upstream)
        : initial(initial), terminal(terminal), body(body), limits(limits), identity(revision),
          memory(limits.maximumRetainedBytes, upstream), variants(&memory), choices(&memory),
          ports(&memory), positions(&memory), geometry(std::in_place,
                                                       volume,
                                                       initial.position,
                                                       terminal.position,
                                                       limits.maximumScratchBytes,
                                                       revision),
          volume_(volume) {}
    SourceRevision revision() const noexcept override {
        return fault == Status::ready && geometry->revision() == identity
                   ? identity
                   : SourceRevision{identity.identity, identity.revision ^ 1};
    }
    Status exhaustionStatus() const noexcept override {
        if (busy) {
            fault = Status::invalid;
            return fault;
        }
        busy = true;
        Leave leave{busy};
        if (fault != Status::ready)
            return fault;
        const auto status = geometry->exhaustionStatus();
        if (geometry->revision() != identity)
            return Status::stale;
        return fault == Status::ready ? status : fault;
    }
    void healthy(WorkContext& context) const {
        require(!context.work.exhausted(), Status::workLimit);
        require(fault == Status::ready, fault);
        require(geometry->revision() == identity, Status::stale);
    }
    template <class F>
    Status run(WorkContext& context, F&& callback) {
        if (busy) {
            fault = Status::invalid;
            return fault;
        }
        busy = true;
        Leave leave{busy};
        QuotaResource scratch(limits.maximumScratchBytes, context.memory);
        WorkContext local{context.work, scratch};
        auto status = Status::ready;
        try {
            healthy(local);
            callback(local);
            healthy(local);
        } catch (Failure failure) {
            status = failure.status;
        } catch (const std::bad_alloc&) {
            status = Status::allocationFailure;
        } catch (...) {
            status = Status::callbackFailure;
        }
        if (context.work.exhausted())
            status = Status::workLimit;
        else if (scratch.exhausted())
            status = Status::memoryLimit;
        else if (scratch.allocationFailed())
            status = Status::allocationFailure;
        else if (fault != Status::ready)
            status = fault;
        else if (geometry->revision() != identity)
            status = Status::stale;
        if (status == Status::stale)
            fault = status;
        return status;
    }
    std::uint64_t anchorCount() const noexcept {
        return multiplePorts ? ports.size() : 2;
    }
    MovementState resolve(SearchState id, WorkContext& context) {
        require(context.work.consume(1), Status::workLimit);
        require(!shortcutActions_ || shortcutActions_->represents(id), Status::invalid);
        SearchState geometric = id;
        const auto count = anchorCount();
        std::size_t variant{};
        if (id.value >= count) {
            const auto cell = (id.value - count) / variants.size();
            variant = static_cast<std::size_t>((id.value - count) % variants.size());
            require(cell <= std::numeric_limits<std::uint32_t>::max(), Status::invalid);
            geometric = {cell + count};
        }
        const auto point = geometry->position(geometric, context);
        healthy(context);
        require(point.status == Status::ready, point.status);
        require(bool(point.position), Status::invalid);
        if (multiplePorts && id.value < count)
            return ports[static_cast<std::size_t>(id.value)];
        if (!multiplePorts) {
            if (id.value == 0)
                return initial;
            if (id.value == 1)
                return terminal;
        }
        return {*point.position, variants[variant].velocity, {}, variants[variant].hostState};
    }
    MovementNodeResult state(SearchState id, WorkContext& context) override {
        std::optional<MovementState> result;
        const auto status = run(context, [&](WorkContext& local) { result = resolve(id, local); });
        return {status, status == Status::ready ? result : std::nullopt};
    }
    SearchPresence presence(SearchState id, WorkContext& context) override {
        bool present{};
        const auto status = run(context, [&](WorkContext& local) {
            SearchState geometric = id;
            const auto count = anchorCount();
            if (id.value >= count) {
                const auto cell = (id.value - count) / variants.size();
                if (cell > std::numeric_limits<std::uint32_t>::max())
                    return;
                geometric = {cell + count};
            }
            const auto result = geometry->presence(geometric, local);
            healthy(local);
            require(result.status == Status::ready, result.status);
            present = result.present;
        });
        return {status, status == Status::ready && present};
    }
    std::pmr::vector<SearchState>
    neighbors(SearchState from, WorkContext& context, bool incoming = false) {
        std::pmr::vector<SearchState> targets(&context.memory);
        struct Collect final : SearchTransitionSink, SearchArcSink {
            WorkContext& context;
            std::pmr::vector<SearchState>& targets;
            bool incoming, multiplePorts;
            Status status{Status::ready};
            Collect(WorkContext& context,
                    std::pmr::vector<SearchState>& targets,
                    bool incoming,
                    bool multiplePorts)
                : context(context), targets(targets), incoming(incoming),
                  multiplePorts(multiplePorts) {}
            bool append(SearchState state) {
                if (status != Status::ready)
                    return false;
                if (!context.work.consume(1)) {
                    status = Status::workLimit;
                    return false;
                }
                if (!multiplePorts && state.value == (incoming ? 1 : 0)) {
                    status = Status::invalid;
                    return false;
                }
                targets.push_back(state);
                return true;
            }
            bool offer(const SearchTransition& edge) override {
                return append(edge.target);
            }
            bool offer(const SearchArc& edge) override {
                return append(edge.from);
            }
        } collected{context, targets, incoming, multiplePorts};
        const auto count = anchorCount();
        const SearchState geometric =
            from.value < count ? from : SearchState{(from.value - count) / variants.size() + count};
        const auto status = incoming ? geometry->incoming(geometric, collected, context)
                                     : geometry->connections(geometric, collected, context);
        healthy(context);
        require(collected.status == Status::ready, collected.status);
        require(status == Status::ready, status);
        // K geometric neighbors only: O(K log K) order, O(K) bounded scratch;
        // action identities never depend on provider visitation order. Sorting
        // costs are cooperatively charged O(K log K), not an implicit grant.
        std::sort(targets.begin(), targets.end(), [&](SearchState a, SearchState b) {
            require(context.work.consume(1), Status::workLimit);
            return a.value < b.value;
        });
        for (std::size_t i = 1; i < targets.size(); ++i) {
            require(context.work.consume(1), Status::workLimit);
            require(targets[i] != targets[i - 1], Status::invalid);
        }
        return targets;
    }
    template <class F>
    void enumerate(SearchState from, WorkContext& context, F&& output) {
        const auto first = resolve(from, context);
        if ((!multiplePorts && from.value == 1) || choices.empty())
            return;
        const auto targets = neighbors(from, context);
        std::uint64_t ordinal{};
        // K geometric neighbors, V variants, C choices, depth D: O(K*V*(D+C))
        // for cell resolution/proposals, plus face traversal and O(K log K)
        // sorting; O(K+D) scratch. Retained
        // O(A+V+C) config ONLY (A anchors), no per-cell state or edge cache.
        // Multi-port discovery adds O(log A + Q) for Q same-leaf anchors.
        // Physics, sink and allocator costs excluded; every option has a
        // cumulative work credit.
        for (const auto geometric : targets) {
            const auto anchors = anchorCount();
            const auto count = geometric.value < anchors ? 1 : variants.size();
            for (std::size_t variant = 0; variant < count; ++variant) {
                const SearchState target =
                    geometric.value < anchors
                        ? geometric
                        : SearchState{anchors + (geometric.value - anchors) * variants.size()
                                      + variant};
                const auto last = resolve(target, context);
                const auto distance = (last.position - first.position).length();
                require(std::isfinite(distance), Status::numericRange);
                for (const auto& choice : choices) {
                    require(context.work.consume(1), Status::workLimit);
                    require(choice.model->revision() == choice.revision, Status::stale);
                    if (distance > choice.distance)
                        continue;
                    require(ordinal < limits.maximumProposalsPerState, Status::stateLimit);
                    const auto slot = ordinal++;
                    const SearchAction action{from.value * limits.maximumProposalsPerState + slot};
                    output(MovementTransition{
                        from, target, action, choice.model, {first, last, body, choice.duration}});
                    healthy(context);
                    require(choice.model->revision() == choice.revision, Status::stale);
                }
            }
        }
    }
    Status expand(SearchState from, MovementTransitionSink& sink, WorkContext& context) override {
        return run(context, [&](WorkContext& local) {
            enumerate(from, local, [&](const MovementTransition& proposal) {
                const auto accepted = sink.offer(proposal);
                healthy(local);
                require(accepted, Status::invalid);
            });
        });
    }
    void initializeShortcuts(std::uint64_t maximumCells) noexcept {
        const auto* bound = dynamic_cast<const VolumeCellIdBound*>(&volume_);
        if (!bound)
            return;
        const auto cells = bound->cellIdLimit();
        if (cells && cells <= maximumCells)
            shortcutActions_ =
                movement_detail::VolumeShortcutActions::fit(anchorCount() + cells * variants.size(),
                                                            choices.size(),
                                                            limits.maximumProposalsPerState);
    }
    bool supportsShortcuts() const noexcept override {
        return bool(shortcutActions_);
    }

    Status shortcuts(SearchState from,
                     SearchState target,
                     MovementTransitionSink& sink,
                     WorkContext& context) override {
        return run(context, [&](WorkContext& local) {
            require(bool(shortcutActions_), Status::unsupported);
            require(shortcutActions_->represents(from, target), Status::invalid);
            if (from == target || (!multiplePorts && (from.value == 1 || target.value == 0)))
                return;
            const auto first = resolve(from, local);
            const auto last = resolve(target, local);
            if (!shortcutVisible(first, last, local))
                return;
            const auto distance = (last.position - first.position).length();
            require(std::isfinite(distance), Status::numericRange);
            for (std::size_t index = 0; index < choices.size(); ++index) {
                const movement_detail::VolumeShortcut link{from, target, index};
                if (const auto proposal = makeShortcut(link, first, last, distance, local)) {
                    require(sink.offer(*proposal), Status::invalid);
                    healthy(local);
                    require(choices[index].model->revision() == choices[index].revision,
                            Status::stale);
                }
            }
        });
    }
    Status
    incoming(SearchState target, MovementTransitionSink& sink, WorkContext& context) override {
        return run(context, [&](WorkContext& local) {
            static_cast<void>(resolve(target, local));
            if (!multiplePorts && target.value == 0)
                return;
            const auto predecessors = neighbors(target, local, true);
            // P predecessor leaves/anchors, V variants, G the original outgoing
            // generation O(K*V*(D+C)) plus sorting/faces, I actual emitted rows:
            // sum over P of O(G+I), removing a V factor from GENERATION only.
            // A cell's departure variants have identical position/neighbors,
            // distance filters and target/choice order. Thus the slot is
            // invariant; only departure ID/velocity/hostState change. Anchors
            // retain their exact single request. No physical result is reused.
            // Same O(P+K+D) scratch/retained config, O(1) local row copy, no
            // inverse matrix/cache. Physics/sink/allocator costs are additional.
            for (const auto geometric : predecessors) {
                const auto anchors = anchorCount();
                const auto count = geometric.value < anchors ? 1 : variants.size();
                const SearchState first =
                    geometric.value < anchors
                        ? geometric
                        : SearchState{anchors + (geometric.value - anchors) * variants.size()};
                enumerate(first, local, [&](const MovementTransition& proposal) {
                    if (proposal.target != target)
                        return;
                    const auto revision = proposal.model->revision();
                    const auto emit = [&](const MovementTransition& row) {
                        const auto accepted = sink.offer(row);
                        healthy(local);
                        require(accepted, Status::invalid);
                        require(row.model->revision() == revision, Status::stale);
                    };
                    emit(proposal);
                    const auto slot =
                        proposal.action.value - first.value * limits.maximumProposalsPerState;
                    for (std::size_t variant = 1; variant < count; ++variant) {
                        require(local.work.consume(1), Status::workLimit);
                        auto row = proposal;
                        row.from = {first.value + variant};
                        row.action = {row.from.value * limits.maximumProposalsPerState + slot};
                        row.request.initial.velocity = variants[variant].velocity;
                        row.request.initial.hostState = variants[variant].hostState;
                        emit(row);
                    }
                });
            }
        });
    }
    MovementLookup describe(SearchAction action, WorkContext& context) override {
        std::optional<MovementTransition> result;
        const auto status = run(context, [&](WorkContext& local) {
            if (shortcutActions_ && shortcutActions_->contains(action)) {
                const auto link = shortcutActions_->decode(action);
                require(link && link->from != link->target, Status::invalid);
                require(multiplePorts || (link->from.value != 1 && link->target.value != 0),
                        Status::invalid);
                const auto first = resolve(link->from, local);
                const auto last = resolve(link->target, local);
                require(shortcutVisible(first, last, local), Status::invalid);
                const auto distance = (last.position - first.position).length();
                require(std::isfinite(distance), Status::numericRange);
                result = makeShortcut(*link, first, last, distance, local);
                require(bool(result), Status::invalid);
                return;
            }
            const SearchState from{action.value / limits.maximumProposalsPerState};
            enumerate(from, local, [&](const MovementTransition& proposal) {
                if (proposal.action == action)
                    result = proposal;
            });
            require(bool(result), Status::invalid);
        });
        return {status, status == Status::ready ? result : std::nullopt};
    }
    VolumeMovementStatistics statistics(std::uint64_t work) const {
        return {work,
                variants.size(),
                choices.size(),
                memory.resident(),
                memory.peak(),
                sizeof(Source)};
    }
    MovementState initial, terminal;
    MovementBody body;
    VolumeMovementLimits limits;
    SourceRevision identity;
    QuotaResource memory;
    std::pmr::vector<VolumeMovementVariant> variants;
    std::pmr::vector<Choice> choices;
    std::pmr::vector<MovementState> ports;
    std::pmr::vector<Vec3> positions;
    std::optional<VolumeSearchSpace> geometry;
    bool multiplePorts{};
    mutable bool busy{};
    mutable Status fault{Status::ready};

private:
    const Volume& volume_;
    bool
    shortcutVisible(const MovementState& first, const MovementState& last, WorkContext& context) {
        const auto visibility = movement_detail::volumeVisibility(
            volume_, first.position, last.position, limits.maximumScratchBytes, context);
        require(visibility.status == Status::ready, visibility.status);
        return visibility.visible;
    }
    std::optional<MovementTransition> makeShortcut(const movement_detail::VolumeShortcut& link,
                                                   const MovementState& first,
                                                   const MovementState& last,
                                                   double distance,
                                                   WorkContext& context) {
        require(context.work.consume(1), Status::workLimit);
        const auto& choice = choices[link.choice];
        require(choice.model->revision() == choice.revision, Status::stale);
        if (distance > choice.distance)
            return {};
        return MovementTransition{link.from,
                                  link.target,
                                  shortcutActions_->encode(link.from, link.target, link.choice),
                                  choice.model,
                                  {first, last, body, choice.duration}};
    }
    std::optional<movement_detail::VolumeShortcutActions> shortcutActions_;
};
VolumeMovementBuild buildSource(const Volume& volume,
                                MovementState initial,
                                MovementState terminal,
                                std::span<const VolumeMovementVariant> variants,
                                std::span<const MovementChoice> choices,
                                MovementBody body,
                                VolumeMovementLimits limits,
                                SourceRevision revision,
                                WorkBudget& work,
                                std::pmr::memory_resource& upstream,
                                std::optional<std::span<const MovementState>> anchors,
                                SearchState initialId,
                                SearchState terminalId) {
    VolumeMovementBuild result{Status::invalid, {}, initialId, terminalId, {}};
    const auto before = work.used();
    std::unique_ptr<Source> source;
    try {
        require(!variants.empty() && limits.maximumProposalsPerState > 0, Status::invalid);
        require(initial.position.finite() && initial.velocity.finite() && terminal.position.finite()
                    && terminal.velocity.finite() && !initial.support && !terminal.support,
                Status::invalid);
        source =
            std::make_unique<Source>(volume, initial, terminal, body, limits, revision, upstream);
        if (anchors) {
            require(!anchors->empty() && initialId.value < anchors->size()
                        && terminalId.value < anchors->size(),
                    Status::invalid);
            constexpr auto bytesPerAnchor = sizeof(MovementState) + sizeof(Vec3);
            require(anchors->size() <= limits.maximumRetainedBytes / bytesPerAnchor,
                    Status::memoryLimit);
            source->ports.reserve(anchors->size());
            source->positions.reserve(anchors->size());
            for (const auto& anchor : *anchors) {
                require(work.consume(1), Status::workLimit);
                require(anchor.position.finite() && anchor.velocity.finite() && !anchor.support,
                        Status::invalid);
                source->ports.push_back(anchor);
                source->positions.push_back(anchor.position);
            }
            source->multiplePorts = true;
            source->geometry.emplace(volume,
                                     VolumeSearchPorts{source->positions, terminalId},
                                     limits.maximumScratchBytes,
                                     revision);
            QuotaResource scratch(limits.maximumScratchBytes, upstream);
            WorkContext indexing{work, scratch};
            const auto status = source->geometry->indexPorts(source->memory, indexing);
            require(!scratch.exhausted() && !source->memory.exhausted(), Status::memoryLimit);
            require(!scratch.allocationFailed(), Status::allocationFailure);
            require(status == Status::ready, status);
        }
        for (const auto variant : variants) {
            require(work.consume(1), Status::workLimit);
            require(variant.velocity.finite(), Status::invalid);
            source->variants.push_back(variant);
        }
        for (const auto& choice : choices) {
            require(work.consume(1), Status::workLimit);
            require(choice.model && std::isfinite(choice.maximumDistance)
                        && choice.maximumDistance >= 0,
                    Status::invalid);
            const auto version = choice.model->revision();
            for (const auto duration : choice.durations) {
                require(work.consume(1), Status::workLimit);
                require(std::isfinite(duration) && duration > 0, Status::invalid);
                source->choices.push_back(
                    {choice.model, version, choice.maximumDistance, duration});
            }
            require(choice.model->revision() == version, Status::stale);
        }
        // Structural capacity for ALL opaque uint32 IDs, V variants and A
        // anchors. No inference from diagnostic cell counts or truncation.
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        constexpr auto cells = std::uint64_t{1} << 32;
        const auto v = static_cast<std::uint64_t>(source->variants.size()),
                   c = static_cast<std::uint64_t>(source->choices.size());
        const auto a = source->anchorCount();
        require(a > 0 && v <= (maximum - a) / cells, Status::numericRange);
        const auto last = cells * v + a - 1;
        require(last <= (maximum - (limits.maximumProposalsPerState - 1))
                            / limits.maximumProposalsPerState,
                Status::numericRange);
        require(c == 0 || v <= maximum / c, Status::numericRange);
        source->initializeShortcuts(cells);
        WorkContext context{work, upstream};
        source->healthy(context);
        result.status = Status::ready;
    } catch (Failure failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status =
            source && source->memory.exhausted() ? Status::memoryLimit : Status::allocationFailure;
    } catch (...) {
        result.status = Status::callbackFailure;
    }
    if (work.exhausted())
        result.status = Status::workLimit;
    if (source) {
        if (source->geometry->revision() != revision)
            result.status = Status::stale;
        result.statistics = source->statistics(work.used() - before);
    } else
        result.statistics.work = work.used() - before;
    if (result.status == Status::ready)
        result.source = std::move(source);
    else {
        result.statistics.residentBytes = 0;
        result.statistics.controlBytes = 0;
    }
    return result;
}
} // namespace
VolumeMovementBuild buildVolumeMovementSource(const Volume& volume,
                                              MovementState initial,
                                              MovementState terminal,
                                              std::span<const VolumeMovementVariant> variants,
                                              std::span<const MovementChoice> choices,
                                              MovementBody body,
                                              VolumeMovementLimits limits,
                                              SourceRevision revision,
                                              WorkBudget& work,
                                              std::pmr::memory_resource& upstream) {
    return buildSource(volume,
                       initial,
                       terminal,
                       variants,
                       choices,
                       body,
                       limits,
                       revision,
                       work,
                       upstream,
                       {},
                       initial == terminal ? SearchState{1} : SearchState{0},
                       {1});
}
VolumeMovementBuild buildVolumeMovementSource(const Volume& volume,
                                              std::span<const MovementState> anchors,
                                              SearchState initial,
                                              SearchState terminal,
                                              std::span<const VolumeMovementVariant> variants,
                                              std::span<const MovementChoice> choices,
                                              MovementBody body,
                                              VolumeMovementLimits limits,
                                              SourceRevision revision,
                                              WorkBudget& work,
                                              std::pmr::memory_resource& upstream) {
    // Endpoints are IDs, never implicit coalescing of equal physical states.
    // Invalid index checks precede any span access or host callback.
    if (anchors.empty() || initial.value >= anchors.size() || terminal.value >= anchors.size())
        return {work.exhausted() ? Status::workLimit : Status::invalid, {}, initial, terminal, {}};
    return buildSource(volume,
                       anchors[static_cast<std::size_t>(initial.value)],
                       anchors[static_cast<std::size_t>(terminal.value)],
                       variants,
                       choices,
                       body,
                       limits,
                       revision,
                       work,
                       upstream,
                       anchors,
                       initial,
                       terminal);
}
} // namespace rgn
