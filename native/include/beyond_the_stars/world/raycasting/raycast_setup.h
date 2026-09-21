#pragma once
#include <beyond_the_stars/world/raycasting/navigation_multi_chunk_cone_caster.h>
#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>

#include <utility>

namespace beyond_the_stars {
/// Fluent configuration of the native segment query.
class RaycastSetup final {
public:
    RaycastSetup(Vec3 start, Vec3 end) : value_{start, end} {}
    RaycastSetup& start(Vec3 v) {
        value_.start = v;
        return *this;
    }
    RaycastSetup& end(Vec3 v) {
        value_.end = v;
        return *this;
    }
    RaycastSetup& radius(float v) {
        value_.radius = v;
        return *this;
    }
    RaycastSetup& collectTraversal(bool v) {
        value_.collectTraversal = v;
        return *this;
    }
    [[nodiscard]] RaycastQuery settings() const {
        return value_;
    }

private:
    RaycastQuery value_;
};
template <class Configure>
[[nodiscard]] RaycastQuery raycastQuery(Vec3 start, Vec3 end, Configure&& configure) {
    RaycastSetup setup(start, end);
    std::forward<Configure>(configure)(setup);
    return setup.settings();
}

class ConeCastSetup final {
public:
    ConeCastSetup& origin(Vec3 v) {
        value_.cone.origin = v;
        return *this;
    }
    ConeCastSetup& direction(Vec3 v) {
        value_.cone.direction = v;
        return *this;
    }
    ConeCastSetup& length(float v) {
        value_.cone.length = v;
        return *this;
    }
    ConeCastSetup& halfAngleRadians(float v) {
        value_.cone.halfAngleRadians = v;
        return *this;
    }
    ConeCastSetup& maximumResults(std::size_t v) {
        value_.maximumResults = v;
        return *this;
    }
    [[nodiscard]] ConeCastQuery settings() const {
        return value_;
    }

private:
    ConeCastQuery value_;
};
template <class Configure>
[[nodiscard]] ConeCastQuery coneCastQuery(Configure&& configure) {
    ConeCastSetup setup;
    std::forward<Configure>(configure)(setup);
    return setup.settings();
}
} // namespace beyond_the_stars
