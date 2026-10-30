#pragma once

#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <cstddef>
#include <span>

namespace rgn::coordination_detail {
struct SerialCohortPreparationResult;
/// Borrowed synchronous spatial/physical preparation port, never an execution port.
/// Each member index refers to the caller's frozen input order. prepare(member,
/// prefix) prepares in the context of retained prefix candidates and unprepared
/// initial inputs. Each domain owns its spatial/temporal occupation semantics.
/// Success retains one candidate; refusal/exception retains none for that member.
/// It never mutates physical observations, source controllers or live reservations.
/// discard releases only a retained candidate; it cannot fail or call foreign
/// code. Ports without prefix reuse may reconstruct scratch at the next order.
/// Ports with reuse restore that member's initial virtual occupation. Existing prefix
/// candidates remain unchanged by prepare/discard of another member.
///
/// All callback work, forecast steps, pair queries, allocations and old/new
/// generations remain cumulatively charged by the owning grant. Trying another
/// order is permitted only by an EXPLICIT cohort-search grant; an individual
/// guidance permission does not authorize this operation. Source changes are
/// reported by sourceStatus(), including changes made during a callback.
class SerialCohortPreparation {
    bool busy_{};
    friend SerialCohortPreparationResult prepareSerialCohort(SerialCohortPreparation&,
                                                             std::size_t,
                                                             std::size_t,
                                                             std::span<std::size_t>,
                                                             const QueryControl&);

public:
    SerialCohortPreparation() = default;
    SerialCohortPreparation(const SerialCohortPreparation&) = delete;
    SerialCohortPreparation& operator=(const SerialCohortPreparation&) = delete;
    SerialCohortPreparation(SerialCohortPreparation&&) = delete;
    SerialCohortPreparation& operator=(SerialCohortPreparation&&) = delete;
    virtual ~SerialCohortPreparation() = default;
    /// Pure capability: false disables both successful and rejected prefix reuse.
    /// Such ports rebuild private scratch before preparing a fresh order. True
    /// certifies stable feasibility for an identical ordered prefix under the
    /// frozen source, independent of previously attempted orders. Resource or
    /// execution refusals never become reusable geometric noPath certificates.
    [[nodiscard]] virtual bool reusesPreparationPrefix() const noexcept = 0;
    [[nodiscard]] virtual PathStatus sourceStatus() const = 0;
    [[nodiscard]] virtual PathStatus prepare(std::size_t member,
                                             std::span<const std::size_t> prefix) = 0;
    virtual void discard(std::size_t member) noexcept = 0;
    /// Private final certificate. Only ordinary noPath permits another order.
    /// It never publishes. A refusal preserves retained candidates whenever the
    /// port permits prefix reuse; otherwise no kept prefix could be trusted.
    [[nodiscard]] virtual PathStatus certify(std::span<const std::size_t> order) = 0;
};

struct SerialCohortPreparationResult {
    PathStatus status{PathStatus::invalidRequest};
    std::size_t orders{}, candidates{}, certificates{}, reusedPrefixMembers{}, rejectedOrders{};
    /// Exhaustion concerns this finite ordering space and this preparation
    /// oracle; it is never a proof of geometric or general MAPF impossibility.
    bool exhaustedOrderSpace{};
};

/// Visit at most maximumOrders lexicographic trials of the input slots. A guarded
/// noPath from a reusable preparation prunes ALL permutations sharing that rejected
/// prefix; those proven redundant orders consume no additional trial or callbacks.
/// Nonreusable sources still visit consecutive permutations. Full-order certificate
/// refusals cannot prune a shorter prefix. orders/rejectedOrders count visited trials.
/// Freeze the owned control signals before callbacks. No implicit default/order
/// quota, observer, moving-body recovery or retry of an execution/resource refusal.
/// Only ordinary noPath may select another order. A successful prefix is reused
/// while its exact predecessor sequence is unchanged. A caller wanting alternatives supplies its
/// explicit candidate/preparation contract, not an exception based on a scene identity.
///
/// On success, output receives the complete order and the port retains its full
/// candidates. Refusal/exception preserves output and discards every retained
/// prefix. The source's final certificate owns its waiting/future occupation,
/// horizon and continuous-pair guarantees; this kernel supplies no geometry.
/// The caller must revalidate live sources and perform one atomic publication.
/// An omitted ledger uses ordinary new/delete, never a globally installed PMR
/// resource; only an explicitly supplied ledger controls preparation admission.
///
/// N members, K visited orders and F captured cancellation signals: at most
/// O(K*N*log(N)+K*N*F) worst-case orchestration time, including cooperative polling
/// and suffix sorting at reusable rejections; O(N+F) temporary
/// admitted storage for permutations/prefix and captured signals;
/// no per-order allocation or retained tree. Callback, preparation, exact
/// geometry, allocation and reclamation costs are excluded. Prefix reuse reduces
/// callback constants, not the factorial worst-case ordering space. Inputs and
/// the port must be serialized and remain alive throughout the call. Reentrant
/// preparation of the same port is refused without touching the outer operation.
[[nodiscard]] SerialCohortPreparationResult prepareSerialCohort(SerialCohortPreparation&,
                                                                std::size_t members,
                                                                std::size_t maximumOrders,
                                                                std::span<std::size_t> output,
                                                                const QueryControl&);
} // namespace rgn::coordination_detail
