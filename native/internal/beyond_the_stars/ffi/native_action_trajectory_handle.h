#pragma once
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>

#include <memory>
struct BtsActionTrajectory {
    std::shared_ptr<const beyond_the_stars::NavigationActionTrajectory> value;
};
