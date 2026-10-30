#pragma once
#include <rgn/planning/coordination/contact_bands/cursor.h>

#include <optional>

namespace rgn::coordination_detail {
// Original stationary-leaf strategy; also the primary probe for following.
class ReservationFixedContactProbe {
    ReservationContactCursor moving_, fixed_;
    double seconds_;

public:
    ReservationFixedContactProbe(ReservationContactCursor moving,
                                 ReservationContactCursor fixed,
                                 double seconds)
        : moving_(moving), fixed_(fixed), seconds_(seconds) {}
    template <class Expand>
    std::optional<double>
    operator()(double delay, framework_detail::LinearRadiusSum radius, const Expand& expand) {
        const auto [af, al] = moving_.shifted(delay, seconds_, expand);
        const auto [bf, bl] = fixed_.segment();
        expand();
        return firstConflict(af, al, bf, bl, radius);
    }
    const ReservationContactCursor& moving() const noexcept {
        return moving_;
    }
    const ReservationContactCursor& fixed() const noexcept {
        return fixed_;
    }
    double seconds() const noexcept {
        return seconds_;
    }
};
struct ReservationFixedContactProbeFactory {
    template <class Expand>
    auto operator()(ReservationTrajectoryIndex::View moving,
                    ReservationTrajectoryIndex::View fixed,
                    double seconds,
                    const Expand& expand) const {
        ReservationContactCursor stationary(fixed, seconds, expand);
        static_cast<void>(stationary.shifted(fixed.delay, seconds, expand));
        const ReservationContactCursor initial(moving, seconds, expand);
        return ReservationFixedContactProbe(initial, stationary, seconds);
    }
};
} // namespace rgn::coordination_detail
