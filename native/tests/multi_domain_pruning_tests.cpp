#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace {
using namespace rgn;
struct Frame {
    float scale{}, offset{};
    bool rotate{};
    Vec3 point(float x, float y = 0, float z = 0) const {
        const Vec3 q{x * scale, y * scale, z * scale};
        return rotate ? Vec3{offset - q.y, offset + q.x, offset + q.z}
                      : Vec3{offset + q.x, offset + q.y, offset + q.z};
    }
    Aabb bounds(float low, float high) const {
        const auto a = point(low, -1, -1), b = point(high, 1, 1);
        return {{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)},
                {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}};
    }
};
class FixtureProvider final : public INavigationProvider {
public:
    FixtureProvider(NavDomain domain,
                    Aabb bounds,
                    Vec3 start,
                    Vec3 dominated,
                    Vec3 good,
                    bool scalar,
                    bool refuse = false,
                    bool advance = false)
        : domain_(domain), bounds_(bounds), start_(start), dominated_(dominated), good_(good),
          scalar_(scalar), refuse_(refuse), advance_(advance) {}
    NavDomain domain() const noexcept override {
        return domain_;
    }
    bool valid() const noexcept override {
        return bounds_.valid();
    }
    Aabb bounds() const noexcept override {
        return bounds_;
    }
    std::uint64_t revision() const noexcept override {
        return revision_.load();
    }
    PathResult findPath(Vec3 from, Vec3 to, const QueryOptions& options) const override {
        if (from == start_ && to == dominated_)
            ++dominatedCalls;
        if (refuse_)
            return {PathStatus::budgetExceeded, {}, "required fixture estimate budget refused"};
        if (!bounds_.contains(from) || !bounds_.contains(to))
            return {PathStatus::noPath, {}, "outside fixture"};
        Path path;
        path.points = {{from}, {to}};
        path.length = distance(from, to);
        path.cost = path.length;
        if (options.policies.generic
            && (options.policies.generic->operations()
                & queryPolicyOperation(QueryPolicyOperation::traversalCost))) {
            QueryPolicyContext context{};
            context.domain = domain_;
            context.from = from;
            context.to = to;
            context.operation = QueryPolicyOperation::traversalCost;
            context.defaultValue = path.cost;
            path.cost = options.policies.generic->evaluate(context);
        }
        if (advance_ && from == start_ && to == good_)
            ++revision_;
        return {PathStatus::success, std::move(path), {}};
    }
    PathEstimate estimatePath(Vec3 from, Vec3 to, const QueryOptions& options) const override {
        if (!scalar_)
            return INavigationProvider::estimatePath(from, to, options);
        auto result = findPath(from, to, options);
        const auto end = result.path.points.empty() ? from : result.path.points.back().position;
        return {result.status, result.path.cost, end, {}, result.message};
    }
    mutable std::atomic<std::size_t> dominatedCalls{0};

private:
    NavDomain domain_;
    Aabb bounds_;
    Vec3 start_, dominated_, good_;
    bool scalar_{}, refuse_{}, advance_{};
    mutable std::atomic<std::uint64_t> revision_{1};
};
struct Options {
    bool cheapFirst{}, reverseRegistration{}, nearest{}, partial{}, scalar{}, generic{}, refuse{},
        advance{};
};
bool run(Frame frame, NavDomain domain, const Options& variant, bool assertPruning) {
    MultiDomainPlanner planner;
    planner.disableAutomaticTransitions();
    const auto start = frame.point(-1), good = frame.point(2), bad = frame.point(-2),
               goal = frame.point(5);
    auto first = std::make_shared<FixtureProvider>(domain,
                                                   frame.bounds(-2, 2),
                                                   start,
                                                   bad,
                                                   good,
                                                   variant.scalar,
                                                   variant.refuse,
                                                   variant.advance);
    auto second = std::make_shared<FixtureProvider>(
        domain, frame.bounds(2, 6), goal, frame.point(99), goal, variant.scalar, variant.refuse);
    std::optional<NavProviderId> from, to;
    if (variant.reverseRegistration) {
        to = planner.registerProvider(second);
        from = planner.registerProvider(first);
    } else {
        from = planner.registerProvider(first);
        to = planner.registerProvider(second);
    }
    if (!from || !to)
        return false;
    for (bool cheap : {variant.cheapFirst, !variant.cheapFirst}) {
        NavDomainTransition transition;
        transition.fromProvider = *from;
        transition.toProvider = *to;
        transition.entry = cheap ? good : bad;
        transition.exit = good;
        if (!planner.addTransition(transition))
            return false;
    }
    QueryOptions options;
    options.search.allowPartial = variant.partial;
    if (variant.generic) {
        auto policy = std::make_shared<NavigationQueryCallbacks>();
        policy->traversalCost([](const QueryPolicyContext& c) { return c.defaultValue; });
        options.policies.generic = std::move(policy);
    }
    MultiDomainSettings settings;
    settings.nearestEndpointProjection = variant.nearest;
    const auto result = planner.findPath(start, goal, options, settings);
    if (variant.refuse)
        return result.query.status == PathStatus::budgetExceeded;
    if (variant.advance)
        return result.query.status == PathStatus::staleVolume;
    const bool pathOk = result.query.status == PathStatus::success
                        && !result.query.path.points.empty()
                        && result.query.path.points.front().position == start
                        && result.query.path.points.back().position == goal
                        && result.query.path.cost == 6 * frame.scale;
    const auto calls = first->dominatedCalls.load();
    const bool prunable = variant.cheapFirst && !variant.partial;
    const bool mustEstimate = !variant.generic && (variant.partial || !variant.cheapFirst);
    if (!pathOk || (assertPruning && prunable && calls != 0) || (mustEstimate && calls == 0)) {
        std::cout << "case,status=" << static_cast<int>(result.query.status)
                  << ",cost=" << result.query.path.cost << ",badcalls=" << calls
                  << ",cheap=" << variant.cheapFirst << ",partial=" << variant.partial
                  << ",generic=" << variant.generic << '\n';
        return false;
    }
    return true;
}
} // namespace
int main(int argc, char** argv) {
    const bool requirePruning = argc == 1 || std::string_view{argv[1]} != "--legacy-control";
    int cases{}, failures{};
    for (const auto domain :
         {navigation_domains::ground, navigation_domains::volume, navigation_domains::surface}) {
        for (float scale : {.25F, 1.F, 4.F})
            for (float offset : {-17.F, 31.F})
                for (bool rotate : {false, true})
                    for (bool order : {false, true})
                        for (bool registration : {false, true})
                            for (bool nearest : {false, true})
                                for (bool partial : {false, true})
                                    for (bool scalar : {false, true})
                                        for (bool generic : {false, true}) {
                                            Options v{order,
                                                      registration,
                                                      nearest,
                                                      partial,
                                                      scalar,
                                                      generic,
                                                      false,
                                                      false};
                                            failures += !run(
                                                {scale, offset, rotate}, domain, v, requirePruning);
                                            ++cases;
                                        }
        for (bool scalar : {false, true})
            for (bool generic : {false, true})
                for (bool nearest : {false, true}) {
                    Options v{true, false, nearest, false, scalar, generic, true, false};
                    failures += !run({1, 0, false}, domain, v, requirePruning);
                    ++cases;
                    v.refuse = false;
                    v.advance = true;
                    failures += !run({1, 0, false}, domain, v, requirePruning);
                    ++cases;
                }
    }
    std::cout << "SUMMARY cases=" << cases << " failures=" << failures
              << " pruning_required=" << requirePruning << '\n';
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
