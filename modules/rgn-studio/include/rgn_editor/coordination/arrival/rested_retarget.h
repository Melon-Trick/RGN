#pragma once

#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/planning/coordination/navigation_rested_arrivals.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>

namespace rgn {
class MovementController;
}

namespace rgn_editor {
struct ActorState;
struct ArrivalPlacementPolicy;
struct Document;
enum class RestedRetargetPhase : std::uint32_t {
    idle,
    braking,
    published,
    /// Frozen host audit after a successful transfer to an exclusive executor.
    /// No individual recovery publication or braking frame is fabricated.
    transferred
};
struct RestedRetargetAudit {
    // peakPreparationBytes is the maximum observed at coordinator checkpoints.
    // Short-lived child graph/fitting buffers are admitted by the same hard ledger
    // but may peak between samples; this field is neither a full transient peak nor RSS.
    rgn::PathStatus status{rgn::PathStatus::success};
    rgn::NavigationRestedArrivalStatus proposal{rgn::NavigationRestedArrivalStatus::notRequested};
    RestedRetargetPhase phase{RestedRetargetPhase::idle};
    std::size_t attempts{}, brakingFrames{}, publications{}, endpoints{}, peakPreparationBytes{};
    std::size_t brakingForecastSteps{};
    std::size_t preparationForecastSteps{}, preparationModeAttempts{};
    std::optional<rgn::MovementPreparationDiagnostics> lastPreparation;
};
/// Atomic observations of a retained guidance oracle; cross-counter reads may interleave.
struct StationaryGuidanceDiagnostics {
    bool retained{};
    rgn::PathStatus status{rgn::PathStatus::success};
    rgn::NavigationStationaryGroundWork work;
    std::size_t maximumPairChecks{};
    std::size_t preparationPairChecks{};
};
[[nodiscard]] StationaryGuidanceDiagnostics
stationaryGuidanceDiagnostics(const rgn::MovementController&) noexcept;
/// Owner-thread orchestration over generated once/Ground endpoints. Inputs must come from
/// successful startup arrival placement: its scene-capability checks are a precondition,
/// not another dispatch here. Revision changes require rebuilding that prepared scene.
/// update() borrows one
/// immutable document and an exclusively owned actor cohort; no async intent may be in flight.
/// Braking uses real native controllers and physical admission on subsequent runner steps.
/// A prepared cohort is checked again before nonthrowing publication; all replaced resources
/// are retired afterwards. No position, terminal bit, original goal or precision is fabricated.
/// Refusal restores only braking flags changed by this owner on matching source plans.
/// Callers must stop/rebuild on scene revision changes and keep actor access serialized.
class IRestedArrivalRetarget {
public:
    IRestedArrivalRetarget() = default;
    IRestedArrivalRetarget(const IRestedArrivalRetarget&) = delete;
    IRestedArrivalRetarget& operator=(const IRestedArrivalRetarget&) = delete;
    IRestedArrivalRetarget(IRestedArrivalRetarget&&) = delete;
    IRestedArrivalRetarget& operator=(IRestedArrivalRetarget&&) = delete;
    virtual ~IRestedArrivalRetarget() = default;
    virtual void update(const Document&, std::span<ActorState>, float timeStep, bool current) = 0;
    /// Observational reference only: no allocation, callback or host mutation.
    [[nodiscard]] virtual const RestedRetargetAudit& audit() const noexcept = 0;
};
/// Retire a recovery owner ONLY AFTER the caller atomically installed replacement
/// movement authority from a revalidated complete rest snapshot. Refusal must never
/// call this function. Freeze the actual owner's audit; braking becomes transferred,
/// while existing counters/statuses and idle/published phases remain unchanged.
/// The returned token retains every old resource: keep it until all authorities
/// have been installed and all owners detached. No actor/braking flag is changed.
[[nodiscard]] std::shared_ptr<IRestedArrivalRetarget>
retireRestedArrivalRetarget(std::shared_ptr<IRestedArrivalRetarget>&,
                            RestedRetargetAudit&) noexcept;
/// Explicit composition; a disabled permission creates no runtime owner. The preparation
/// ledger bounds staging, native plan construction and copied controller identifiers;
/// shared source support, control blocks and preexisting owners are not a process RSS bound.
[[nodiscard]] std::shared_ptr<IRestedArrivalRetarget>
makeRestedArrivalRetarget(const ArrivalPlacementPolicy&);
/// Separate explicit, single-attempt recovery after the native progress monitor stalls
/// outside its assigned subregion. Original targets/tolerances and recorded stall failures
/// remain unchanged. Unsupported occupations/configurations refuse without publication.
[[nodiscard]] std::shared_ptr<IRestedArrivalRetarget>
makeStationaryArrivalGuidance(const ArrivalPlacementPolicy&);
} // namespace rgn_editor
