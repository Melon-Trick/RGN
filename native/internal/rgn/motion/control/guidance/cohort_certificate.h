#pragma once

#include <rgn/motion/control/guidance/serial_preparation.h>

#include <cstddef>
#include <span>

namespace rgn::guidance_detail {
/// Owner's complete frozen read-set/permission check. Implementations validate
/// all host/source generations; they do not mutate borrowed cohort inputs.
/// The owner and every borrowed request/profile/control remain alive and stable
/// before the first callback until certificate/preparation destruction.
class StationaryCohortReadSet {
public:
    StationaryCohortReadSet() = default;
    StationaryCohortReadSet(const StationaryCohortReadSet&) = delete;
    StationaryCohortReadSet& operator=(const StationaryCohortReadSet&) = delete;
    StationaryCohortReadSet(StationaryCohortReadSet&&) = delete;
    StationaryCohortReadSet& operator=(StationaryCohortReadSet&&) = delete;
    virtual ~StationaryCohortReadSet() = default;
    [[nodiscard]] virtual PathStatus sourceStatus() const = 0;
};
/// Read-only full continuous certificate, separate from publication/execution.
/// Borrows immutable members and exact fixed bodies. Moving radii include the
/// SAME explicit tracking margin as spatial preparation. Every forecast starts
/// at its frozen observed center and ends exactly at rest. Initial waits and
/// terminal holds extend to [beginSeconds, latest forecast end], including fixed
/// occupations and fixed/fixed pairs. Closed tangency is a conflict.
///
/// No point/index/table copies or heap allocation. Its scalar scratch and the
/// exact primitive's bounded stack need no dynamic ledger admission; preexisting
/// owners, the injected source checker and caller/host storage remain separately
/// admitted. maximumChecks explicitly bounds input reads and pair probes TOTAL
/// across calls/orders, including refusals. Never reset by discard or noPath.
/// control is a frozen borrowed aggregate of the participating cancellation
/// signals/deadline; observer callbacks are unsupported. The outer producer also
/// checks individual member controls. Source callbacks/exceptions keep their own
/// contract. A successful certificate is not authority to move any actor.
/// Serialize all operations; reentry through the source checker is unsupported.
/// The order argument carries no geometry: certification covers every candidate
/// in frozen input order regardless of the proposed scheduling permutation.
class StationaryContinuousCertificate final : public StationaryCohortCertificate {
public:
    StationaryContinuousCertificate(std::span<const StationaryCohortMember>,
                                    std::span<const NavigationStationaryGroundBody>,
                                    float trackingMargin,
                                    double beginSeconds,
                                    std::size_t maximumChecks,
                                    const QueryControl&,
                                    const StationaryCohortReadSet&) noexcept;
    [[nodiscard]] PathStatus sourceStatus() const override;
    [[nodiscard]] PathStatus certify(std::span<const PreparedMovementController>,
                                     std::span<const std::size_t>) override;
    [[nodiscard]] std::size_t checks() const noexcept;

private:
    std::span<const StationaryCohortMember> members_;
    std::span<const NavigationStationaryGroundBody> fixed_;
    float margin_;
    double begin_;
    std::size_t maximumChecks_, checks_{};
    const QueryControl& control_;
    const StationaryCohortReadSet& source_;
};
} // namespace rgn::guidance_detail
