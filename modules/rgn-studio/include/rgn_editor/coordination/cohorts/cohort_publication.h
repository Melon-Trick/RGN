#pragma once

#include <rgn/motion/control/stationary_cohort_preparation.h>

#include <memory>
#include <optional>
#include <span>

#include <rgn_editor/coordination/cohorts/cohort_publication_types.h>

namespace rgn_editor {
struct ActorState;
struct Document;
struct StationaryActorCohortInfo : ActorCohortPublicationInfo {
    rgn::StationaryCohortPreparationInfo preparation;
    std::optional<rgn::StationaryCohortGrant> requestedGrant;
    std::optional<CohortPreparationWork> inheritedWork, consumedWork;
    bool unaccountedWork{};
};
/// Owner-thread transaction over a complete, exactly rested actor cohort.
/// Preparation changes no actor/table visible to the host. Documents/configuration
/// are immutable for the operation; revision changes invalidate it. All physical
/// enabled actors must be represented, with once/idle behavior and no action/model.
/// Ground movers need a retained single-world source plan; other members stay fixed.
/// Query costs/direction semantics unsupported by stationary guidance are refused.
/// An explicit grant selects the exclusive reserved executor for the full cohort.
/// The ordinary avoidance policy stays configured and is not ticked concurrently;
/// its controls still apply. Refusal leaves that ordinary pipeline untouched.
///
/// publish rechecks source callbacks BEFORE the complete plain host read-set, then
/// performs only nonthrowing swaps. Keep this transaction alive until its returned
/// table/execution are installed together: it retains retired actor resources until
/// destruction. Serialize all operations; callbacks may cancel/inspect, never reset
/// or advance the host. A reentrant publish is refused without affecting its caller.
///
/// The explicit ledger admits metadata, signals, controller identifiers and native
/// preparation/execution. Table and standard host point mirrors have their separate
/// public reservation agent/point caps; these are not charged to the preparation
/// ledger. Existing geometry, actor/trace storage and allocator overhead retain their
/// own contracts. No process/RSS or transversal admission guarantee is introduced.
class PreparedStationaryActorCohort {
public:
    PreparedStationaryActorCohort() = default;
    ~PreparedStationaryActorCohort() = default;
    PreparedStationaryActorCohort(const PreparedStationaryActorCohort&) = delete;
    PreparedStationaryActorCohort& operator=(const PreparedStationaryActorCohort&) = delete;
    PreparedStationaryActorCohort(PreparedStationaryActorCohort&&) noexcept = default;
    PreparedStationaryActorCohort& operator=(PreparedStationaryActorCohort&&) noexcept = default;
    [[nodiscard]] const StationaryActorCohortInfo& info() const noexcept {
        return info_;
    }
    [[nodiscard]] PublishedActorCohort
    publish(const Document&, std::span<ActorState>, double seconds);

private:
    struct Implementation;
    std::shared_ptr<Implementation> implementation_;
    StationaryActorCohortInfo info_;
    friend PreparedStationaryActorCohort
    prepareStationaryActorCohort(const Document&,
                                 std::span<const ActorState>,
                                 double,
                                 const rgn::StationaryCohortGrant&,
                                 std::span<const rgn::MovementPredictionMode>,
                                 const rgn::QueryControl&,
                                 std::shared_ptr<IReservedActorContinuation>);
};
/// The grant is a caller-authorized value, not an implicit retry. Its absolute
/// start must equal seconds; all trials share its physical/certificate ceilings.
/// Per-actor and global cancellation/deadlines remain active after publication.
/// Foreign callback exceptions propagate without host publication.
/// An inherited authority must yield a ready restedHandoff and the exact borrowed
/// control passed here. Its step/order/certificate work consumes this TOTAL grant;
/// the preparer debits even refused/discarded results before returning. Unknown
/// foreign exception work exhausts the remaining ceilings. Publication rechecks
/// that authority after callbacks. Omit inheritance only when the host owns no
/// independent exclusive executor; ordinary actor reservation bindings remain
/// supported under the caller's serialized authority contract.
[[nodiscard]] PreparedStationaryActorCohort
prepareStationaryActorCohort(const Document&,
                             std::span<const ActorState>,
                             double seconds,
                             const rgn::StationaryCohortGrant&,
                             std::span<const rgn::MovementPredictionMode>,
                             const rgn::QueryControl&,
                             std::shared_ptr<IReservedActorContinuation> inherited = {});
} // namespace rgn_editor
