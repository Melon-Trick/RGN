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
} // namespace rgn_editor
