#include <rgn/motion/trajectory/ground_trajectory_constraint.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>
#include <rgn/world/geometry/volume_segment_query.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <cmath>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Legacy final : public TrajectoryConstraint {
public:
    bool allow{};
    bool throws{};
    mutable unsigned calls{};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 1};
    }
    bool contains(Vec3) const override {
        return allow;
    }
    bool permitsSegment(Vec3, Vec3, float) const override {
        ++calls;
        if (throws)
            throw std::runtime_error("original source error");
        return allow;
    }
};
void legacy() {
    Legacy source;
    require(classifyTrajectorySegment(source, {}, {1, 0, 0}, 0)
                == TrajectorySegmentStatus::unclassifiedRefusal,
            "legacy false cannot authorize geometric retry");
    source.allow = true;
    require(classifyTrajectorySegment(source, {}, {1, 0, 0}, 0)
                == TrajectorySegmentStatus::permitted,
            "legacy whole-chord permission remains valid");
    const auto calls = source.calls;
    for (float invalid :
         {-1.F, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()})
        require(classifyTrajectorySegment(source, {}, {}, invalid)
                    == TrajectorySegmentStatus::invalidRequest,
                "invalid query is classified before invoking the host");
    require(source.calls == calls, "invalid queries invoke no callback");
    source.throws = true;
    try {
        static_cast<void>(classifyTrajectorySegment(source, {}, {}, 0));
    } catch (const std::runtime_error& e) {
        require(std::string_view(e.what()) == "original source error",
                "original exception preserved");
        return;
    }
    throw std::runtime_error("callback exception was swallowed");
}
void volume() {
    const auto world = Volume::empty({{-4, -4, -4}, {4, 4, 4}}, {.5F, 0});
    require(static_cast<bool>(world), "volume fixture");
    VolumeTrajectoryConstraint source(world.volume->immutableSnapshot());
    require(world_detail::classifyVolumeSegment(world.volume.get(), {}, {1, 0, 0}, .1F, 0)
                == TrajectorySegmentStatus::budgetExceeded,
            "zero advancement credits are not geometry");
    require(world_detail::classifyVolumeSegment(world.volume.get(), {}, {3, 0, 0}, .1F, 1)
                == TrajectorySegmentStatus::budgetExceeded,
            "one unfinished advancement is work exhaustion");
    for (const auto start : std::array{Vec3{}, Vec3{1, 1, 1}, Vec3{-1, -1, -1}})
        for (const auto end : std::array{Vec3{}, Vec3{2, 1, 0}, Vec3{8, 0, 0}})
            for (float radius : {0.F, .1F, .5F}) {
                const auto status = classifyTrajectorySegment(source, start, end, radius);
                require(source.permitsSegment(start, end, radius)
                            == (status == TrajectorySegmentStatus::permitted),
                        "same kernel must preserve boolean Volume permissions");
            }
    require(source.classifySegment({}, {8, 0, 0}, .1F) == TrajectorySegmentStatus::rejected,
            "outside the captured volume is a geometric refusal");
}
void ground() {
    auto mesh = std::make_shared<NavigationCorridorSnapshot>();
    mesh->domain = navigation_domains::ground;
    mesh->source = 17;
    mesh->revision = 3;
    mesh->vertices = {{-3, -3, 0}, {3, -3, 0}, {3, 3, 0}, {-3, 3, 0}};
    mesh->triangles = {{0, 1, 2}, {0, 2, 3}};
    mesh->cells.push_back({1, 0, 4, 4, 0, 2, false});
    GroundTrajectoryConstraint source(mesh, .1F, 16);
    require(source.valid(), "Ground fixture");
    for (float radius : {0.F, .025F, .05F})
        for (Vec3 end : {Vec3{1, 0, 0}, Vec3{4, 0, 0}, Vec3{0, 0, 1}}) {
            const auto result = classifyTrajectorySegment(source, {}, end, radius);
            require(source.permitsSegment({}, end, radius)
                        == (result == TrajectorySegmentStatus::permitted),
                    "same Ground certificate must preserve boolean permission");
            require(result == TrajectorySegmentStatus::permitted
                        || result == TrajectorySegmentStatus::rejected,
                    "immutable bounded Ground queries have classified geometry");
        }
}
} // namespace
int main() {
    try {
        legacy();
        volume();
        ground();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
