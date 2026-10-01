#include <beyond_the_stars/framework/memory/retained_memory_budget.h>
#include <beyond_the_stars/motion/control/moving_deformation_candidates.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>
using namespace beyond_the_stars;
using namespace beyond_the_stars::moving_formation_detail;
namespace {
class FreeTerrain final : public TrajectoryConstraint {
public:
    bool planar{};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 0};
    }
    bool contains(Vec3 p) const override {
        return p.finite() && (!planar || p.z == 0);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float) const override {
        return contains(a) && contains(b);
    }
};
void require(bool ok, const char* reason) {
    if (!ok)
        throw std::runtime_error(reason);
}
double clearance(Vec3 a, Vec3 b, Vec3 qa, Vec3 qb) {
    std::array<double, 3> r{
        double(a.x) - double(b.x), double(a.y) - double(b.y), double(a.z) - double(b.z)};
    const std::array<double, 3> d{double(qa.x) - double(a.x) - double(qb.x) + double(b.x),
                                  double(qa.y) - double(a.y) - double(qb.y) + double(b.y),
                                  double(qa.z) - double(a.z) - double(qb.z) + double(b.z)};
    double squared{}, dot{};
    for (std::size_t i = 0; i < 3; ++i) {
        squared += d[i] * d[i];
        dot += r[i] * d[i];
    }
    const double t = squared > 0 ? std::clamp(-dot / squared, 0., 1.) : 0.;
    for (std::size_t i = 0; i < 3; ++i)
        r[i] += t * d[i];
    return std::hypot(r[0], r[1], r[2]);
}
void layeredSupport() {
    using namespace deformation_detail;
    NavigationMovingFormationSettings settings;
    QueryControl execution;
    auto terrain = std::make_shared<FreeTerrain>();
    std::vector<NavigationMovingFormationAgent> agents(2);
    for (auto& agent : agents) {
        agent.terrain = terrain;
        agent.reservationRadius = .2F;
    }
    Work work{settings, execution, agents, NavigationMovingFormationResult{}, {}};
    for (const auto& agent : agents)
        work.stamps.push_back(agent.terrain->stamp());
    const NavigationTransform frame;
    const std::array from{Vec3{-1, 0, 0}, Vec3{1, 0, 0}};
    const std::array to{from[1], from[0]};
    const std::array<Vec3, 2> offsets{};
    const DeformationInput input{work, from, to, offsets, &frame};
    require(certify(input, direct(input)) == Certificate::separation, "planar swap collides");
    for (const auto builder : {liftedDirect,
                               liftedTransverse,
                               liftedLongitudinal,
                               loweredDirect,
                               loweredTransverse,
                               loweredLongitudinal}) {
        terrain->planar = false;
        const auto candidate = builder(input);
        require(certify(input, candidate) == Certificate::accepted,
                "layered swap uses collision-free altitude separation");
        terrain->planar = true;
        require(certify(input, candidate) == Certificate::terrain,
                "surface support cannot acquire unsupported vertical movement");
    }
}
std::size_t retained(const SharedBudgetVector<DeformationSpan>& value) {
    std::size_t bytes = value.capacity() * sizeof(DeformationSpan);
    for (const auto& span : value) {
        bytes += span.knots.capacity() * sizeof(OffsetTargets)
                 + span.progress.capacity() * sizeof(double);
        for (const auto& knot : span.knots)
            bytes += knot.capacity() * sizeof(Vec3);
    }
    return bytes;
}
void geometry(std::size_t count, std::size_t columns, float radius, float spacing) {
    NavigationMovingFormationSettings settings;
    settings.formation.separation(spacing);
    auto budget = std::make_shared<RetainedMemoryBudget>(1024 * 1024);
    QueryControl control;
    control.memoryBudget = budget;
    std::vector<NavigationMovingFormationAgent> agents(count);
    for (auto& agent : agents) {
        agent.reservationRadius = radius;
        agent.terrain = std::make_shared<FreeTerrain>();
    }
    const auto layout = [&](std::size_t width) {
        return generateFormationLayout(count,
                                       radius,
                                       {},
                                       NavigationFormationSettings{}
                                           .layout(NavigationFormationShape::grid)
                                           .gridColumns(width)
                                           .separation(spacing));
    };
    const auto initial = layout(4), final = layout(columns);
    {
        Work work{settings,
                  control,
                  agents,
                  NavigationMovingFormationResult{budget.get()},
                  SharedBudgetVector<TrajectoryConstraintStamp>{
                      SharedBudgetAllocator<TrajectoryConstraintStamp>{budget.get()}}};
        for (const auto& agent : agents)
            work.stamps.push_back(agent.terrain->stamp());
        auto targets = work.storage<OffsetTargets>();
        for (const auto* layoutResult : {&initial, &final}) {
            auto points = work.storage<Vec3>();
            for (const auto& slot : layoutResult->slots)
                points.push_back(slot.position);
            targets.push_back(std::move(points));
        }
        const std::array frames{NavigationTransform{}, NavigationTransform{}};
        const auto baseline = budget->used();
        {
            auto offsets = work.storage<Vec3>(count);
            const DeformationInput input{
                work, targets.front(), targets.back(), offsets, &frames.front()};
            for (const auto builder : deformation_detail::candidates()) {
                auto proposal = builder(input);
                if (proposal.knots.empty())
                    continue;
                require(proposal.knots.front() == targets.front()
                            && proposal.knots.back() == targets.back(),
                        "all candidate implementations preserve identity and endpoints");
                const auto certificate = deformation_detail::certify(input, proposal);
                if (certificate != deformation_detail::Certificate::accepted)
                    continue;
                deformation_detail::parameterize(input, proposal);
                for (std::size_t k = 1; k < proposal.knots.size(); ++k)
                    for (std::size_t a = 0; a < count; ++a)
                        for (std::size_t b = a + 1; b < count; ++b)
                            require(clearance(proposal.knots[k - 1][a],
                                              proposal.knots[k - 1][b],
                                              proposal.knots[k][a],
                                              proposal.knots[k][b])
                                        > 2 * double(radius),
                                    "every certified candidate satisfies independent separation");
            }
        }
        require(budget->used() == baseline, "all candidate proposal scratch released");
        {
            auto result = prepareDeformations(work, frames, targets);
            require(budget->used() == baseline + retained(result),
                    "every surviving nested allocation stays charged");
            const auto& span = result.front();
            require(span.knots.front() == targets.front() && span.knots.back() == targets.back(),
                    "stable assigned endpoints");
            double minimum = 1000;
            for (std::size_t k = 1; k < span.knots.size(); ++k)
                for (std::size_t a = 0; a < count; ++a)
                    for (std::size_t b = a + 1; b < count; ++b)
                        minimum = std::min(minimum,
                                           clearance(span.knots[k - 1][a],
                                                     span.knots[k - 1][b],
                                                     span.knots[k][a],
                                                     span.knots[k][b]));
            require(minimum > 2 * double(radius), "independent continuous pair oracle");
            auto moved = std::move(result);
            require(budget->used() == baseline + retained(moved),
                    "move construction retains ledger");
            SharedBudgetVector<DeformationSpan> swapped;
            swapped.swap(moved);
            require(budget->used() == baseline + retained(swapped), "swap propagates nested owner");
            auto remaining = budget->tryReserve(budget->maximum() - budget->used());
            require(bool(remaining), "exact remaining budget admitted");
            bool refused = false;
            try {
                auto denied = prepareDeformations(work, frames, targets);
                static_cast<void>(denied);
            } catch (const foundation_detail::MemoryBudgetExceeded&) {
                refused = true;
            }
            require(refused, "exhausted ledger refuses without publishing candidates");
            std::cout << count << " grid4->" << columns << " radius=" << radius
                      << " phases=" << swapped.front().knots.size() - 1 << " minimum=" << minimum
                      << " bytes=" << retained(swapped) << '\n';
        }
        require(budget->used() == baseline, "temporary results release all nested storage");
    }
    require(budget->used() == 0, "complete geometry transaction releases ledger");
}
void translatedBoundaryMotion() {
    for (float scale : {.01F, 1.F, 100.F})
        for (Vec3 forward : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{-1, 0, 0}}) {
            NavigationTransform origin;
            origin.translation = Vec3{13, -7, 2} * scale;
            origin.forward = forward;
            const Vec3 a{}, b = Vec3{3, 2, 0} * scale;
            const auto travel = origin.transformVector(Vec3{3, 0, 0} * scale);
            DeformationSpan span;
            span.targetFrame = origin;
            span.knots.push_back(OffsetTargets{a});
            span.knots.push_back(OffsetTargets{b});
            span.progress.push_back(0);
            span.progress.push_back(1);
            const auto mapped = [&](float phase) {
                auto frame = origin;
                frame.translation += travel * phase;
                return mapDeformation(a, b, span, 0, phase, frame, travel);
            };
            require(distance(mapped(0), origin.transformPoint(a)) < .00001F * scale
                        && distance(mapped(1), origin.transformPoint(b)) < .00001F * scale,
                    "translated staging preserves the same world endpoints");
            constexpr float h = .001F;
            require(distance((mapped(h) - mapped(0)) / h, travel) < .005F * scale
                        && distance((mapped(1) - mapped(1 - h)) / h, travel) < .005F * scale,
                    "translated staging retains centre velocity at both joins");
            Vec3 previous = mapped(0);
            for (int i = 1; i <= 100; ++i) {
                const auto next = mapped(static_cast<float>(i) / 100);
                const auto local = origin.inverseTransformPoint(next);
                require(next.finite() && local.x >= -.00001F * scale && local.x <= 3.00001F * scale
                            && local.y >= -.00001F * scale && local.y <= 2.00001F * scale,
                        "transformed interior samples stay inside this convex endpoint box");
                require(distance(previous, next) < .06F * scale,
                        "mapped translated trajectory has no sample jump");
                previous = next;
            }
        }
}
void numericalRefusals() {
    NavigationMovingFormationSettings settings;
    settings.maximumChecks = 1000;
    settings.fitting.maximumSamples = std::numeric_limits<std::size_t>::max();
    settings.fitting.maximumChordLength =
        std::ldexp(1.875F, -std::numeric_limits<std::size_t>::digits);
    const std::array<NavigationMovingFormationAgent, 1> agents{};
    QueryControl control;
    Work work{settings, control, agents, NavigationMovingFormationResult{}, {}};
    const std::array<Vec3, 1> from{}, to{Vec3{1, 0, 0}}, offset{};
    const DeformationInput input{work, from, to, offset};
    DeformationSpan candidate(work.storage<OffsetTargets>());
    for (Vec3 point : {Vec3{}, Vec3{1e38F, 0, 0}, Vec3{1e38F, 1, 0}}) {
        auto knot = work.storage<Vec3>();
        knot.push_back(point);
        candidate.knots.push_back(std::move(knot));
    }
    bool refused = false;
    try {
        deformation_detail::parameterize(input, candidate);
    } catch (const query_detail::QueryFailure& error) {
        refused = error.status == PathStatus::noPath;
    }
    require(refused, "lost cumulative phase increment is refused");
    candidate.progress = work.storage<double>();
    candidate.progress.push_back(0);
    candidate.progress.push_back(1);
    NavigationTrajectory centre;
    refused = false;
    try {
        static_cast<void>(deformation_detail::prefilter(input, candidate, centre, {}, {}, 0));
    } catch (const query_detail::QueryFailure& error) {
        refused = error.status == PathStatus::budgetExceeded;
    }
    require(refused && work.result.checks < 20,
            "sample count at size_t boundary is refused before conversion or iteration");
}

} // namespace
int main() {
    try {
        numericalRefusals();
        layeredSupport();
        translatedBoundaryMotion();
        for (auto count : {8U, 16U})
            for (auto columns : {3U, 2U, 1U}) {
                geometry(count, columns, .2F, .5F);
                geometry(count, columns, .35F, .75F);
            }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
