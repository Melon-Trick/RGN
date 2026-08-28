#include <BeyondTheStars/BeyondTheStars.h>

#include <cstdlib>
#include <iostream>
#include <memory>
#include <type_traits>

namespace {

bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

class RejectAllConstraint final
    : public beyond_the_stars::NavigationQueryFilter {
public:
    bool allow(
        const beyond_the_stars::Volume&, beyond_the_stars::Int3,
        beyond_the_stars::Int3) const noexcept override {
        return false;
    }
};

} // namespace

int main() {
    using namespace beyond_the_stars;

    static_assert(!std::is_same_v<
                  NavigationPlannerHandle, NavigationProviderHandle>);
    static_assert(!std::is_convertible_v<
                  NavigationPlannerHandle, NavigationCostHandle>);

    bool ok = true;
    NavigationPlannerRegistry planners;
    NavigationCostRegistry costs;
    NavigationConstraintRegistry constraints;
    NavigationHeuristicRegistry heuristics;

    const auto planner = planners.registerPlanner(
        makeVolumePlannerDescriptor(SearchAlgorithm::aStar));
    const auto cost = costs.registerCost(
        std::make_shared<NavigationEuclideanTraversalCost>());
    const auto heuristic = heuristics.registerHeuristic(
        std::make_shared<NavigationEuclideanHeuristic>());
    ok &= require(planner.has_value() && cost.has_value() &&
                      heuristic.has_value(),
                  "valid strategies must register");
    if (!planner || !cost || !heuristic) return EXIT_FAILURE;

    NavigationQueryCompiler compiler{planners, costs, constraints, heuristics};
    NavigationPipelineRequest request;
    request.planner = *planner;
    request.cost = *cost;
    request.heuristic = *heuristic;
    request.options.maximumExpandedNodes = 10'000;
    request.options.useHierarchy = false;
    const auto compiled = compiler.compile(request);
    ok &= require(static_cast<bool>(compiled),
                  "registered strategies must compile into a pipeline");
    if (!compiled) return EXIT_FAILURE;
    ok &= require(compiled.pipeline->algorithm() == SearchAlgorithm::aStar &&
                      compiled.pipeline->plannerName() == "a-star",
                  "compiled pipeline must retain its resolved planner metadata");

    const auto volume = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}},
        {1.0F, 0.0F, 1'024});
    ok &= require(static_cast<bool>(volume),
                  "registry pipeline fixture must build");
    if (!volume) return EXIT_FAILURE;
    NavigationProviderRegistry providers;
    const auto provider = providers.registerProvider(
        std::make_shared<VolumeNavigationProvider>(volume.volume));
    ok &= require(provider.has_value() && providers.resolve(*provider),
                  "provider registry must resolve a validated provider handle");
    volume.volume->setOccupied(
        {{3.0F, 2.0F, 0.0F}, {5.0F, 6.0F, 8.0F}}, true);

    const auto result = compiled.pipeline->execute(
        *volume.volume, {0.5F, 4.5F, 4.5F}, {7.5F, 4.5F, 4.5F});
    ok &= require(result.status == PathStatus::success,
                  "compiled pipeline must execute without consulting registries");

    ok &= require(planners.unregisterPlanner(*planner),
                  "registered planner must be removable");
    const auto replacement = planners.registerPlanner(
        makeVolumePlannerDescriptor(SearchAlgorithm::thetaStar));
    ok &= require(replacement.has_value() &&
                      replacement->index() == planner->index() &&
                      replacement->generation() != planner->generation(),
                  "slot reuse must advance the handle generation");
    ok &= require(!planners.resolve(*planner).has_value(),
                  "stale handles must never resolve to replacement entries");
    const auto staleCompilation = compiler.compile(request);
    ok &= require(!staleCompilation &&
                      staleCompilation.error ==
                          NavigationPipelineCompileError::plannerNotFound,
                  "query compilation must reject stale planner handles");

    const auto detachedResult = compiled.pipeline->execute(
        *volume.volume, {0.5F, 4.5F, 4.5F}, {7.5F, 4.5F, 4.5F});
    ok &= require(detachedResult.status == PathStatus::success,
                  "compiled pipelines must remain independent from registry locks and lifetime");

    const auto reject = constraints.registerConstraint(
        std::make_shared<RejectAllConstraint>());
    ok &= require(reject.has_value(), "valid constraint must register");
    if (replacement && reject) {
        NavigationPipelineRequest blockedRequest;
        blockedRequest.planner = *replacement;
        blockedRequest.constraint = *reject;
        blockedRequest.options.maximumExpandedNodes = 10'000;
        blockedRequest.options.useHierarchy = false;
        const auto blockedPipeline = compiler.compile(blockedRequest);
        ok &= require(static_cast<bool>(blockedPipeline),
                      "registered constraint must resolve during compilation");
        if (blockedPipeline) {
            const auto blocked = blockedPipeline.pipeline->execute(
                *volume.volume, {0.5F, 4.5F, 4.5F},
                {7.5F, 4.5F, 4.5F});
            ok &= require(blocked.status == PathStatus::noPath,
                          "compiled constraint must control neighbour expansion");
        }
    }

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
