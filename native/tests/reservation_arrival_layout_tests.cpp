#include <rgn/engine/session/reservation_route_candidates.h>
#include <rgn/navigation/foundation/navigation_domain.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rgn;
using namespace rgn::engine_detail;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
class OpenGround final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::ground, 1, 1};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return a.finite() && b.finite() && std::isfinite(radius) && radius >= 0;
    }
};
MotionPlan plan() {
    Path path;
    path.points.resize(2);
    path.points.back().position = {4, 0, 0};
    return MotionPlan::buildConstrained(path, std::make_shared<OpenGround>(), .3F);
}
void layouts(const MotionPlan& source) {
    std::size_t proposals{};
    for (const auto scale : {.5F, 1.F, 4.F})
        for (const auto up : {Vec3{0, 0, 1}, Vec3{0, 1, 0}, Vec3{1, 0, 0}})
            for (const auto shift : {Vec3{}, Vec3{48, -24, 16}})
                for (const auto count : {4U, 8U, 16U, 64U}) {
                    std::vector<ReservationRouteOccupant> bodies;
                    for (std::size_t i = 0; i < count; ++i) {
                        const float at = static_cast<float>(i);
                        bodies.push_back({{at * scale, at * at * scale, at * scale},
                                          shift,
                                          {},
                                          (.2F + static_cast<float>(i % 3) * .05F) * scale,
                                          up,
                                          32 * scale,
                                          .1F * scale});
                    }
                    const auto settings = NavigationReservationRouteCatalogSettings{}.strategy(
                        NavigationReservationRouteAlgorithm::arrivalSubregions);
                    RetainedMemoryBudget budget(1);
                    std::optional<QueryOptions> capture;
                    std::vector<NavigationReservationDestination> targets;
                    for (std::size_t i = 0; i < bodies.size(); ++i) {
                        const auto result = prepareReservationRouteCandidate({source,
                                                                              {},
                                                                              bodies,
                                                                              i,
                                                                              1,
                                                                              settings,
                                                                              .05F * scale,
                                                                              budget,
                                                                              nullptr,
                                                                              capture});
                        require(result.status == PathStatus::success && result.query
                                    && result.arrival,
                                "supported native subset proposal");
                        require(reservationArrivalSubsetFits(
                                    {bodies[i].goal, bodies[i].arrivalTolerance}, *result.arrival),
                                "subset remains inside request");
                        targets.push_back(*result.arrival);
                        ++proposals;
                    }
                    require(!capture && budget.used() == 0,
                            "subset proposals allocate no retained capture");
                    for (std::size_t i = 0; i < bodies.size(); ++i)
                        for (std::size_t j = 0; j < i; ++j)
                            require(
                                distance(targets[i].position, targets[j].position) + .00001F * scale
                                    >= bodies[i].radius + bodies[j].radius + targets[i].tolerance
                                           + targets[j].tolerance + .1F * scale,
                                "all subset stops retain pair body and tracking clearance");
                    std::ranges::reverse(bodies);
                    for (std::size_t i = 0; i < bodies.size(); ++i) {
                        const auto result = prepareReservationRouteCandidate({source,
                                                                              {},
                                                                              bodies,
                                                                              i,
                                                                              1,
                                                                              settings,
                                                                              .05F * scale,
                                                                              budget,
                                                                              nullptr,
                                                                              capture});
                        require(result.arrival
                                    && result.arrival->position
                                           == targets[bodies.size() - i - 1].position,
                                "permutation preserves geometric assignment");
                    }
                }
    std::cout << "subset proposals=" << proposals << '\n';
}
void refusals(const MotionPlan& source) {
    auto controllerSettings = MovementControllerSettings{}.arrivalRadius(3);
    require(makeReservationRouteController(source, {}, controllerSettings, .25F).has_value()
                && controllerSettings.arrivalTolerance == 3,
            "shared subset controller leaves borrowed public configuration unchanged");
    require(!makeReservationRouteController(source, {}, controllerSettings, 4),
            "execution precision cannot expand the requested arrival tolerance");

    auto settings = NavigationReservationRouteCatalogSettings{}.strategy(
        NavigationReservationRouteAlgorithm::arrivalSubregions);
    std::array bodies{
        ReservationRouteOccupant{{0, 0, 0}, {4, 0, 0}, {}, .3F, {0, 0, 1}, .01F, .25F}};
    RetainedMemoryBudget budget(1);
    std::optional<QueryOptions> capture;
    auto result = prepareReservationRouteCandidate(
        {source, {}, bodies, 0, 1, settings, 0, budget, nullptr, capture});
    require(result.status == PathStatus::noPath && !result.arrival,
            "infeasible precision never enlarges region");
    bodies[0].arrivalTolerance = 2;
    result = prepareReservationRouteCandidate(
        {source, {}, bodies, 0, 1, settings, 0, budget, nullptr, capture});
    require(result.arrival && result.arrival->position == bodies[0].goal,
            "unchanged geometric endpoint retains a distinct execution precision");
    result = prepareReservationRouteCandidate(
        {source, {}, bodies, 0, 2, settings, 0, budget, nullptr, capture});
    require(result.status == PathStatus::noPath,
            "rotations of the same subset consume no extra query");

    bodies[0].up = {};
    result = prepareReservationRouteCandidate(
        {source, {}, bodies, 0, 1, settings, 0, budget, nullptr, capture});
    require(result.status == PathStatus::invalidRequest, "invalid orientation refused explicitly");
    bodies[0].up = {0, 0, 1};
    bodies[0].goal.x = std::numeric_limits<float>::quiet_NaN();
    result = prepareReservationRouteCandidate(
        {source, {}, bodies, 0, 1, settings, 0, budget, nullptr, capture});
    require(result.status == PathStatus::invalidRequest,
            "nonfinite group goals cannot create an empty grid");
    require(!settings.routes(1).valid(), "subset mode requires an alternative slot");
    require(!makeReservationRouteCandidateQuery(source, {}, 1, settings.routes(4)),
            "query-only API cannot silently run a different algorithm");
    require(reservationArrivalSubsetFits({{0, 0, 0}, 1}, {{.75F, 0, 0}, .25F})
                && !reservationArrivalSubsetFits({{0, 0, 0}, 1}, {{.7501F, 0, 0}, .25F}),
            "closed subset boundary preserves request radius");
}
} // namespace
int main() {
    try {
        const auto source = plan();
        layouts(source);
        refusals(source);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
