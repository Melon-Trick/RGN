#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>

#include <array>
#include <atomic>
#include <cmath>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>

#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/planning/core/navigation_query_policy.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"

using namespace beyond_the_stars;
namespace {
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
constexpr TrajectoryConstraintStamp stamp{navigation_domains::ground, 7, 1};
void snapshots() {
    NavigationCongestion value(NavigationCongestionSettings{}
                                   .appliesTo(CongestionScope::world)
                                   .capacity(2)
                                   .halfLife(1)
                                   .expiry(10)
                                   .hysteresis(0)
                                   .penalty(100));
    const NavigationCongestionObservation first{1, {{-1, -1, -1}, {1, 1, 1}}, 8, 0};
    const NavigationCongestionObservation second{2, {{2, -1, -1}, {4, 1, 1}}, 4, 0};
    std::array frame{second, first};
    require(value.collect(stamp, 0, frame), "complete unsorted frame accepted");
    auto rows = value.observations();
    require(rows.size() == 2 && rows[0].id == 1 && rows[1].id == 2, "stable canonical order");
    const auto captured = value.capture();
    frame[0].id = 1;
    require(!value.collect(stamp, 0, frame) && value.capture() == captured,
            "duplicate preserves publication");
    frame[0] = second;
    frame[1].seconds = 1;
    require(!value.collect(stamp, 0, frame) && value.capture() == captured,
            "mixed-time frame is atomic");
    const std::array oversized{first, second, first};
    require(!value.collect(stamp, 0, oversized) && value.capture() == captured,
            "capacity before publication");
    const NavigationCongestionObservation next{1, first.bounds, 4, 1};
    require(value.collect(stamp, 1, {&next, 1}), "advance and replace together");
    rows = value.observations();
    require(rows.size() == 1 && rows[0].pressure == 4,
            "missing identities removed, decay respected");
    require(!value.collect(stamp, 0, {}) && value.observations().size() == 1,
            "clock reversal preserves frame");
    require(value.collect({stamp.domain, stamp.source, 2}, 2, {}), "world edit clears traffic");
    require(value.empty() && !value.collect(stamp, 3, {}), "old generation refused");
    QueryPolicyContext context;
    context.operation = QueryPolicyOperation::traversalCost;
    context.domain = stamp.domain;
    context.source = stamp.source;
    context.revision = stamp.revision;
    require(std::isnan(captured->evaluate(context)),
            "world edit invalidates already captured costs");
}
void coherentReaders() {
    NavigationCongestion value(NavigationCongestionSettings{}.capacity(2));
    const std::array frame{NavigationCongestionObservation{1, {{0, 0, 0}, {1, 1, 1}}, 1, 0},
                           NavigationCongestionObservation{2, {{2, 0, 0}, {3, 1, 1}}, 1, 0}};
    std::atomic_bool stop{}, broken{};
    std::thread reader([&] {
        while (!stop.load()) {
            const auto rows = value.observations();
            if (!rows.empty() && (rows.size() != 2 || rows[0].id != 1 || rows[1].id != 2))
                broken = true;
        }
    });
    bool accepted = true;
    for (int i = 0; i < 1000; ++i) {
        accepted &= value.collect(stamp, 0, frame);
        accepted &= value.collect(stamp, 0, {});
    }
    stop = true;
    reader.join();
    require(accepted && !broken, "readers only see whole traffic frames");
}
void engineBodies() {
    NavigationEngine engine;
    auto traffic = std::make_shared<NavigationCongestion>(
        NavigationCongestionSettings{}.appliesTo(CongestionScope::world));
    auto agent = engine.agent([](auto& a) { a.radius(.5F); });
    require(agent.has_value(), "agent registered");
    require(engine.collectCongestion(traffic, stamp, 0) && traffic->empty(),
            "unobserved agents absent");
    MovementState state;
    state.position = {3, 4, 5};
    static_cast<void>(engine.update(*agent, state, .1F));
    require(engine.collectCongestion(traffic, stamp, 1, .5F, 3), "observed body collected");
    auto rows = traffic->observations();
    require(rows.size() == 1 && rows[0].bounds.min == Vec3{2, 3, 4} && rows[0].pressure == 3,
            "body padding and pressure");
    auto oldId = rows[0].id;
    require(!engine.collectCongestion(traffic, stamp, 2, -1, 3)
                && traffic->observations()[0].id == oldId,
            "invalid configuration preserves frame");
    require(engine.destroyAgent(*agent) && engine.collectCongestion(traffic, stamp, 2)
                && traffic->empty(),
            "destroyed body removed immediately");
    agent = engine.agent();
    require(agent.has_value(), "slot recycled");
    static_cast<void>(engine.update(*agent, state, .1F));
    require(engine.collectCongestion(traffic, stamp, 3) && traffic->observations()[0].id != oldId,
            "generation distinguishes recycled agent");
}
} // namespace
int main() {
    try {
        snapshots();
        coherentReaders();
        engineBodies();
        std::cout << "Traffic collection contracts passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
