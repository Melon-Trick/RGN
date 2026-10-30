#pragma once
#include <rgn/motion/trajectory/motion_plan.h>

#include <memory>
#include <vector>
namespace rgn_editor {
struct MotionPreview {
    std::vector<std::vector<rgn::Vec3>> spans;
    float length{}, maximumCurvature{}, bendingEnergy{};
    bool truncated{};
    [[nodiscard]] std::size_t bytes() const;
};
/// Bounded sampling of the actual retained native plan, never a second smoother.
std::shared_ptr<const MotionPreview> captureMotionPreview(const rgn::MotionPlan* plan);
/// Same native-plan preview with identifier-independent payload admission.
/// The alias retains its lease until the last UI/timeline view is released.
/// Supports one curved segment or a discrete plan, as stationary preparation.
std::shared_ptr<const MotionPreview>
captureMotionPreview(const rgn::MotionPlan* source,
                     const std::shared_ptr<rgn::RetainedMemoryBudget>& budget);
} // namespace rgn_editor
