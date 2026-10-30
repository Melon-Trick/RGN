#pragma once
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/plugin_api.h>

#include <memory>
#include <string>

namespace rgn::plugin_detail {
RgnMotionState convert(const NavigationMotionState&) noexcept;
RgnMotionControl convert(const NavigationMotionControl&) noexcept;
RgnMotionEnvironment convert(const NavigationMotionEnvironment&) noexcept;
NavigationMotionState convert(const RgnMotionState&) noexcept;
NavigationMotionControl convert(const RgnMotionControl&) noexcept;
NavigationMotionEnvironment convert(const RgnMotionEnvironment&) noexcept;
RgnMotionStep convert(const NavigationMotionStep&) noexcept;
std::shared_ptr<const INavigationMotionModel>
    makeMotionModel(RgnPluginMotionModelDescriptor, std::string, std::shared_ptr<const void>);
} // namespace rgn::plugin_detail
