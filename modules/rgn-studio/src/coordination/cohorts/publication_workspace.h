#pragma once

#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include <rgn_editor/actors/body.h>
#include <rgn_editor/coordination/cohorts/cohort_publication_types.h>

#include "../arrival/plan_preparation.h"

namespace rgn {
class GroundNavigationProvider;
}
namespace rgn_editor {
struct Document;
}
namespace rgn_editor::cohort_detail {
using namespace rgn;
using Status = MovementPreparationStatus;
// A fresh private table has one initial world generation, not a scheduling setting.
inline constexpr std::uint64_t initialGeneration = 1;
[[nodiscard]] Status interruption(const QueryControl&) noexcept;
struct Source {
    std::uint64_t revision{};
    MovementState initial;
    Vec3 offset, goal;
    std::optional<NavigationArrivalSubset> subset;
    std::optional<NavigationReservationExecution> binding;
    std::shared_ptr<const Path> path;
    std::shared_ptr<const TrajectoryConstraint> terrain;
    std::shared_ptr<const GroundNavigationProvider> provider;
    std::optional<std::size_t> candidate;
    std::size_t targets{}, targetIndex{};
    float radius{}, height{}, bodyRadius{};
    BodyKind body{};
    bool enabled{}, runnable{}, arrived{}, parked{};
};
struct Staged {
    std::size_t index{};
    arrival_detail::PreparedArrivalPlan replacement;
    std::vector<NavigationTimedPoint> points;
    std::optional<NavigationReservationExecution> binding;
};

/// Read-only native preparation port. A candidate owns its initial controller;
/// points include the complete occupation through the supplied common end time.
/// Every O(1), nonallocating read is stable until staging returns. The owner must
/// validate native source stamps separately before the final host read-set gate.
template <class View>
concept PreparedCohortTrajectories =
    requires(const View& view, std::size_t member, std::size_t point) {
        { view.candidate(member) } -> std::same_as<PreparedMovementController>;
        { view.pointCount(member) } -> std::same_as<std::size_t>;
        { view.point(member, point) } -> std::same_as<std::optional<NavigationTimedPoint>>;
    };

/// Shared owner-thread publication workspace, independent of routing/forecast
/// algorithms and initial-rest admission. Composition captures all Sources before
/// native callbacks, stages immutable trajectories, captures the sole executor,
/// validates native sources THEN currentSources(), and calls commit() once. No live host
/// reference survives capture. Public owners guard reentrancy and keep this object
/// alive until the returned table/execution are installed together, so retired
/// actor payloads cannot invoke reclamation during the nonthrowing commit.
/// Configuration stays immutable for the operation; revisions invalidate it.
/// Ledger covers metadata/controllers/execution; table/host mirrors keep their
/// explicit reservation capacities, not a process/RSS accounting guarantee.
struct CohortPublicationWorkspace {
    foundation_detail::OwnedBudgetMemoryResource memory;
    std::optional<RetainedMemoryBudget::Reservation> signals;
    QueryControl control;
    std::pmr::vector<Source> sources;
    std::pmr::vector<Staged> staged;
    std::shared_ptr<NavigationReservations> table;
    std::shared_ptr<IReservedActorContinuation> execution;
    std::shared_ptr<const IReservedActorContinuation> inheritedExecution;
    std::optional<NavigationReservationSettings> tableSettings;
    std::uint64_t revision{};
    double seconds{}, holdSeconds{};
    bool busy{}, published{};
    explicit CohortPublicationWorkspace(std::shared_ptr<RetainedMemoryBudget> budget)
        : memory(std::move(budget)), sources(memory.get()), staged(memory.get()) {}
    /// Snapshot of one enabled independent once/idle actor, without an oracle.
    /// Rest is a capability requirement of the caller's preparation, not a
    /// different algorithm. Source order/disabled slots remain stable.
    [[nodiscard]] Status
    captureSource(const Document&, const ActorState&, std::size_t, bool requireRest);
    void captureControls(const Document&, const QueryControl&);
    [[nodiscard]] bool compatible(const QueryControl&) const noexcept;
    [[nodiscard]] Status stageController(const PreparedMovementController&, Staged&) const;
    template <PreparedCohortTrajectories View>
    [[nodiscard]] Status
    stage(ActorCohortPublicationInfo&, const View&, double endSeconds, float trackingMargin);
    void captureExecution(ActorCohortPublicationInfo&,
                          float timeStep,
                          float trackingMargin,
                          std::optional<CohortPreparationWork> handoff = std::nullopt);
    [[nodiscard]] bool
    currentSources(const Document&, std::span<const ActorState>, double) const noexcept;
    /// The composition supplies a publication annotation, never an algorithm
    /// selection: false preserves each actor's existing guidance marker.
    void commit(std::span<ActorState>, bool markStationaryGuidance) noexcept;
};
template <PreparedCohortTrajectories View>
Status CohortPublicationWorkspace::stage(ActorCohortPublicationInfo& info,
                                         const View& native,
                                         double endSeconds,
                                         float trackingMargin) {
    // A host slots and P occupation knots: O(A+P) transport work, O(A) admitted
    // metadata and O(P) standard host mirrors under the public point cap. Native
    // table checks, controller/preview cloning, callbacks, allocation and final
    // reclamation retain their own costs/accounting. Extracting this port changes
    // neither the asymptotic bound nor the validation order; no speedup is claimed.
    const auto& settings = tableSettings;
    if (!settings || endSeconds <= seconds)
        return Status::invalidRequest;
    table = std::make_shared<NavigationReservations>(*settings);
    info.reservation.status = table->advance(initialGeneration, seconds);
    if (info.reservation.status != ReservationStatus::success)
        return Status::invalidRequest;
    staged.reserve(sources.size());
    std::pmr::vector<NavigationReservationRequest> publication(memory.get());
    publication.reserve(sources.size());
    std::size_t total{};
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const auto& source = sources[i];
        if (!source.enabled)
            continue;
        const auto count = source.candidate ? native.pointCount(*source.candidate) : 2;
        if (total > settings->maximumPoints || count > settings->maximumPoints - total)
            return Status::budgetExceeded;
        total += count;
        auto& work = staged.emplace_back();
        work.index = i;
        work.points.reserve(count);
        if (source.candidate) {
            const auto status = stageController(native.candidate(*source.candidate), work);
            if (status != Status::success)
                return status;
            for (std::size_t p = 0; p < count; ++p)
                work.points.push_back(*native.point(*source.candidate, p));
        } else {
            const auto center = source.initial.position + source.offset;
            work.points = {{center, seconds}, {center, endSeconds}};
        }
        info.hostMirrorBytes += work.points.capacity() * sizeof(NavigationTimedPoint);
        work.binding = NavigationReservationExecution{}
                           .source(table)
                           .owner(initialGeneration, i + 1)
                           .body(source.bodyRadius, source.offset);
        // Moving anchors retain the requested tracking allowance; native
        // fixed members promise exact immutable observations. Match the
        // certificate and the explicit padding used by future renewals.
        const auto margin = source.candidate ? trackingMargin : 0.F;
        publication.push_back({i + 1, source.bodyRadius + margin, work.points});
    }
    info.reservation = table->reserveAll(initialGeneration, publication);
    if (info.reservation.status == ReservationStatus::budgetExceeded)
        return Status::budgetExceeded;
    if (info.reservation.status == ReservationStatus::stale)
        return Status::staleSource;
    if (info.reservation.status == ReservationStatus::invalidRequest)
        return Status::invalidRequest;
    return info.reservation.status == ReservationStatus::success ? Status::success : Status::noPath;
}
} // namespace rgn_editor::cohort_detail
