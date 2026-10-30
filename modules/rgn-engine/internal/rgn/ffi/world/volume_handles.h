#pragma once
#include <rgn/world/volume/volume.h>

#include <memory>

struct RgnSpatialQueries {
    std::shared_ptr<const rgn::Volume> value;
};

struct RgnNavigationVolume {
    std::shared_ptr<rgn::Volume> value;
};
