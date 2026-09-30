#pragma once
#include <beyond_the_stars/motion/avoidance/avoidance_settings.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <memory>

namespace bts_editor {
/// Studio composition port. The solver and all optional native capability ports
/// share this owner's lifetime. Calls are serialized by the Runner; pending
/// native work must be cancelled/joined before replacing or destroying the runtime.
class IAvoidanceRuntime {
public:
    IAvoidanceRuntime() = default;
    IAvoidanceRuntime(const IAvoidanceRuntime&) = delete;
    IAvoidanceRuntime& operator=(const IAvoidanceRuntime&) = delete;
    IAvoidanceRuntime(IAvoidanceRuntime&&) = delete;
    IAvoidanceRuntime& operator=(IAvoidanceRuntime&&) = delete;
    virtual ~IAvoidanceRuntime() = default;
    [[nodiscard]] virtual beyond_the_stars::ILocalAvoidance& solver() noexcept = 0;
    /// Null volume uses unconstrained stepping. Unsupported bounded stepping
    /// must return false, never silently fall back to an unconstrained step.
    [[nodiscard]] virtual bool step(const beyond_the_stars::Volume* volume) = 0;
};

/// Built-in composition; native algorithms and optional physical capabilities
/// are reused, not reimplemented by the Studio adapter.
[[nodiscard]] std::unique_ptr<IAvoidanceRuntime>
createOrcaRuntime(const beyond_the_stars::AvoidanceSettings& settings);
} // namespace bts_editor
