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
    /// Optional synchronous private work observation, including exceptional exit.
    /// The sink remains alive and exclusive until return/unwind; it publishes no
    /// controller or partial forecast and cannot alias a source configuration.
    [[nodiscard]] static PreparedMovementController prepare(const MovementController&,
                                                            const MovementState&,
                                                            std::span<const std::byte>,
                                                            const NavigationMotionScheduleSettings&,
                                                            const QueryControl&,
                                                            MovementPreparationDiagnostics*);
};
} // namespace rgn::motion_detail
