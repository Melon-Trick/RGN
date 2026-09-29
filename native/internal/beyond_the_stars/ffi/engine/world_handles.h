#pragma once
#include <beyond_the_stars/engine/world/navigation_modifier_system.h>
#include <beyond_the_stars/engine/world/navigation_snapshot.h>
#include <beyond_the_stars/engine/world/volume_registry.h>

#include <memory>

struct BtsNavigationModifiers {
    std::shared_ptr<beyond_the_stars::NavigationModifierSystem> value;
};

struct BtsNavigationWorld {
    std::shared_ptr<beyond_the_stars::VolumeRegistry> value{
        std::make_shared<beyond_the_stars::VolumeRegistry>()};
};

struct BtsNavigationSnapshot {
    std::shared_ptr<const beyond_the_stars::NavigationSnapshot> value;
};
