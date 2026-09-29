#pragma once
#include <beyond_the_stars/motion/models/navigation_motion_model.h>

#include <memory>
struct BtsMotionModel {
    std::shared_ptr<const beyond_the_stars::INavigationMotionModel> value;
};
