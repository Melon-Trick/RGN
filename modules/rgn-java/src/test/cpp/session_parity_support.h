// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "parity_support.h"
#include <rgn/navigation/navigation.h>
#include <array>
#include <vector>

namespace rgn_parity {
inline constexpr rgn::SourceRevision sessionSource{30, 1}, sessionGraph{40, 1},
    sessionRequest{2, 1};
inline constexpr std::uint64_t sessionWork = 4'000'000;
inline constexpr std::size_t sessionScratch = 1 << 20;

inline std::string_view sessionStrategy(std::string_view scenario) noexcept {
    using namespace rgn;
    if (scenario == "repair-lpa")
        return searchAlgorithms::lpaStar;
    if (scenario == "repair-lite")
        return searchAlgorithms::dStarLite;
    if (scenario == "repair-dstar")
        return searchAlgorithms::dStar;
    return {};
}

inline rgn::NavigationSessionReport finishSession(rgn::NavigationSession& session,
                                                  rgn::NavigationSessionPhase expected) {
    using namespace rgn;
    auto report = session.report();
    for (int slice = 0; report.phase == NavigationSessionPhase::planning && slice < 128; ++slice)
        report = session.advance(32);
    if (report.phase != expected)
        throw std::runtime_error("incremental planning outcome at graph revision "
                                 + std::to_string(report.search.graph.revision) + ", phase "
                                 + std::to_string(static_cast<int>(report.phase)) + ", issue "
                                 + std::to_string(static_cast<int>(report.problem.issue)));
    return report;
}

inline void traceSession(rgn::NavigationSession& session,
                         std::ostream& out,
                         const rgn::NavigationSessionReport& report) {
    using namespace rgn;
    const auto& search = report.search;
    out << ' ' << search.graph.revision << ' ' << search.search.revision.revision << ' '
        << search.episode;
    if (report.phase == NavigationSessionPhase::noPath) {
        require(!session.prepared(), "blocked episode has no proposal");
        out << " NO_PATH";
        return;
    }
    const auto* sequence = session.prepared();
    require(sequence && sequence->phases().size() == 1, "single prepared phase");
    std::array<SearchPathStep, 2> path{};
    require(session.copyPath(path) == SearchCopyStatus::copied && !path.front().action
                && path.back().action,
            "canonical path and selected action");
    out << " READY " << path.front().state.value << ' ' << path.back().state.value << ' '
        << path.back().action->value << ' '
        << sequence->phases().front().candidate.modelRevision().identity << ' '
        << units(sequence->cost()) << ' ' << units(sequence->duration());
}

inline void replaySession(std::unique_ptr<rgn::NavigationSession> opened,
                          rgn::MovementWorld& live,
                          std::shared_ptr<rgn::MovementWorld> blocked,
                          std::shared_ptr<rgn::MovementWorld> reopened,
                          rgn::MovementObservation observed,
                          rgn::MovementState goal,
                          std::size_t changedStates,
                          std::size_t samplingBytes,
                          const auto& publish,
                          std::ostream& out,
                          std::pmr::memory_resource& memory) {
    using namespace rgn;
    constexpr SourceRevision firstGrant{5, 1}, secondGrant{5, 2};
    WorkBudget firstWork(sessionWork), nextWork(sessionWork), closedWork(sessionWork),
        openWork(sessionWork);
    const auto owner = std::move(opened);
    auto& session = *owner;
    const auto initial = finishSession(session, NavigationSessionPhase::ready);
    traceSession(session, out, initial);
    require(session.admit(firstGrant, firstWork).committed, "first admission");
    const auto begin = session.propose(observed, .125);
    require(begin && begin->command && begin->command->kind() == MovementCommandKind::begin,
            "pending begin with no physical effect");
    const auto pending = begin->command->sequence();
    const auto firstSpent = firstWork.used();
    std::vector<SearchState> ids(changedStates);
    for (std::size_t index = 0; index < ids.size(); ++index)
        ids[index] = {index};
    const auto repair =
        [&](std::shared_ptr<MovementWorld> world, std::uint64_t version, WorkBudget& work) {
            const auto changes =
                SearchChangeSetBuilder().states(ids).build({sessionGraph.identity, version - 1},
                                                           {sessionGraph.identity, version},
                                                           {changedStates, sessionScratch},
                                                           work,
                                                           memory);
            require(changes.changes
                        && session
                               .update(std::move(world),
                                       *changes.changes,
                                       {sessionRequest.identity, version},
                                       work)
                               .committed,
                    "same-source graph repair");
        };
    repair(std::move(blocked), 2, closedWork);
    const auto closed = finishSession(session, NavigationSessionPhase::noPath);
    require(closed.source == initial.source && live.revision() == observed.source
                && firstWork.used() == firstSpent && session.pending()
                && session.pending()->sequence() == pending,
            "repair preserves live world and pending grant");
    traceSession(session, out, closed);
    const auto unknown =
        session.acknowledge({firstGrant, pending, ExecutionReceiptStatus::unknown, {}, {}});
    require(unknown && unknown->report.authority == ExecutionAuthority::unknown && session.pending()
                && session.pending()->sequence() == pending
                && session.admit(secondGrant, nextWork).status
                       == NavigationAdmissionStatus::authorityUnresolved
                && nextWork.used() == 0,
            "unknown retains the same command and forbids replacement");
    out << " UNKNOWN " << pending;
    const auto declined =
        session.acknowledge({firstGrant, pending, ExecutionReceiptStatus::declined, {}, observed});
    require(declined && declined->report.authority == ExecutionAuthority::notOwned
                && !session.pending(),
            "observed refusal releases the unapplied begin");
    out << " DECLINED " << observed.version;
    repair(std::move(reopened), 3, openWork);
    publish(SourceRevision{observed.source.identity, 3});
    observed.source = live.revision();
    observed.version += 2;
    const auto restored = finishSession(session, NavigationSessionPhase::ready);
    require(restored.source == initial.source, "canonical source retained");
    traceSession(session, out, restored);
    const auto duration = session.prepared()->duration();
    require(session.admit(secondGrant, nextWork).committed, "admit repaired route");
    std::uint64_t commands{};
    for (int tick = 0; tick < 128 && !session.arrival(); ++tick) {
        auto proposal = session.propose(observed, .125);
        require(proposal && proposal->command, "repaired command");
        const auto& command = *proposal->command;
        require(command.execution() == secondGrant && command.sequence() == ++commands,
                "new grant order");
        if (command.kind() == MovementCommandKind::begin) {
            require(!observed.owner, "body free before repaired begin");
            observed.owner = secondGrant;
        } else {
            require(command.kind() == MovementCommandKind::advance && observed.owner == secondGrant,
                    "advance with admitted owner");
            advance(observed, command, live, samplingBytes, memory);
            if (command.final())
                observed.owner.reset();
        }
        ++observed.version;
        session.acknowledge({secondGrant, commands, ExecutionReceiptStatus::applied, {}, observed});
    }
    const auto arrival = session.arrival();
    require(
        arrival && session.execution()->authority == ExecutionAuthority::notOwned && !arrival->owner
            && arrival->version == observed.version && arrival->time == duration
            && (arrival->state.position - goal.position).length() < 1e-6
            && (arrival->state.velocity - goal.velocity).length() < 1e-6
            && arrival->state.support == goal.support && arrival->state.hostState == goal.hostState,
        "observed arrival after graph repair");
    out << " ARRIVED " << commands << ' ' << arrival->version << ' ' << units(arrival->time);
    traceVector(out, arrival->state.position);
    traceVector(out, arrival->state.velocity);
}
}
