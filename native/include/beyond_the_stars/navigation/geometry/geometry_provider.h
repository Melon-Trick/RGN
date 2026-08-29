#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <functional>

namespace beyond_the_stars {

class GeometryProvider {
public:
    virtual ~GeometryProvider() = default;
    virtual void forEachTriangle(
        const std::function<void(const Triangle&)>& visitor) const = 0;
};

} // namespace beyond_the_stars
