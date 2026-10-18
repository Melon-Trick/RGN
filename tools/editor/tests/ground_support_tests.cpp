#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_constraint_execution.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <string_view>

#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/ground_motion.h>

#include "assertions.h"

namespace {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
class NavigationOracle final : public TrajectoryConstraint, public ConcurrentTrajectoryQueries {
public:
    bool concurrent{}, denied{};
    std::uint64_t revision{17};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::ground, 19, revision};
    }
    bool contains(Vec3 p) const override { return !denied && p.finite(); }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return contains(a) && contains(b) && radius >= 0;
    }
    bool concurrentTrajectoryQueries() const noexcept override { return concurrent; }
    float preferredRoom(Vec3 p, float radius, float horizon) const override {
        return p.x + 2 * p.y + 3 * p.z + radius + horizon;
    }
};
Vec3 place(Vec3 p, float scale, bool turn) {
    if (turn) p = {-p.y, p.x, p.z};
    return p * scale + Vec3{32, -16, 4};
}
std::array<Triangle, 4> geometry(float scale, bool turn) {
    const auto at = [&](Vec3 p) { return place(p, scale, turn); };
    return {{{at({-8,-8,-2}),at({8,-8,-2}),at({8,8,-2})},
             {at({-8,-8,-2}),at({8,8,-2}),at({-8,8,-2})},
             {at({3,-8,-1}),at({3,8,-1}),at({3,8,8})},
             {at({3,-8,-1}),at({3,8,8}),at({3,-8,8})}}};
}
bool variant(float scale, bool turn, BodyKind body, SmoothingMode mode, bool concurrent,
             bool enforceRelease) {
    ActorDefinition actor;
    actor.body = body;
    actor.profile.radius = .2F * scale;
    actor.profile.height = scale;
    auto navigation = std::make_shared<NavigationOracle>();
    navigation->concurrent = concurrent;
    const auto mesh = geometry(scale, turn);
    auto terrain = std::make_shared<BodyAudit>(mesh);
    const std::weak_ptr<NavigationOracle> weakNavigation = navigation;
    const std::weak_ptr<BodyAudit> weakTerrain = terrain;
    Path path;
    path.points = {{{place({-4,0,0},scale,turn)}},
                   {{place({-1,1,0},scale,turn)}},
                   {{place({1,0,0},scale,turn)}}};
    MotionPlanSettings settings;
    settings.smoothing.mode = mode;
    auto plan = MotionPlan::buildConstrained(path, navigation, 0, settings);
    require(plan.constraint() && (mode == SmoothingMode::linear || plan.trajectory()),
            "source navigation plan is valid before support capture");
    require(!makeGroundBodySupport(MotionPlan{}, actor, terrain)
                && !makeGroundBodySupport(plan, actor, {}), "absent support/audit is explicit");
    const std::weak_ptr<const Path> retired = plan.sharedPath();
    auto full = makeGroundBodySupport(plan, actor, terrain);
    require(bool(full), "body support composes both retained oracles");
    const auto stamp = full->stamp();
    actor.profile.radius *= 8;
    actor.profile.height *= 8;
    actor.body = body == BodyKind::box ? BodyKind::capsule : BodyKind::box;
    require(full->stamp() == stamp, "captured body/profile are independent of caller edits");
    plan = {};
    navigation.reset();
    terrain.reset();
    require(!weakNavigation.expired() && !weakTerrain.expired(),
            "live body support retains navigation and physical terrain independently");
    const auto* capability = dynamic_cast<const ConcurrentTrajectoryQueries*>(full.get());
    require(capability && capability->concurrentTrajectoryQueries() == concurrent,
            "concurrent capability is the conjunction of both underlying contracts");
    const auto a = place({-1,0,0},scale,turn), b = place({1,0,0},scale,turn);
    require(full->permitsSegment(a,b,0) && full->contains(a), "clear swept body remains valid");
    require(!full->permitsSegment(place({0,0,0},scale,turn),place({4,0,0},scale,turn),0),
            "full swept body oracle still refuses the physical wall");
    const auto expected = weakNavigation.lock()->preferredRoom(a,.1F,.5F);
    require(full->preferredRoom(a,.1F,.5F) == expected,
            "room scoring forwards the original point, radius and horizon");
    weakNavigation.lock()->denied = true;
    require(!full->permitsSegment(a,b,0), "navigation refusal cannot be bypassed by body audit");
    weakNavigation.lock()->denied = false;
    ++weakNavigation.lock()->revision;
    require(full->stamp() != stamp, "upstream revision changes remain visible");
    const bool retained = !retired.expired();
    std::cout << "variant," << scale << ',' << turn << ',' << static_cast<int>(body) << ','
              << static_cast<int>(mode) << ',' << concurrent << ',' << stamp.revision << ','
              << expected << ",retained=" << retained << '\n';
    full.reset();
    require(weakNavigation.expired() && weakTerrain.expired(),
            "last body support releases both oracles without a cycle");
    require(!enforceRelease || !retained, "body support must not retain source plan or fitted curve");
    return retained;
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 1 || (argc == 2 && std::string_view(argv[1]) == "--observe-retention"),
                "only the explicit historical observation mode is supported");
        std::size_t variants{}, retained{};
        for (const float scale : {.5F,1.F,2.F})
            for (const bool turn : {false,true})
                for (const auto body : {BodyKind::capsule,BodyKind::box})
                    for (const auto mode : {SmoothingMode::linear,SmoothingMode::cubicHermite,
                                            SmoothingMode::naturalCubicSpline})
                        for (const bool concurrent : {false,true}) {
                            retained += variant(scale,turn,body,mode,concurrent,argc == 1);
                            ++variants;
                        }
        std::cout << "variants=" << variants << " retained=" << retained << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
