#include <beyond_the_stars/navigation/navigation.h>

#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}
} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    Path path;
    path.points = {
        {{0.0F, 0.0F, 0.0F}}, {{2.0F, 0.0F, 0.0F}}, {{2.0F, 2.0F, 0.0F}}, {{4.0F, 2.0F, 0.0F}}};

    NavigationPathFollower follower({0.2F, 1.0F, 3.0F, 4.0F, 2.0F});
    ok &= require(follower.setPath(path), "finite paths must be accepted");
    const auto initial = follower.follow({0.0F, 0.0F, 0.0F}, {}, 0.1F);
    ok &= require(initial.valid && !initial.reachedPathEnd && initial.velocity.x > 0.0F
                      && initial.velocity.length() <= 0.401F && initial.direction.x > 0.99F
                      && initial.speed > 0.0F && initial.acceleration.length() <= 4.001F
                      && initial.remainingDistance > 0.0F
                      && distance(initial.target, {1.0F, 0.0F, 0.0F}) < 0.001F,
                  "path following must accelerate toward the next waypoint within budget");
    ok &= require(follower.cursor() == 1, "path following must consume a reached first waypoint");

    const auto corner = follower.follow({1.95F, 0.0F, 0.0F}, {2.0F, 0.0F, 0.0F}, 0.25F);
    ok &= require(corner.valid && corner.pathPointIndex >= 2 && corner.velocity.finite(),
                  "look-ahead must steer continuously through path corners");
    const auto ending = follower.follow({3.5F, 2.0F, 0.0F}, {2.0F, 0.0F, 0.0F}, 0.1F);
    ok &= require(ending.valid && ending.velocity.length() < 2.0F,
                  "path following must decelerate near the endpoint");
    const auto arrived = follower.follow({4.0F, 2.0F, 0.0F}, {}, 0.1F);
    ok &= require(arrived.valid && arrived.reachedPathEnd && arrived.velocity == Vec3{},
                  "path following must stop deterministically at the endpoint");

    Path invalid = path;
    invalid.points[1].position.x = std::numeric_limits<float>::quiet_NaN();
    ok &= require(!follower.setPath(std::move(invalid)),
                  "non-finite paths must be rejected without replacing the active path");
    ok &= require(!follower.follow({}, {}, 0.0F).valid,
                  "non-positive frame durations must be rejected");

    Path speedLimited;
    speedLimited.points = {{{0.0F, 0.0F, 0.0F}}, {{2.0F, 0.0F, 0.0F}}};
    speedLimited.points[1].recommendedSpeed = 0.5F;
    NavigationPathFollower trajectoryFollower({0.2F, 1.0F, 3.0F, 4.0F, 2.0F});
    ok &= require(trajectoryFollower.setPath(speedLimited)
                      && trajectoryFollower.follow({}, {}, 1.0F).speed <= 0.501F,
                  "the follower must honor curvature/clearance trajectory speed limits");

    follower.clear();
    auto shared = std::make_shared<const Path>(path);
    std::weak_ptr<const Path> lifetime = shared;
    ok &= require(follower.setSharedPath(shared) && &follower.path() == shared.get()
                      && follower.path().points.data() == shared->points.data(),
                  "shared following must retain the source buffers without copying them");
    const auto sharedInitial = follower.follow({}, {}, 0.1F);
    ok &= require(sharedInitial.valid && sharedInitial.target == initial.target
                      && sharedInitial.velocity == initial.velocity
                      && sharedInitial.remainingDistance == initial.remainingDistance
                      && sharedInitial.pathPointIndex == initial.pathPointIndex,
                  "shared and value-owned paths must produce identical follow commands");
    NavigationPathFollower independent({0.2F, 1.0F, 3.0F, 4.0F, 2.0F});
    ok &= require(independent.setSharedPath(shared), "followers may share immutable source data");
    static_cast<void>(follower.follow({1.95F, 0, 0}, {}, 0.25F));
    const auto savedCursor = follower.cursor();
    auto invalidShared = std::make_shared<Path>(path);
    invalidShared->points[1].recommendedSpeed = -1;
    ok &= require(!follower.setSharedPath(nullptr) && !follower.setSharedPath(invalidShared)
                      && follower.cursor() == savedCursor && &follower.path() == shared.get()
                      && independent.cursor() == 0,
                  "invalid shared replacement must preserve source/cursor and other trackers");
    shared.reset();
    follower.clear();
    ok &= require(!lifetime.expired() && independent.follow({}, {}, 0.1F).valid,
                  "one tracker may outlive the source facade and the other tracker");
    independent.clear();
    ok &= require(lifetime.expired(), "last tracker must release its shared path owner");
    ok &= require(!follower.hasPath() && !follower.follow({}, {}, 0.1F).valid,
                  "cleared followers must remain inert");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
