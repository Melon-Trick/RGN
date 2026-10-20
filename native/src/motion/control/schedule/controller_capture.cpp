#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/schedule/controller_capture.h>

#include <type_traits>
#include <utility>

namespace rgn::motion_detail {
static_assert(std::is_nothrow_move_constructible_v<MovementController>);
static_assert(std::is_nothrow_move_assignable_v<MovementController>);

ControllerCapture::ControllerCapture(ControllerCapture&& other) noexcept {
    *this = std::move(other);
}
ControllerCapture& ControllerCapture::operator=(ControllerCapture&& other) noexcept {
    if (this != &other) {
        reset();
        local_ = std::move(other.local_);
        shared_ = std::move(other.shared_);
        snapshot_ = std::move(other.snapshot_);
        other.snapshot_.reset();
    }
    return *this;
}
void ControllerCapture::reset() noexcept {
    snapshot_.reset();
    local_ = {};
    shared_ = {};
}
bool ControllerCapture::capture(const MovementController& source,
                                const RetainedMemoryBudget* local,
                                const RetainedMemoryBudget* shared) {
    const auto bytes = motion_detail::controllerIdentifierStorage(source.agent());
    if (!bytes)
        throw foundation_detail::MemoryBudgetExceeded{};
    ControllerCapture next;
    if (local) {
        auto admitted = local->tryReserve(*bytes);
        if (!admitted)
            throw foundation_detail::MemoryBudgetExceeded{};
        next.local_ = std::move(*admitted);
    }
    if (shared) {
        auto outer = shared->tryReserve(*bytes);
        if (!outer)
            throw foundation_detail::MemoryBudgetExceeded{};
        next.shared_ = std::move(*outer);
    }
    next.snapshot_ = snapshotMotionController(source);
    if (!next.snapshot_)
        return false;
    *this = std::move(next);
    return true;
}
} // namespace rgn::motion_detail
