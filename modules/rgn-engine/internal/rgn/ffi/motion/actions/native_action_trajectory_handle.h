#pragma once
#include <rgn/motion/actions/navigation_action_trajectory.h>

#include <memory>
struct RgnActionTrajectory {
    std::shared_ptr<const rgn::NavigationActionTrajectory> value;
};
