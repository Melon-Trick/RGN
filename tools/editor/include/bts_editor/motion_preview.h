#pragma once
#include <beyond_the_stars/motion/trajectory/motion_plan.h>

#include <memory>
#include <vector>
namespace bts_editor {
struct MotionPreview {
    std::vector<std::vector<beyond_the_stars::Vec3>> spans;
    float length{}, maximumCurvature{}, bendingEnergy{};
    bool truncated{};
    [[nodiscard]] std::size_t bytes() const;
};
/// Bounded sampling of the actual retained native plan, never a second smoother.
std::shared_ptr<const MotionPreview> captureMotionPreview(const beyond_the_stars::MotionPlan* plan);
} // namespace bts_editor
