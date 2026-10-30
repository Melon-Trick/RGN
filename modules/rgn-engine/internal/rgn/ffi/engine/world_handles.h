#pragma once
#include <rgn/engine/world/navigation_modifier_system.h>
#include <rgn/engine/world/navigation_snapshot.h>
#include <rgn/engine/world/volume_registry.h>

#include <memory>

struct RgnNavigationModifiers {
    std::shared_ptr<rgn::NavigationModifierSystem> value;
};

struct RgnNavigationWorld {
    std::shared_ptr<rgn::VolumeRegistry> value{std::make_shared<rgn::VolumeRegistry>()};
};

struct RgnNavigationSnapshot {
    std::shared_ptr<const rgn::NavigationSnapshot> value;
};
