#pragma once
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/plugin_api.h>

#include <memory>
#include <string>

namespace beyond_the_stars::plugin_detail {
BtsMotionState convert(const NavigationMotionState&) noexcept;
BtsMotionControl convert(const NavigationMotionControl&) noexcept;
BtsMotionEnvironment convert(const NavigationMotionEnvironment&) noexcept;
NavigationMotionState convert(const BtsMotionState&) noexcept;
NavigationMotionControl convert(const BtsMotionControl&) noexcept;
NavigationMotionEnvironment convert(const BtsMotionEnvironment&) noexcept;
BtsMotionStep convert(const NavigationMotionStep&) noexcept;
std::shared_ptr<const INavigationMotionModel>
    makeMotionModel(BtsPluginMotionModelDescriptor, std::string, std::shared_ptr<const void>);
} // namespace beyond_the_stars::plugin_detail
