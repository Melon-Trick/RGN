#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>

#include <optional>

namespace rgn::motion_detail {
/// Exclusive private controller snapshot. Identifier arrays are charged on each
/// supplied ledger; null preserves standalone unbudgeted capture. Shared immutable
/// plan/support owners keep their existing accounting.
/// The caller accounts for metadata in its PMR owner; bounded stack temporaries
/// retain the enclosing algorithm's stack contract. No host controller
/// or callback is retained beyond the snapshotMotionController contract.
/// A const owner lends only a const controller, for stable proposal inputs.
class ControllerCapture final {
public:
    ControllerCapture() = default;
    ~ControllerCapture() = default;
    ControllerCapture(const ControllerCapture&) = delete;
    ControllerCapture& operator=(const ControllerCapture&) = delete;
    ControllerCapture(ControllerCapture&&) noexcept;
    ControllerCapture& operator=(ControllerCapture&&) noexcept;

    /// Strong replacement: refusal/exception preserves this owner and both charges.
    /// No reclamation callback; throws MemoryBudgetExceeded on either quota.
    /// False means snapshot capability unavailable. Capture is O(I)+S time and
    /// O(I) identifier storage, with I stored identifiers and S the existing
    /// snapshot operation (immutable owner references, no path deep copy).
    /// Allocation/destruction costs are additional; old/new arrays coexist and
    /// are both charged until replacement commits. No asymptotic gain claimed.
    [[nodiscard]] bool capture(const MovementController& source,
                               const RetainedMemoryBudget* local,
                               const RetainedMemoryBudget* shared = nullptr);
    [[nodiscard]] bool capture(const MovementController& source,
                               const RetainedMemoryBudget& local,
                               const RetainedMemoryBudget* shared) {
        return capture(source, &local, shared);
    }
    void reset() noexcept;
    /// True exactly while this owner retains its isolated snapshot.
    [[nodiscard]] MovementController* get() noexcept {
        return snapshot_ ? &*snapshot_ : nullptr;
    }
    [[nodiscard]] const MovementController* get() const noexcept {
        return snapshot_ ? &*snapshot_ : nullptr;
    }
    [[nodiscard]] explicit operator bool() const noexcept {
        return snapshot_.has_value();
    }
    [[nodiscard]] MovementController* operator->() noexcept {
        return &*snapshot_;
    }
    [[nodiscard]] const MovementController* operator->() const noexcept {
        return &*snapshot_;
    }
    [[nodiscard]] MovementController& operator*() noexcept {
        return *snapshot_;
    }
    [[nodiscard]] const MovementController& operator*() const noexcept {
        return *snapshot_;
    }

private:
    // Reverse destruction frees controller arrays before either ledger credit.
    RetainedMemoryBudget::Reservation local_, shared_;
    std::optional<MovementController> snapshot_;
};
} // namespace rgn::motion_detail
