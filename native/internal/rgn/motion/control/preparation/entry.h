#pragma once
#include <rgn/motion/control/movement_preparation.h>

#include <cstddef>
#include <span>

namespace rgn::motion_detail {
/// Shared synchronous entry for typed C++ modes and ABI int32 identities. Bytes
/// are borrowed only until return; memcpy decoding avoids enum/int aliasing.
/// No transport allocation or second algorithm: the native owner admits and
/// freezes the mode values once, before the first oracle callback.
struct MovementPreparationAccess {
    [[nodiscard]] static PreparedMovementController prepare(const MovementController&,
                                                            const MovementState&,
                                                            std::span<const std::byte>,
                                                            const NavigationMotionScheduleSettings&,
                                                            const QueryControl&);
};
} // namespace rgn::motion_detail
