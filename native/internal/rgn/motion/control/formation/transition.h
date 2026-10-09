#pragma once

namespace rgn::moving_formation_detail {
/// C2 interpolation of formation state on [0, 1], with zero endpoint speed/acceleration.
/// Geometry and physical certification remain the responsibility of the movement oracle.
[[nodiscard]] constexpr float formationTransition(float phase) noexcept {
    return phase * phase * phase * (10.F + phase * (-15.F + 6.F * phase));
}
} // namespace rgn::moving_formation_detail
