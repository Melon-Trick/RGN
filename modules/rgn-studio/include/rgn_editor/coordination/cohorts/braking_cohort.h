#pragma once

#include <limits>
#include <memory>
#include <span>

#include <rgn_editor/coordination/cohorts/cohort_publication_types.h>

namespace rgn_editor {
struct Document;
struct ActorState;
struct BrakingActorCohortInfo : ActorCohortPublicationInfo {
    bool requested{}, transferred{};
    std::size_t members{}, attempts{}, physicalSteps{}, maximumStepsPerActor{};
    std::size_t failedActor{std::numeric_limits<std::size_t>::max()};
    double beginSeconds{}, endSeconds{};
    float timeStep{}, trackingMargin{};
};
/// Explicit initial braking for a complete unreserved once/idle cohort. Enabled
/// fixed members must already be at rest. Actions/models/traffic/moving formations
/// are unsupported. No route, target, physical observation or arrival is changed
/// by preparation/publication. No scene-name, order or count exception is used.
///
/// The scene's reservationRecovery owns per-actor step limits, tracking margin,
/// common final hold and table capacities. timeStep is the caller's fixed physical
/// clock. This operation explicitly chooses braking in each controller's existing
/// prediction mode; it does not choose another route/mode or retry a refusal.
/// All controllers are privately captured before the first oracle. One mandatory
/// caller ledger and absolute control spans snapshots, forecasts and continuation;
/// enabled actors' and ordinary avoidance controls are combined without resets.
/// Table/standard point mirrors keep their public capacities outside that ledger.
///
/// Owner-thread only; serialize host/config/world mutations. Native sources are
/// checked before the plain host read-set, then commit performs nonthrowing swaps.
/// Keep this owner alive until BOTH returned authorities are installed: it retains
/// retired actor payloads. Foreign callbacks may inspect/cancel, never reset/advance
/// the host. Exceptions propagate without publication; reentrant publish is refused.
class PreparedBrakingActorCohort {
public:
    PreparedBrakingActorCohort() = default;
    ~PreparedBrakingActorCohort() = default;
    PreparedBrakingActorCohort(const PreparedBrakingActorCohort&) = delete;
    PreparedBrakingActorCohort& operator=(const PreparedBrakingActorCohort&) = delete;
    PreparedBrakingActorCohort(PreparedBrakingActorCohort&&) noexcept = default;
    PreparedBrakingActorCohort& operator=(PreparedBrakingActorCohort&&) noexcept = default;
    [[nodiscard]] const BrakingActorCohortInfo& info() const noexcept {
        return info_;
    }
    [[nodiscard]] PublishedActorCohort publish(const Document&, std::span<ActorState>, double);

private:
    struct Implementation;
    std::shared_ptr<Implementation> implementation_;
    BrakingActorCohortInfo info_;
    friend PreparedBrakingActorCohort prepareInitialBrakingActorCohort(
        const Document&, std::span<const ActorState>, double, float, const rgn::QueryControl&);
};
[[nodiscard]] PreparedBrakingActorCohort
prepareInitialBrakingActorCohort(const Document&,
                                 std::span<const ActorState>,
                                 double seconds,
                                 float timeStep,
                                 const rgn::QueryControl&);
} // namespace rgn_editor
