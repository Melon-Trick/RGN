#pragma once
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>

#include <optional>
#include <type_traits>
#include <utility>

namespace rgn::motion_detail {
/// Private controller preparation/publication boundary. The owning feature
/// validates geometry, lifecycle and admission; these primitives select no policy.
struct ControllerPreparationAccess {
    // Prepared one-shot clear of THIS unmoved controller. Construct before the
    // feature's commit, with no mutation; do not mutate/reenter/replace the owner
    // while bound. Abandonment changes nothing. publish() resets tracking exactly
    // like clear(), keeping profile/settings/final-destination semantics, but
    // retires geometry until this scope dies AFTER feature publication.
    // O(1) own preparation/publication time and fixed stack storage, no geometry
    // copy, allocation, query or reclamation in publish(). Payload destruction
    // and existing byte leases/refcounts retain their own costs and lifetimes;
    // releasing them never refunds work. No speed/memory gain is claimed.
    class ClearPublication final {
    public:
        explicit ClearPublication(MovementController& owner)
            : owner_(owner), follower_(owner.follower_.settings()) {}
        ~ClearPublication() = default;
        ClearPublication(const ClearPublication&) = delete;
        ClearPublication& operator=(const ClearPublication&) = delete;
        ClearPublication(ClearPublication&&) = delete;
        ClearPublication& operator=(ClearPublication&&) = delete;
        // Pure projection of clear's existing progress reset; no literal copy
        // of monitor semantics and no live cursor mutation/allocation/query.
        [[nodiscard]] NavigationProgressSnapshot progressAfterClear() const noexcept {
            auto progress = owner_.progressMonitor_;
            progress.reset();
            return progress.snapshot();
        }
        [[nodiscard]] bool publish() noexcept {
            if (std::exchange(published_, true))
                return false;
            static_assert(std::is_nothrow_swappable_v<NavigationPathFollower>);
            static_assert(std::is_nothrow_swappable_v<std::optional<NavigationTrajectory>>);
            static_assert(std::is_nothrow_swappable_v<std::optional<MotionPlan>>);
            using std::swap;
            swap(owner_.follower_, follower_);
            swap(owner_.trajectory_, trajectory_);
            swap(owner_.motionPlan_, plan_);
            owner_.clear(); // Now empty: resets scalar tracking without reclamation.
            return true;
        }

    private:
        MovementController& owner_;
        NavigationPathFollower follower_;
        std::optional<NavigationTrajectory> trajectory_;
        std::optional<MotionPlan> plan_;
        bool published_{};
    };
    /// The remaining operations are for exclusive unpublished snapshots only.
    /// They change neither cursors nor progress/braking; support is trial-scoped.
    /// O(1) pure configuration observation for pre-callback admitted capture.
    /// No route/progress, identifiers, allocation or host oracle is accessed.
    static MovementControllerSettings settings(const MovementController& controller) noexcept {
        return controller.settings_;
    }
    static void mode(MovementController& controller, MovementPredictionMode mode) noexcept {
        controller.settings_.predictionMode = mode;
    }
    static void observe(MovementController& controller, MotionPlan view) noexcept {
        controller.motionPlan_ = std::move(view);
    }
};
} // namespace rgn::motion_detail
