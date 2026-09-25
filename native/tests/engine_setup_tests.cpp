#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_playback.h>
#include <beyond_the_stars/planning/incremental/navigation_domain_routes.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "beyond_the_stars/engine/configuration/navigation_link_setup.h"
#include "beyond_the_stars/engine/navigation_engine_settings.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/models/navigation_support_state.h"
#include "beyond_the_stars/motion/trajectory/smoothing_mode.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_domain_route.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"

namespace {
using namespace beyond_the_stars;

void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

class Collision final : public TrajectoryConstraint {
public:
    mutable int sweeps{};
    bool blocked{};
    [[nodiscard]] TrajectoryConstraintStamp stamp() const override {
        return {};
    }
    [[nodiscard]] bool contains(Vec3 point) const override {
        return point.finite();
    }
    [[nodiscard]] bool permitsSegment(Vec3, Vec3, float radius) const override {
        ++sweeps;
        return !blocked && radius == .2F;
    }
};

template <typename T>
concept AcceptsTemporaryCollision =
    requires(NavigationLinkSetup& setup) { setup.collision(T{}, .2F); };
static_assert(!AcceptsTemporaryCollision<Collision>);

void factories() {
    NavigationEngine engine;
    TriangleSoup empty;
    const auto left =
        engine.volume(empty, {{0, 0, 0}, {4, 4, 4}}, [](auto& v) { v.voxelSize(.5F); });
    const auto right =
        engine.volume(empty, {{6, 0, 0}, {10, 4, 4}}, [](auto& v) { v.voxelSize(.5F); });
    check(left && right, "volume callbacks must publish regions");
    check(!engine.agent([](auto& a) { a.radius(-1); }), "invalid agent must be refused");
    check(engine.agentCount() == 0, "invalid agent published a handle");
    try {
        static_cast<void>(
            engine.agent([](auto&) { throw std::logic_error("agent setup aborted"); }));
        check(false, "throwing callback swallowed");
    } catch (const std::logic_error& error) {
        check(std::string_view(error.what()) == "agent setup aborted" && engine.agentCount() == 0,
              "callback must propagate before publication");
    }
    const auto agent =
        engine.agent([](auto& a) { a.radius(.2F).height(1).speed(3).flight().flight(); });
    check(agent.has_value(), "fluent agent must be created");
    check(static_cast<bool>(engine.navigate(*agent, {1, 1, 1}, {3, 3, 1})),
          "fluent volume route missing");
    check(!engine.agent([](auto& a) { a.smoothing([](auto& s) { s.iterations(65); }); }),
          "invalid smoothing callback must be rejected before publication");
    const auto comfortable = engine.agent([](auto& a) {
        a.radius(.2F)
            .height(1)
            .flight()
            .smoothing([](auto& s) {
                s.curve(SmoothingCurve::centripetalCatmullRom)
                    .optimizer(SmoothingOptimizer::gradientDescent)
                    .maximumKnotOffset(.5F)
                    .curvatureWeight(4);
            })
            .routing([](auto& r) {
                r.extraClearance(.1F).clearanceWeight(2).slopeWeight(1).actionWeight(3);
            });
    });
    check(comfortable && engine.navigate(*comfortable, {1, 1, 1}, {3, 3, 1}),
          "configured motion must reach the volume through Engine");
    const auto walker = engine.agent([](auto& a) { a.radius(.2F).height(1); });
    const auto revoked = engine.agent(
        [](auto& a) { a.radius(.2F).height(1).flight().domains({navigation_domains::ground}); });
    check(walker && revoked, "ground-only agents must still register");
    check(!engine.navigate(*walker, {1, 1, 1}, {3, 3, 1})
              && !engine.navigate(*revoked, {1, 1, 1}, {3, 3, 1}),
          "another agent's flight permission must never authorize a walker");
    check(!engine.connect(left.region, right.region, [](auto& c) { c.enabled(true); }),
          "missing endpoints must not become zero endpoints");
    Collision collision;
    const auto connect = [&]() {
        return engine.connect(left.region, right.region, [&](auto& c) {
            c.at({3, 1, 1}, {7, 1, 1})
                .bidirectional(true)
                .physics([](auto& p) {
                    p.motion(NavigationTransitionMotion::guided)
                        .maximumSpeed(5)
                        .guidePoints({{3, 1, 1}, {5, 1, 1}, {7, 1, 1}});
                })
                .collision(collision, .2F);
        });
    };
    const auto first = connect();
    check(first && collision.sweeps == 4, "guided setup must call native whole-rail validation");
    collision.blocked = true;
    check(!connect(), "blocked guided link was published");
    collision.blocked = false;
    const auto second = connect();
    check(second && *second == *first + 1, "rejected link changed publication identity");
    try {
        static_cast<void>(engine.volume(empty, {{0, 0, 0}, {4, 4, 4}}, [](auto&) {
            throw std::logic_error("world setup aborted");
        }));
        check(false, "throwing world callback swallowed");
    } catch (const std::logic_error& error) {
        check(std::string_view(error.what()) == "world setup aborted" && engine.regionCount() == 2,
              "throwing world setup published geometry");
    }
    check(!engine.volume(empty, {{0, 0, 0}, {4, 4, 4}}, [](auto& v) { v.voxelSize(-1); }),
          "invalid volume resolution accepted");
    TriangleSoup plane(std::vector<Triangle>{{{0, 0, 0}, {12, 0, 0}, {12, 12, 0}},
                                             {{0, 0, 0}, {12, 12, 0}, {0, 12, 0}}});
    NavigationEngine surfaces;
    check(static_cast<bool>(surfaces.surface(plane, [](auto& s) { s.edgeWeldTolerance(.001F); })),
          "surface configuration must publish");
#if defined(BEYONDTHESTARS_HAS_GROUND)
    NavigationEngine streams;
    check(static_cast<bool>(
              streams.groundStream(plane,
                                   {{-1, -1, -1}, {13, 13, 3}},
                                   [](auto& g) { g.agentRadius(.3F).maximumGeneratedLinks(0); })),
          "stream configuration must publish");
#endif
}

#if defined(BEYONDTHESTARS_HAS_GROUND)
void corpus(const std::filesystem::path& file) {
    auto mesh = bts_scene::readObj(file);
    std::size_t successes{}, compared{};
    for (int edited = 0; edited < 2; ++edited) {
        if (edited != 0) {
            for (auto& t : mesh.triangles) {
                t.a.z += .125F;
                t.b.z += .125F;
                t.c.z += .125F;
            }
            mesh.bounds.min.z += .125F;
            mesh.bounds.max.z += .125F;
        }
        TriangleSoup geometry(mesh.triangles);
        NavigationEngine direct, fluent;
        auto settings = NavigationGroundSettings{}.buildSettings();
        settings.agentRadius = .3F;
        settings.maximumGeneratedLinks = 0;
        const auto expected = direct.buildGround(geometry, mesh.bounds, settings);
        const auto actual = fluent.ground(geometry, mesh.bounds, [&](auto& g) {
            g.settings(settings).agentRadius(.3F).maximumGeneratedLinks(0);
        });
        check(expected && actual, "external Ground corpus build failed");
        NavigationAgentSettings agentSettings;
        agentSettings.body.radius = .3F;
        const auto a = direct.createAgent(agentSettings);
        const auto b = fluent.agent([&](auto& setup) { setup.settings(agentSettings); });
        check(a && b, "corpus agents missing");
        std::vector<std::shared_ptr<NavigationDomainRoutes>> retainedModes{nullptr};
        for (const auto algorithm :
             {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite})
            for (bool flow : {false, true})
                retainedModes.push_back(std::make_shared<NavigationDomainRoutes>(
                    NavigationIncrementalSettings{}.strategy(algorithm), flow));
        std::vector<Vec3> samples;
        for (const auto& t : mesh.triangles) {
            const auto center = (t.a + t.b + t.c) / 3.F;
            if (t.normal().z > .8F && (samples.empty() || distance(samples.back(), center) > 3.F))
                samples.push_back(center);
            if (samples.size() == 10)
                break;
        }
        check(samples.size() >= 2, "external corpus lacks sample floor triangles");
        for (std::size_t i = 1; i < samples.size(); ++i) {
            for (bool reverse : {false, true}) {
                const auto start = reverse ? samples[i] : samples[0];
                const auto goal = reverse ? samples[0] : samples[i];
                const auto oldResult = direct.navigate(*a, start, goal);
                for (const auto& retained : retainedModes) {
                    check(fluent.setRetainedRouting(*b, retained), "attach corpus routing mode");
                    const auto newResult = fluent.navigate(*b, start, goal);
                    check(oldResult.status == newResult.status
                              && oldResult.pathStatus == newResult.pathStatus,
                          "fluent configuration changed corpus verdict");
                    ++compared;
                    if (!oldResult)
                        continue;
                    const auto oldRoute = direct.route(*a);
                    const auto newRoute = fluent.route(*b);
                    check(oldRoute && newRoute, "corpus route payload missing");
                    check(oldRoute->path.points.size() == newRoute->path.points.size(),
                          "route size changed");
                    for (std::size_t p = 0; p < oldRoute->path.points.size(); ++p)
                        check(oldRoute->path.points[p].position
                                  == newRoute->path.points[p].position,
                              "fluent configuration changed an external route point");
                    check(oldRoute->path.length == newRoute->path.length
                              && oldRoute->path.cost == newRoute->path.cost,
                          "fluent configuration changed route metrics");
                    ++successes;
                    if (!retained) {
                        MovementState initial;
                        initial.position = oldRoute->path.points.front().position;
                        initial.support = NavigationSupportState::supported;
                        const auto timing =
                            NavigationMotionScheduleSettings{}.steps(1024).hold(.25);
                        const auto referenceSchedule =
                            direct.reservationTrajectory(*a, initial, timing);
                        auto playback = fluent.snapshotPlayback(*b);
                        check(static_cast<bool>(playback), "corpus playback snapshot");
                        const auto actualSchedule = playback->schedule(initial, timing);
                        if (referenceSchedule.status != actualSchedule.status)
                            std::cerr << file.filename() << " request=" << i
                                      << " reverse=" << reverse
                                      << " reference=" << static_cast<int>(referenceSchedule.status)
                                      << " actual=" << static_cast<int>(actualSchedule.status)
                                      << " steps=" << referenceSchedule.steps << '/'
                                      << actualSchedule.steps << '\n';
                        check(referenceSchedule.status == actualSchedule.status,
                              "composite prediction changed continuous corpus verdict");
                        check(referenceSchedule.points.size() == actualSchedule.points.size(),
                              "composite prediction changed continuous corpus schedule");
                        for (std::size_t tick = 0; tick < referenceSchedule.points.size(); ++tick)
                            check(referenceSchedule.points[tick].position
                                          == actualSchedule.points[tick].position
                                      && referenceSchedule.points[tick].seconds
                                             == actualSchedule.points[tick].seconds,
                                  "continuous corpus forecast diverged");
                    }
                }
            }
        }
    }
    check(successes > 0, "external comparison must include reachable routes");
    std::cout << file.filename() << ": " << compared << " comparisons, " << successes
              << " routes\n";
}
#endif
} // namespace

int main(int argc, char* argv[]) {
    try {
        factories();
#if defined(BEYONDTHESTARS_HAS_GROUND)
        check(argc == 2, "expected Recast fixture directory");
        for (const auto* name : {"dungeon.obj", "nav_test.obj", "undulating.obj"})
            corpus(std::filesystem::path(argv[1]) / name);
#else
        static_cast<void>(argc);
        static_cast<void>(argv);
#endif
        std::cout << "Callback setup contracts passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
