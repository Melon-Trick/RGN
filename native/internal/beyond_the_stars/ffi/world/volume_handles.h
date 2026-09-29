#pragma once
#include <beyond_the_stars/world/volume/volume.h>

#include <memory>

struct BtsSpatialQueries {
    std::shared_ptr<const beyond_the_stars::Volume> value;
};

struct BtsNavigationVolume {
    std::shared_ptr<beyond_the_stars::Volume> value;
};
