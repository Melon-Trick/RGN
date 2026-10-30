#pragma once
#include <rgn/motion/trajectory/navigation_trajectory.h>

#include <optional>

namespace rgn::trajectory_detail {
/// Observation-local certificate for an additional ordered ordinary prefix.
/// The complete fitted prefix from begin through required must fit inside the
/// owning user's waypoint-radius ball around observed, including float evaluation
/// error. End is the existing projection search limit. A failed/unsupported proof
/// returns no value: it never authorizes partial consumption or a later branch.
/// The immutable curve stays borrowed/alive for this call; no source, cursor,
/// publication or execution authority is mutated. This is neither collision nor
/// final-rest/arrival evidence. Actions/providers remain separate plan leaves.
/// IEEE binary32/binary64, nearest rounding and gradual subnormals are assumed;
/// non-nearest mode refuses this optional proof without changing the mode.
struct PrefixCapture final {
    [[nodiscard]] static std::optional<float> cover(const NavigationTrajectory& curve,
                                                    Vec3 observed,
                                                    float begin,
                                                    float required,
                                                    float end,
                                                    float radius) noexcept;
};
} // namespace rgn::trajectory_detail
