#pragma once
#include <rgn/motion/models/navigation_motion_model.h>

#include <memory>
struct RgnMotionModel {
    std::shared_ptr<const rgn::INavigationMotionModel> value;
};
