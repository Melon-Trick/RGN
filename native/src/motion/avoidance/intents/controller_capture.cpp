#include <rgn/motion/avoidance/intents/controller_capture.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/navigation_motion_schedule.h>

#include <type_traits>
#include <utility>

namespace rgn::avoidance_detail {
static_assert(std::is_nothrow_move_constructible_v<MovementController>);
static_assert(std::is_nothrow_move_assignable_v<MovementController>);

IntentControllerCapture::IntentControllerCapture(IntentControllerCapture&& other) noexcept {
    *this = std::move(other);
}
IntentControllerCapture&
IntentControllerCapture::operator=(IntentControllerCapture&& other) noexcept {
    if (this != &other) {
        reset();
        local_ = std::move(other.local_);
        shared_ = std::move(other.shared_);
        snapshot_ = std::move(other.snapshot_);
        other.snapshot_.reset();
    }
    return *this;
}
void IntentControllerCapture::reset() noexcept {
    snapshot_.reset();
    local_ = {};
    shared_ = {};
}
bool IntentControllerCapture::capture(const MovementController& source,
                                      const RetainedMemoryBudget& local,
                                      const RetainedMemoryBudget* shared) {
    const auto bytes = motion_detail::controllerIdentifierStorage(source.agent());
    if (!bytes)
        throw foundation_detail::MemoryBudgetExceeded{};
    IntentControllerCapture next;
    auto admitted = local.tryReserve(*bytes);
    if (!admitted)
        throw foundation_detail::MemoryBudgetExceeded{};
    next.local_ = std::move(*admitted);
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
} // namespace rgn::avoidance_detail
