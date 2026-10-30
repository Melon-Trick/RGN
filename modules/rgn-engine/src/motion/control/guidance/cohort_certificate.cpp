#include <rgn/motion/control/guidance/cohort_certificate.h>
#include <rgn/motion/control/guidance/serial_preparation.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/planning/coordination/continuous_reservation_collision.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <utility>

namespace rgn::guidance_detail {
bool validStationaryCohortBody(const NavigationStationaryGroundBody& body) noexcept {
    return body.position.finite() && body.centerOffset.finite()
           && (body.position + body.centerOffset).finite() && std::isfinite(body.radius)
           && body.radius >= 0 && body.velocity == Vec3{} && body.acceleration == Vec3{};
}
StationaryCohortOccupation StationaryCohortOccupation::moving(
    const PreparedMovementController& value, double begin, double end) noexcept {
    const auto count = value.pointCount();
    return {&value,
            nullptr,
            begin,
            end,
            count,
            value.point(0)->seconds > begin,
            value.point(count - 1)->seconds < end};
}
StationaryCohortOccupation StationaryCohortOccupation::stationary(
    const NavigationStationaryGroundBody& value, double begin, double end) noexcept {
    return {nullptr, &value, begin, end};
}
std::size_t StationaryCohortOccupation::size() const noexcept {
    return movement ? count + waiting + holding : 2;
}
NavigationTimedPoint StationaryCohortOccupation::operator[](std::size_t index) const noexcept {
    if (fixed)
        return {fixed->position + fixed->centerOffset, index ? end : begin};
    if (waiting && index == 0) {
        auto point = *movement->point(0);
        point.seconds = begin;
        return point;
    }
    if (holding && index + 1 == size()) {
        auto point = *movement->point(count - 1);
        point.seconds = end;
        return point;
    }
    return *movement->point(index - waiting);
}
namespace {
class CertificateWork {
    const QueryControl& control_;
    std::size_t maximum_, &used_;
    PathStatus status_{PathStatus::success};

public:
    CertificateWork(const QueryControl& control, std::size_t maximum, std::size_t& used)
        : control_(control), maximum_(maximum), used_(used) {}
    bool operator()() {
        status_ = query_detail::interruptionStatus(control_);
        if (status_ != PathStatus::success)
            return false;
        if (used_ >= maximum_) {
            status_ = PathStatus::budgetExceeded;
            return false;
        }
        ++used_;
        return true;
    }
    [[nodiscard]] PathStatus status() const noexcept {
        return status_;
    }
};
bool validInitial(const StationaryCohortMember& member, float margin) noexcept {
    return validStationaryCohortBody(member.request.mover)
           && std::isfinite(member.request.mover.radius + margin) && member.initial.valid()
           && member.initial.velocity == Vec3{} && member.initial.acceleration == Vec3{}
           && member.initial.position == member.request.mover.position;
}
template <class Points, class Radius>
PathStatus certifyPairs(std::size_t count,
                        const Points& occupancy,
                        const Radius& radius,
                        CertificateWork& charge,
                        std::optional<std::pair<std::size_t, std::size_t>>* conflict = nullptr) {
    for (std::size_t i = 0; i < count; ++i)
        for (std::size_t j = i + 1; j < count; ++j) {
            const auto scan = coordination_detail::firstTrajectoryConflict(
                occupancy(i),
                occupancy(j),
                {static_cast<double>(radius(i)), static_cast<double>(radius(j))},
                [&] { return charge(); });
            if (!scan.complete)
                return charge.status();
            if (scan.conflict) {
                if (conflict)
                    conflict->emplace(i, j);
                return PathStatus::noPath;
            }
        }
    return PathStatus::success;
}
PathStatus validateForecast(const StationaryCohortMember& member,
                            const PreparedMovementController& candidate,
                            float margin,
                            double begin,
                            CertificateWork& charge) {
    if (!charge())
        return charge.status();
    if (!candidate || candidate.pointCount() < 2 || !validInitial(member, margin))
        return PathStatus::invalidRequest;
    if (candidate.pointCount() > std::numeric_limits<std::size_t>::max() - 2)
        return PathStatus::budgetExceeded;
    const auto initialCenter = member.initial.position + member.request.mover.centerOffset;
    const auto terminal = candidate.terminal();
    if (!terminal.valid() || terminal.velocity != Vec3{} || terminal.acceleration != Vec3{}
        || candidate.point(0)->position != initialCenter
        || candidate.point(candidate.pointCount() - 1)->position
               != terminal.position + member.request.mover.centerOffset)
        return PathStatus::invalidRequest;
    double previous = begin;
    for (std::size_t p = 0; p < candidate.pointCount(); ++p) {
        if (!charge())
            return charge.status();
        const auto point = *candidate.point(p);
        if (!point.position.finite() || !std::isfinite(point.seconds)
            || (p ? point.seconds <= previous : point.seconds < begin))
            return PathStatus::invalidRequest;
        previous = point.seconds;
    }
    return PathStatus::success;
}
} // namespace
StationaryContinuousCertificate::StationaryContinuousCertificate(
    std::span<const StationaryCohortMember> members,
    std::span<const NavigationStationaryGroundBody> fixed,
    float trackingMargin,
    double beginSeconds,
    std::size_t maximumChecks,
    const QueryControl& control,
    const StationaryCohortReadSet& source) noexcept
    : members_(members), fixed_(fixed), margin_(trackingMargin), begin_(beginSeconds),
      maximumChecks_(maximumChecks), control_(control), source_(source) {}
PathStatus StationaryContinuousCertificate::sourceStatus() const {
    if (members_.empty() || control_.observer || !std::isfinite(margin_) || margin_ < 0
        || !std::isfinite(begin_) || begin_ < 0
        || fixed_.size() > std::numeric_limits<std::size_t>::max() - members_.size())
        return PathStatus::invalidRequest;
    const auto before = query_detail::interruptionStatus(control_);
    if (before != PathStatus::success)
        return before;
    const auto status = source_.sourceStatus();
    return status == PathStatus::success ? query_detail::interruptionStatus(control_) : status;
}
PathStatus
StationaryContinuousCertificate::certify(std::span<const PreparedMovementController> candidates,
                                         std::span<const std::size_t>) {
    const auto source = sourceStatus();
    if (source != PathStatus::success)
        return source;
    if (candidates.size() != members_.size())
        return PathStatus::invalidRequest;
    CertificateWork charge(control_, maximumChecks_, checks_);
    double horizon = begin_;
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        const auto status = validateForecast(members_[i], candidates[i], margin_, begin_, charge);
        if (status != PathStatus::success)
            return status;
        horizon = std::max(horizon, candidates[i].point(candidates[i].pointCount() - 1)->seconds);
    }
    for (const auto& fixed : fixed_) {
        if (!charge())
            return charge.status();
        if (!validStationaryCohortBody(fixed))
            return PathStatus::invalidRequest;
    }
    const auto occupancy = [&](std::size_t index) {
        if (index >= candidates.size())
            return StationaryCohortOccupation::stationary(
                fixed_[index - candidates.size()], begin_, horizon);
        const auto& candidate = candidates[index];
        return StationaryCohortOccupation::moving(candidate, begin_, horizon);
    };
    const auto radius = [&](std::size_t index) {
        return index < candidates.size() ? members_[index].request.mover.radius + margin_
                                         : fixed_[index - candidates.size()].radius;
    };
    // N moving/fixed occupations, P total extended knots, F control signals:
    // O(N*P*(1+F)) sweep/poll work and O(1) auxiliary/retained scalar storage.
    // No N*P point copy, retained table or per-order dynamic allocation; input
    // owners remain borrowed and immutable. Each native primitive has its own
    // bounded exact-arithmetic stack/work. Source callbacks, preexisting
    // owners, allocation/reclamation costs and host fidelity are excluded.
    // This trades an indexed broad phase for bounded-work constant scratch;
    // no asymptotic CPU improvement or measured speedup is claimed.
    const auto status = certifyPairs(candidates.size() + fixed_.size(), occupancy, radius, charge);
    return status == PathStatus::success ? sourceStatus() : status;
}
PathStatus StationaryContinuousCertificate::certifyInitial() {
    initialConflict_.reset();
    const auto source = sourceStatus();
    if (source != PathStatus::success)
        return source;
    CertificateWork charge(control_, maximumChecks_, checks_);
    for (const auto& member : members_) {
        if (!charge())
            return charge.status();
        if (!validInitial(member, margin_))
            return PathStatus::invalidRequest;
    }
    for (const auto& fixed : fixed_) {
        if (!charge())
            return charge.status();
        if (!validStationaryCohortBody(fixed))
            return PathStatus::invalidRequest;
    }
    const auto body = [&](std::size_t index) -> const NavigationStationaryGroundBody& {
        return index < members_.size() ? members_[index].request.mover
                                       : fixed_[index - members_.size()];
    };
    // N frozen occupations: O(N^2*(1+F)) pair/poll work, O(1) scalar scratch;
    // each validation and pair uses the same cumulative certificate allowance.
    // [0,1] is a normalized affine parameter of constant positions: no simulation
    // time, host duration, interpolation, allocation or alternate collision rule.
    // Exact arithmetic and source callbacks retain their own bounded costs.
    const auto points = [&](std::size_t index) {
        return StationaryCohortOccupation::stationary(body(index), 0, 1);
    };
    const auto radius = [&](std::size_t index) {
        return body(index).radius + (index < members_.size() ? margin_ : 0);
    };
    std::optional<std::pair<std::size_t, std::size_t>> conflict;
    const auto status =
        certifyPairs(members_.size() + fixed_.size(), points, radius, charge, &conflict);
    if (conflict) {
        const auto members = members_.size();
        const auto [first, second] = *conflict;
        initialConflict_ =
            StationaryCohortInitialConflict{first < members ? first : first - members,
                                            second < members ? second : second - members,
                                            first >= members,
                                            second >= members};
    }
    // N initial bodies retain the SAME O(N^2) scan/credit/predicate contract.
    // At the already witnessed first conflict, O(1) index conversion and O(1)
    // scalar metadata preserve the input namespace without retaining bodies,
    // controls or a rejected owner. No second collision pass, heap allocation,
    // callback, forgiveness of a margin or publication is introduced. Exact
    // predicates/source callbacks/reclamation retain their separate costs.
    // This improves diagnostics, not asymptotic work or measured CPU time.
    return status == PathStatus::success ? sourceStatus() : status;
}
std::size_t StationaryContinuousCertificate::checks() const noexcept {
    return checks_;
}
std::optional<StationaryCohortInitialConflict>
StationaryContinuousCertificate::initialConflict() const noexcept {
    return initialConflict_;
}
} // namespace rgn::guidance_detail
