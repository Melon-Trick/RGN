#pragma once
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_runtime.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

#include "swept_sphere_contract.h"
namespace composition_journey_test {
using namespace rgn;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Scenario {
    float scale;
    unsigned turn;
    bool reverse;
    std::size_t count;
};
class Journey {
    Scenario scenario_;
    NavigationEngine engine_;
    std::shared_ptr<NavigationReservations> table_;
    std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>> observed_;
    std::vector<Vec3> goals_;
    NavigationReservationRecoverySettings recovery_;
    auto identities() const {
        std::vector<decltype(engine_.status(observed_.front().agent).request)> values;
        values.reserve(observed_.size());
        for (const auto& member : observed_)
            values.push_back(engine_.status(member.agent).request);
        return values;
    }
    void refusePointBudget() {
        const auto metadata = table_->info();
        const auto requests = identities();
        const auto before = observed_;
        auto denied = recovery_;
        denied.points(3);
        const auto refused = engine_.navigateReservationCatalog(
            *table_,
            observed_,
            goals_,
            NavigationReservationRouteCatalogSettings{}.routes(1),
            denied);
        require(refused.catalog.recovery.status == PathStatus::budgetExceeded,
                "the explicit insufficient point grant refuses this complete composition");
        const auto after = table_->info();
        require(
            after.agents == metadata.agents && after.points == metadata.points
                && after.revision == metadata.revision && after.seconds == metadata.seconds
                && identities() == requests,
            "refused private candidates publish neither an occupation prefix nor new authority");
        for (std::size_t i = 0; i < observed_.size(); ++i) {
            const auto& first = before[i].observed;
            const auto& second = observed_[i].observed;
            require(first.position == second.position && first.velocity == second.velocity
                        && first.acceleration == second.acceleration
                        && first.forward == second.forward && first.up == second.up,
                    "refused preparation cannot apply a physical frame");
        }
        std::cout << "composition_refusal scale=" << scenario_.scale << " turn=" << scenario_.turn
                  << " reverse=" << scenario_.reverse << " count=" << scenario_.count
                  << " status=" << static_cast<unsigned>(refused.catalog.recovery.status) << '\n';
    }
    void buildGround() {
        const TriangleSoup floor(std::vector<Triangle>{{{-16, -16, 0}, {16, 16, 0}, {-16, 16, 0}},
                                                       {{-16, -16, 0}, {16, -16, 0}, {16, 16, 0}}});
        GroundBuildSettings build;
        build.agentRadius = .3F * scenario_.scale;
        build.agentHeight = .6F * scenario_.scale;
        build.cellSize = .15F * scenario_.scale;
        build.cellHeight = .05F * scenario_.scale;
        require(bool(engine_.buildGround(floor, {{-16, -16, -1}, {16, 16, 4}}, build)),
                "Ground bake matches the explicit scaled body");
    }
    void captureMembers() {
        const auto scale = scenario_.scale;
        for (std::size_t i = 0; i < observed_.size(); ++i) {
            const auto angle = static_cast<float>(i) * std::numbers::pi_v<float> / 3
                               + static_cast<float>(scenario_.turn) * std::numbers::pi_v<float> / 2;
            const auto end = angle + 17 * std::numbers::pi_v<float> / 18;
            const auto agent = engine_.agent([&](auto& value) {
                value.radius(.3F * scale)
                    .height(.6F * scale)
                    .speed(2 * scale)
                    .acceleration(4 * scale)
                    .deceleration(4 * scale)
                    .jerk(20 * scale)
                    .reservations(
                        NavigationReservationExecution{}.source(table_).owner(1, i + 1).body(
                            .3F * scale, {0, 0, .3F * scale}));
            });
            require(bool(agent), "native member configuration");
            observed_[i].agent = *agent;
            observed_[i].observed.position = {
                2 + 6 * scale * std::cos(angle), -1 + 6 * scale * std::sin(angle), 0};
            goals_[i] = {2 + 6 * scale * std::cos(end), -1 + 6 * scale * std::sin(end), 0};
        }
        if (scenario_.reverse) {
            std::ranges::reverse(observed_);
            std::ranges::reverse(goals_);
        }
    }
    void stage(std::span<const unsigned char> finished, std::span<NavigationEngineFrame> commands) {
        for (std::size_t i = 0; i < observed_.size(); ++i) {
            if (finished[i])
                continue;
            commands[i] =
                engine_.update(observed_[i].agent, observed_[i].observed, recovery_.timeStep);
            require(commands[i].movement.valid, "every controlled member receives a valid command");
        }
    }
    void apply(std::span<unsigned char> finished, std::span<const NavigationEngineFrame> commands) {
        for (std::size_t i = 0; i < observed_.size(); ++i) {
            if (finished[i])
                continue;
            auto& state = observed_[i].observed;
            const auto& movement = commands[i].movement;
            state.position += movement.desiredVelocity * recovery_.timeStep;
            state.velocity = movement.desiredVelocity;
            state.acceleration = movement.desiredAcceleration;
            state.forward = movement.desiredForward;
            state.up = movement.desiredUp;
            finished[i] =
                engine_.status(observed_[i].agent).state == NavigationEngineAgentState::succeeded;
        }
    }
    std::vector<Vec3> positions() const {
        std::vector<Vec3> values;
        values.reserve(observed_.size());
        for (const auto& member : observed_)
            values.push_back(member.observed.position);
        return values;
    }
    void trace(std::ostream& output, std::size_t frame) const {
        for (std::size_t i = 0; i < observed_.size(); ++i) {
            const auto p = observed_[i].observed.position;
            output << scenario_.scale << ',' << scenario_.turn << ',' << scenario_.reverse << ','
                   << scenario_.count << ',' << frame << ',' << i << ',' << p.x << ',' << p.y << ','
                   << p.z << ',' << goals_[i].x << ',' << goals_[i].y << ','
                   << .3F * scenario_.scale << ','
                   << static_cast<double>(frame) * static_cast<double>(recovery_.timeStep) << '\n';
        }
    }

public:
    explicit Journey(Scenario scenario)
        : scenario_(scenario),
          table_(std::make_shared<NavigationReservations>(NavigationReservationSettings{}
                                                              .agents(scenario.count)
                                                              .points(65536)
                                                              .delayStep(.125)
                                                              .delaySteps(128))),
          observed_(scenario.count), goals_(scenario.count),
          recovery_(NavigationReservationRecoverySettings{}
                        .cbs(NavigationReservationCbsSettings{}
                                 .search(NavigationReservationCbsSearchAlgorithm::boundedArrival)
                                 .factor(1.5)
                                 .expansions(100000))
                        .step(.03125F)
                        .steps(4096)
                        .points(65536)
                        .delay()
                        .margin(.05F * scenario.scale)) {
        buildGround();
        require(table_->advance(1, 0) == ReservationStatus::success, "common reservation clock");
        captureMembers();
    }
    void run(std::ostream& output) {
        // Two separately authorized public commands, not an implicit retry:
        // an insufficient point grant must publish nothing; the next command
        // explicitly supplies its own grant. Inherited work is tested separately.
        refusePointBudget();
        const auto admitted = engine_.navigateReservationCatalog(
            *table_,
            observed_,
            goals_,
            NavigationReservationRouteCatalogSettings{}.routes(1),
            recovery_);
        std::cout << "composition scale=" << scenario_.scale << " turn=" << scenario_.turn
                  << " reverse=" << scenario_.reverse << " count=" << scenario_.count
                  << " admission=" << static_cast<unsigned>(admitted.catalog.recovery.status)
                  << " routes=" << admitted.preparedRoutes
                  << " conflicts=" << admitted.catalog.metrics.conflictWitnesses << '\n';
        require(admitted.catalog.recovery.status == PathStatus::success,
                "complete composed admission");
        require(scenario_.count == 1 || admitted.catalog.metrics.conflictWitnesses > 0,
                "dense case has real native conflict witnesses");
        std::vector<unsigned char> finished(observed_.size());
        std::vector<NavigationEngineFrame> commands(observed_.size());
        require(table_->info().agents == scenario_.count,
                "successful admission publishes every member");
        const auto authority = identities();
        trace(output, 0);
        std::size_t frame{};
        for (; frame < recovery_.maximumSteps; ++frame) {
            require(table_->advance(
                        1, static_cast<double>(frame) * static_cast<double>(recovery_.timeStep))
                        == ReservationStatus::success,
                    "execution preserves admitted clock");
            const auto before = positions();
            stage(finished, commands);
            apply(finished, commands);
            for (std::size_t i = 0; i < observed_.size(); ++i)
                if (!finished[i])
                    require(engine_.status(observed_[i].agent).request == authority[i],
                            "an active body keeps its single admitted authority");
            require(motion_test::separatedSweeps(
                        before, positions(), static_cast<double>(.6F * scenario_.scale)),
                    "independent continuous sphere separation for the full host frame");
            trace(output, frame + 1);
            if (std::ranges::all_of(finished, [](unsigned char value) { return value != 0; }))
                break;
        }
        std::cout << "composition scale=" << scenario_.scale << " turn=" << scenario_.turn
                  << " reverse=" << scenario_.reverse << " count=" << scenario_.count
                  << " frames=" << frame << '\n';
        require(frame < recovery_.maximumSteps,
                "all admitted members arrive under fixture horizon");
    }
};
// Staged complete commands, one physical host application, then fresh full-state
// observation to the same Engine authority. No external physics atomicity claim.
inline void journeys() {
    std::ofstream output("composition-journey.csv");
    require(bool(output), "native measured journey trace opens");
    output << std::setprecision(9)
           << "scale,turn,reverse,count,frame,agent,x,y,z,goal_x,goal_y,radius,seconds\n";
    for (const float scale : {.5F, 1.F, 2.F})
        for (const unsigned turn : {0U, 1U})
            for (const bool reverse : {false, true})
                for (const std::size_t count : {1U, 6U})
                    Journey({scale, turn, reverse, count}).run(output);
    require(bool(output), "native measured journey trace completes");
}
} // namespace composition_journey_test
