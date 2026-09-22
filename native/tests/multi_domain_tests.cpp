#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_store.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <thread>
#include <utility>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class BoxProvider final : public beyond_the_stars::INavigationProvider {
public:
    BoxProvider(beyond_the_stars::NavDomain domain,
                beyond_the_stars::Aabb bounds,
                beyond_the_stars::VolumeId volume,
                std::uint64_t revision,
                float minimumClearance)
        : domain_(domain), bounds_(bounds), volume_(volume), revision_(revision),
          minimumClearance_(minimumClearance) {}

    beyond_the_stars::NavDomain domain() const noexcept override {
        return domain_;
    }
    bool valid() const noexcept override {
        return bounds_.valid();
    }
    beyond_the_stars::Aabb bounds() const noexcept override {
        return bounds_;
    }
    beyond_the_stars::PathResult findPath(beyond_the_stars::Vec3 start,
                                          beyond_the_stars::Vec3 goal,
                                          const beyond_the_stars::QueryOptions&) const override {
        using namespace beyond_the_stars;
        if (!bounds_.contains(start, 0.001F) || !bounds_.contains(goal, 0.001F))
            return {PathStatus::noPath, {}, "point outside mock provider"};
        Path path;
        path.points = {{start, volume_, {}}, {goal, volume_, {}}};
        path.corridor = {{start, {}, minimumClearance_, volume_}};
        path.length = distance(start, goal);
        path.cost = path.length;
        path.minimumClearance = minimumClearance_;
        path.volumeRevision = revision_;
        path.volumeRevisions = {{volume_, revision_}};
        path.expandedNodes = 4;
        path.lineOfSightChecks = 1;
        path.postProcess.rawPointCount = 2;
        path.postProcess.finalPointCount = 2;
        path.postProcess.validationSamples = 2;
        return {PathStatus::success, std::move(path), {}};
    }

private:
    beyond_the_stars::NavDomain domain_;
    beyond_the_stars::Aabb bounds_;
    beyond_the_stars::VolumeId volume_{};
    std::uint64_t revision_{};
    float minimumClearance_{};
};

class FloorProjectionProvider final : public beyond_the_stars::INavigationProvider {
public:
    explicit FloorProjectionProvider(float height, float tolerance = 0, bool projectionOnly = false)
        : height_(height), tolerance_(tolerance), projectionOnly_(projectionOnly) {}
    beyond_the_stars::NavDomain domain() const noexcept override {
        return beyond_the_stars::navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    beyond_the_stars::Aabb bounds() const noexcept override {
        return {{-10, -10, -1}, {10, 10, 5}};
    }
    beyond_the_stars::PathResult findPath(beyond_the_stars::Vec3 start,
                                          beyond_the_stars::Vec3 goal,
                                          const beyond_the_stars::QueryOptions&) const override {
        using namespace beyond_the_stars;
        if (projectionOnly_ && distanceSquared(start, goal) > 0)
            return {PathStatus::noPath, {}, "fixture surface is disconnected"};
        start.z = height_;
        goal.z = height_;
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }
    beyond_the_stars::PathEstimate
    estimatePath(beyond_the_stars::Vec3 start,
                 beyond_the_stars::Vec3 goal,
                 const beyond_the_stars::QueryOptions& options) const override {
        auto estimate = INavigationProvider::estimatePath(start, goal, options);
        estimate.endpointProjectionTolerance = tolerance_;
        return estimate;
    }

private:
    float height_;
    float tolerance_;
    bool projectionOnly_;
};

bool nearestProjectionPrecedesReachability() {
    using namespace beyond_the_stars;
    bool ok = true;
    for (const bool reverse : {false, true}) {
        MultiDomainPlanner planner;
        planner.disableAutomaticTransitions();
        const auto first = planner.registerProvider(
            std::make_shared<FloorProjectionProvider>(reverse ? 3.0F : 0.0F));
        const auto second = planner.registerProvider(
            std::make_shared<FloorProjectionProvider>(reverse ? 0.0F : 3.0F));
        if (!first || !second)
            return false;
        const Vec3 lower{-2, 0, 0};
        const Vec3 upper{2, 0, 3};
        MultiDomainSettings nearest;
        nearest.nearestEndpointProjection = true;
        ok &= require(planner.findPath(lower, upper).query.status == PathStatus::success,
                      "default provider selection must preserve its projection contract");
        ok &= require(planner.findPath(lower, upper, {}, nearest).query.status == PathStatus::noPath
                          && planner.findPath(upper, lower, {}, nearest).query.status
                                 == PathStatus::noPath,
                      "nearest projection must not substitute a reachable but farther floor");
        const auto sameFloor = planner.findPath(upper, {-2, 0, 3.1F}, {}, nearest);
        ok &= require(sameFloor.query.status == PathStatus::success
                          && sameFloor.query.path.points.back().position.z == 3,
                      "nearest selection must retain normal endpoint projection on the same floor");
        QueryOptions partial;
        partial.search.allowPartial = true;
        ok &= require(planner.findPath(lower, upper, partial, nearest).query.status
                          != PathStatus::success,
                      "partial admission must not manufacture success on a farther floor");
        const auto frontier = planner.findPath(lower, {20, 0, 0}, partial, nearest);
        ok &= require(frontier.query.status == PathStatus::partial
                          && frontier.query.path.points.back().position.x == 10,
                      "nearest selection must retain partial progress beyond loaded providers");
        for (const float height : {0.3F, 3.0F}) {
            MultiDomainPlanner uncertain;
            uncertain.disableAutomaticTransitions();
            const auto exact = std::make_shared<FloorProjectionProvider>(0, 0.2F, true);
            const auto rasterized = std::make_shared<FloorProjectionProvider>(height, 0.2F);
            if (!uncertain.registerProvider(reverse ? exact : rasterized)
                || !uncertain.registerProvider(reverse ? rasterized : exact))
                return false;
            const auto result = uncertain.findPath(lower, {2, 0, 0}, {}, nearest);
            ok &=
                require((height < 1 && result.query.status == PathStatus::success
                         && result.query.path.points.back().position.z == height)
                            || (height > 1 && result.query.status == PathStatus::noPath),
                        "both projection uncertainties must overlap to retain a farther candidate");
        }
    }
    return ok;
}

class FailingProvider final : public beyond_the_stars::INavigationProvider {
public:
    beyond_the_stars::NavDomain domain() const noexcept override {
        return beyond_the_stars::navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    beyond_the_stars::Aabb bounds() const noexcept override {
        return {{-2.0F, -2.0F, -2.0F}, {2.0F, 2.0F, 2.0F}};
    }
    beyond_the_stars::PathResult findPath(beyond_the_stars::Vec3,
                                          beyond_the_stars::Vec3,
                                          const beyond_the_stars::QueryOptions&) const override {
        return {beyond_the_stars::PathStatus::noPath, {}, "precise provider extraction failure"};
    }
};

class PartialBridgeProvider final : public beyond_the_stars::INavigationProvider {
public:
    beyond_the_stars::NavDomain domain() const noexcept override {
        return beyond_the_stars::navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    beyond_the_stars::Aabb bounds() const noexcept override {
        return {{-10.0F, -2.0F, -2.0F}, {0.0F, 2.0F, 2.0F}};
    }
    beyond_the_stars::PathResult findPath(beyond_the_stars::Vec3 start,
                                          beyond_the_stars::Vec3,
                                          const beyond_the_stars::QueryOptions&) const override {
        using namespace beyond_the_stars;
        Path path;
        path.points = {{start, 303, {}}, {{start.x + 1.0F, start.y, start.z}, 303, {}}};
        path.length = 1.0F;
        path.cost = 1.0F;
        return {PathStatus::partial, std::move(path), "mock frontier before transition"};
    }
};
} // namespace

namespace {
bool linkPayloadAdmission() {
    using namespace beyond_the_stars;
    auto budget = std::make_shared<RetainedMemoryBudget>(1'000'000);
    MultiDomainPlanner planner(NavigationTransitionGenerationSettings{}, budget);
    planner.disableAutomaticTransitions();
    const auto from = planner.registerProvider(std::make_shared<BoxProvider>(
        navigation_domains::ground, Aabb{{0, 0, 0}, {1, 1, 1}}, 1, 1, 1.0F));
    const auto to = planner.registerProvider(std::make_shared<BoxProvider>(
        navigation_domains::ground, Aabb{{2, 0, 0}, {3, 1, 1}}, 2, 1, 1.0F));
    if (!from || !to)
        return false;
    NavDomainTransition link;
    link.fromProvider = *from;
    link.toProvider = *to;
    link.entry = {0.5F, 0.5F, 0.5F};
    link.exit = {2.5F, 0.5F, 0.5F};
    link.constraint.guidePoints.resize(4096, link.entry);
    link.constraint.guidePoints.back() = link.exit;
    auto occupied = budget->tryReserve(budget->maximum() - budget->used());
    bool refused = false;
    try {
        auto transaction = planner.beginGraphTransaction();
        static_cast<void>(planner.addTransition(link));
        transaction.commit();
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    bool ok =
        require(refused && planner.transitions().empty(),
                "shared memory pressure must refuse link payload and preserve published topology");
    occupied.reset();
    const auto added = planner.addTransition(link);
    const auto charged = budget->used();
    ok &= require(added && charged >= link.constraint.guidePoints.size() * sizeof(Vec3),
                  "a registered rail must be admitted in the shared memory ledger");
    if (!added)
        return false;
    {
        auto transaction = planner.beginGraphTransaction();
        ok &= require(
            budget->used() > charged
                && budget->used() - charged < link.constraint.guidePoints.size() * sizeof(Vec3),
            "transaction checkpoints must share the admitted rail, not duplicate its payload");
        transaction.commit();
    }
    ok &= require(budget->used() == charged, "commit must release checkpoint metadata");
    ok &= require(planner.removeTransition(*added)
                      && budget->used()
                             <= charged - link.constraint.guidePoints.size() * sizeof(Vec3),
                  "last link owner must release its admission");
    return ok;
}

bool retainedLinkSnapshots() {
    using namespace beyond_the_stars;
    auto budget = std::make_shared<RetainedMemoryBudget>(1'000'000);
    std::shared_ptr<const multi_domain_detail::MultiDomainGraph> reader;
    std::size_t oldCharge{};
    {
        multi_domain_detail::MultiDomainStore store(budget);
        const auto from = store.registerProvider(std::make_shared<BoxProvider>(
            navigation_domains::ground, Aabb{{0, 0, 0}, {1, 1, 1}}, 1, 1, 1.0F));
        const auto to = store.registerProvider(std::make_shared<BoxProvider>(
            navigation_domains::ground, Aabb{{2, 0, 0}, {3, 1, 1}}, 2, 1, 1.0F));
        if (!from || !to)
            return false;
        NavDomainTransition link;
        link.fromProvider = *from;
        link.toProvider = *to;
        link.entry = {0.5F, 0.5F, 0.5F};
        link.exit = {2.5F, 0.5F, 0.5F};
        link.bidirectional = true;
        link.constraint.guidePoints.reserve(8192);
        link.constraint.guidePoints.assign(4096, link.entry);
        link.constraint.guidePoints.back() = link.exit;
        const auto* movedPoints = link.constraint.guidePoints.data();
        const auto id = store.addTransition(std::move(link));
        reader = store.snapshot();
        oldCharge = budget->used();
        if (!id || reader->orientations().size() != 2 || oldCharge < 8192 * sizeof(Vec3))
            return false;
        const auto* original = reader->transitions().front().data.get();
        if (original->constraint.guidePoints.data() != movedPoints
            || reader->orientations()[0].transition != original
            || reader->orientations()[1].transition != original
            || reader->orientations()[0].reversed || !reader->orientations()[1].reversed)
            return false;
        auto changed = *original;
        changed.userData = 123;
        auto pressure = budget->tryReserve(budget->maximum() - budget->used());
        bool rejected = false;
        try {
            static_cast<void>(store.updateTransition(changed));
        } catch (const std::bad_alloc&) {
            rejected = true;
        }
        if (!pressure || !rejected || store.snapshot() != reader)
            return false;
        pressure.reset();
        store.beginTransaction();
        if (budget->used() <= oldCharge || !store.updateTransition(changed)
            || store.snapshot() != reader || budget->used() <= oldCharge)
            return false;
        store.rollbackTransaction();
        if (budget->used() != oldCharge || store.snapshot() != reader)
            return false;
        store.beginTransaction();
        if (!store.updateTransition(changed))
            return false;
        store.commitTransaction();
        if (store.snapshot()->transitions().front().data->userData != 123 || original->userData != 0
            || budget->used() <= oldCharge)
            return false;
        // Finish the snapshot observation expression before measuring removal: its temporary
        // shared_ptr is itself a legitimate reader and would otherwise keep the charge alive.
        const auto beforeRemoval = budget->used();
        if (!store.removeTransition(*id)
            || budget->used()
                   > beforeRemoval - changed.constraint.guidePoints.capacity() * sizeof(Vec3))
            return false;
    }
    bool ok =
        require(budget->used() < oldCharge && budget->used() >= 8192 * sizeof(Vec3)
                    && reader->orientations()[1].transition->constraint.guidePoints.size() == 4096,
                "snapshot must keep the immutable rail and its charge after store destruction");
    reader.reset();
    return require(budget->used() == 0, "last reader must release the retained rail") && ok;
}
bool coincidentTransitionStates() {
    using namespace beyond_the_stars;
    MultiDomainPlanner planner;
    planner.disableAutomaticTransitions();
    const auto a = planner.registerProvider(std::make_shared<BoxProvider>(
        navigation_domains::ground, Aabb{{0, -1, -1}, {3, 1, 1}}, 1, 1, 1));
    const auto b = planner.registerProvider(std::make_shared<BoxProvider>(
        navigation_domains::ground, Aabb{{10, -1, -1}, {12, 1, 1}}, 2, 1, 1));
    const auto c = planner.registerProvider(std::make_shared<BoxProvider>(
        navigation_domains::ground, Aabb{{100, -1, -1}, {103, 1, 1}}, 3, 1, 1));
    if (!a || !b || !c)
        return false;
    auto transaction = planner.beginGraphTransaction();
    for (int i = 0; i < 32; ++i) {
        NavDomainTransition link;
        link.fromProvider = *a;
        link.toProvider = *b;
        link.entry = {2, 0, 0};
        link.exit = {10, 0, 0};
        link.bidirectional = false;
        if (!planner.addTransition(link))
            return false;
    }
    NavDomainTransition onward;
    onward.fromProvider = *b;
    onward.toProvider = *c;
    onward.entry = {11, 0, 0};
    onward.exit = {100, 0, 0};
    onward.bidirectional = false;
    if (!planner.addTransition(onward))
        return false;
    transaction.commit();
    MultiDomainSettings limits;
    limits.maximumHighLevelExpansions = 3;
    QueryOptions options;
    options.search.allowPartial = false;
    const auto result = planner.findPath({1, 0, 0}, {101, 0, 0}, options, limits);
    bool ok = require(result.query.status == PathStatus::success && result.highLevelExpansions == 3
                          && result.transitions.size() == 2,
                      "coincident transitions must share one provider-position search state");
    auto alternatives = planner.transitions();
    auto replacement = planner.beginGraphTransaction();
    for (std::size_t i = 0; i < 32; ++i) {
        alternatives[i].traversalCost = i == 31 ? 0.F : 1.F;
        alternatives[i].userData = i + 100;
        if (!planner.updateTransition(alternatives[i]))
            return false;
    }
    replacement.commit();
    const auto cheaper = planner.findPath({1, 0, 0}, {101, 0, 0}, options, limits);
    ok &= require(cheaper.query.status == PathStatus::success && cheaper.transitions.size() == 2
                      && cheaper.transitions.front().transition == alternatives[31].id
                      && cheaper.transitions.front().userData == 131,
                  "a cheaper relaxation must retain its actual incoming link and payload");
    return ok;
}
} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = linkPayloadAdmission();
    ok &= coincidentTransitionStates();
    ok &= nearestProjectionPrecedesReachability();
    ok &= require(retainedLinkSnapshots(),
                  "link snapshots must share lifetime, capacity accounting and rollback");
    MultiDomainPlanner transactionalPlanner;
    std::atomic_bool partialSnapshotVisible{};
    {
        auto transaction = transactionalPlanner.beginGraphTransaction();
        const auto first = transactionalPlanner.registerProvider(
            std::make_shared<BoxProvider>(navigation_domains::ground,
                                          Aabb{{-4.0F, -2.0F, -2.0F}, {-1.0F, 2.0F, 2.0F}},
                                          1,
                                          1,
                                          1.0F));
        const auto second = transactionalPlanner.registerProvider(
            std::make_shared<BoxProvider>(navigation_domains::ground,
                                          Aabb{{1.0F, -2.0F, -2.0F}, {4.0F, 2.0F, 2.0F}},
                                          2,
                                          1,
                                          1.0F));
        std::thread reader([&] {
            partialSnapshotVisible.store(!transactionalPlanner.providerIds().empty(),
                                         std::memory_order_release);
        });
        reader.join();
        ok &= require(first && second && transactionalPlanner.providerIds().size() == 2
                          && !partialSnapshotVisible.load(std::memory_order_acquire),
                      "a graph transaction must expose current state only to its writer");
        transaction.commit();
    }
    ok &= require(transactionalPlanner.providerIds().size() == 2,
                  "a graph transaction must atomically publish all enclosed mutations");

    const auto originalIds = transactionalPlanner.providerIds();
    bool rollbackExceptionReceived = false;
    try {
        [[maybe_unused]] auto transaction = transactionalPlanner.beginGraphTransaction();
        static_cast<void>(transactionalPlanner.unregisterProvider(originalIds.front()));
        throw std::runtime_error("injected failure after the first mutation");
    } catch (const std::runtime_error&) {
        rollbackExceptionReceived = true;
    }
    ok &= require(rollbackExceptionReceived && transactionalPlanner.providerIds() == originalIds,
                  "unwinding a graph transaction must preserve its original provider snapshot");
    {
        auto transaction = transactionalPlanner.beginGraphTransaction();
        transactionalPlanner.clear();
    }
    ok &= require(transactionalPlanner.providerIds() == originalIds,
                  "normal scope exit without commit must roll back too");
    bool nestedCommitRejected = false;
    try {
        auto outer = transactionalPlanner.beginGraphTransaction();
        {
            auto inner = transactionalPlanner.beginGraphTransaction();
            transactionalPlanner.clear();
        }
        outer.commit();
    } catch (const std::logic_error&) {
        nestedCommitRejected = true;
    }
    ok &= require(nestedCommitRejected && transactionalPlanner.providerIds() == originalIds,
                  "nested rollback must restore the entire outer scope");
    {
        auto outer = transactionalPlanner.beginGraphTransaction();
        {
            auto inner = transactionalPlanner.beginGraphTransaction();
            inner.commit();
        }
        MultiDomainPlanner other;
        auto otherScope = other.beginGraphTransaction();
        static_cast<void>(transactionalPlanner.unregisterProvider(originalIds.front()));
        ok &= require(transactionalPlanner.providerIds().size() == 1,
                      "nested different planners must retain each writer's private view");
        otherScope.commit();
    }
    ok &= require(transactionalPlanner.providerIds() == originalIds,
                  "committing an inner scope does not commit its parent");

    NavigationTransitionGenerationSettings boundedGeneration;
    boundedGeneration.maximumGap = 100.0F;
    boundedGeneration.maximumProviderPairs = 2;
    boundedGeneration.validateEndpoints = false;
    MultiDomainPlanner boundedPlanner(boundedGeneration);
    {
        auto transaction = boundedPlanner.beginGraphTransaction();
        for (std::uint64_t index = 0; index < 4; ++index) {
            const float origin = static_cast<float>(index) * 2.0F;
            static_cast<void>(boundedPlanner.registerProvider(std::make_shared<BoxProvider>(
                navigation_domains::ground,
                Aabb{{origin, 0.0F, 0.0F}, {origin + 1.0F, 1.0F, 1.0F}},
                index + 10,
                1,
                1.0F)));
        }
        transaction.commit();
    }
    const auto boundedReport = boundedPlanner.lastAutomaticTransitionReport();
    ok &= require(boundedReport.consideredProviderPairs == 2 && boundedReport.pairBudgetExhausted,
                  "one graph transaction must consume one global automatic-transition budget");

    MultiDomainPlanner planner;
    const auto ground = planner.registerProvider(
        std::make_shared<BoxProvider>(navigation_domains::ground,
                                      Aabb{{-4.0F, -2.0F, -2.0F}, {0.0F, 2.0F, 2.0F}},
                                      101,
                                      11,
                                      2.0F));
    const auto volume = planner.registerProvider(std::make_shared<BoxProvider>(
        navigation_domains::volume, Aabb{{0.0F, -2.0F, -2.0F}, {4.0F, 2.0F, 2.0F}}, 202, 22, 1.5F));
    ok &= require(ground && volume && planner.providerIds().size() == 2,
                  "multi-domain providers must receive stable registry IDs");
    if (!ground || !volume)
        return EXIT_FAILURE;

    NavDomainTransition ladder;
    ladder.fromProvider = *ground;
    ladder.toProvider = *volume;
    ladder.entry = {-0.25F, 0.0F, 0.0F};
    ladder.exit = {0.25F, 0.0F, 0.0F};
    ladder.action = NavAction::fromName("test.climb");
    ladder.traversalCost = 3.0F;
    ladder.bidirectional = true;
    ladder.userData = 9001;
    const auto transition = planner.addTransition(ladder);
    ok &= require(transition.has_value(),
                  "typed domain transitions must be accepted between registered providers");

    const auto forward = planner.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F});
    ok &= require(forward && forward.segments.size() == 2 && forward.transitions.size() == 1
                      && forward.transitions.front().transition == *transition
                      && forward.transitions.front().action == NavAction::fromName("test.climb")
                      && forward.transitions.front().userData == 9001
                      && forward.segments.front().domain == navigation_domains::ground
                      && forward.segments.back().domain == navigation_domains::volume,
                  "the planner must reconstruct one annotated cross-domain path");
    ok &= require(std::abs(forward.query.path.cost - 9.0F) < 1.0e-5F
                      && std::abs(forward.query.path.length - 6.0F) < 1.0e-5F
                      && forward.query.path.points.front().position == Vec3{-3.0F, 0.0F, 0.0F}
                      && forward.query.path.points.back().position == Vec3{3.0F, 0.0F, 0.0F},
                  "transition distance and action cost must contribute to the route cost");
    ok &= require(
        forward.query.path.volumeRevision == 0 && forward.query.path.volumeRevisions.size() == 2
            && forward.query.path.corridor.size() == 2
            && forward.query.path.minimumClearance == 1.5F && forward.query.path.points.size() == 6
            && forward.query.path.expandedNodes == 8 && forward.query.path.lineOfSightChecks == 2
            && forward.query.path.postProcess.rawPointCount == 4
            && forward.query.path.postProcess.finalPointCount == forward.query.path.points.size()
            && forward.query.path.postProcess.validationSamples == 4,
        "cross-domain composition must preserve segment diagnostics");

    const auto reverse = planner.findPath({3.0F, 0.0F, 0.0F}, {-3.0F, 0.0F, 0.0F});
    ok &= require(reverse && reverse.transitions.size() == 1
                      && reverse.transitions.front().fromProvider == *volume
                      && reverse.transitions.front().toProvider == *ground,
                  "bidirectional transitions must reverse their provider endpoints");

    auto physical = ladder;
    physical.id = *transition;
    physical.constraint.entryDirection = {1, 0, 0};
    physical.constraint.exitDirection = {0, 1, 0};
    physical.constraint.maximumSpeed = 5;
    physical.constraint.duration = 1;
    physical.constraint.gravity = {0, 0, -8};
    physical.constraint.guidePoints = {physical.entry, {0, 0.2F, 0}, physical.exit};
    for (const auto motion :
         {NavigationTransitionMotion::guided, NavigationTransitionMotion::ballistic}) {
        physical.constraint.motion = motion;
        ok &=
            require(planner.updateTransition(physical), "physical transition update must succeed");
        const auto backward = planner.findPath({3, 0, 0}, {-3, 0, 0});
        ok &= require(backward && backward.transitions.size() == 1,
                      "physical transition must remain queryable backwards");
        if (backward.transitions.empty())
            return EXIT_FAILURE;
        const auto& constraint = backward.transitions.front().constraint;
        ok &=
            require(constraint.entryDirection == Vec3{0, -1, 0}
                        && constraint.exitDirection == Vec3{-1, 0, 0}
                        && constraint.gravity == physical.constraint.gravity
                        && constraint.duration == physical.constraint.duration
                        && constraint.guidePoints.front() == physical.exit
                        && constraint.guidePoints.back() == physical.entry,
                    "reverse traversal must reverse tangents and rail order, not gravity or time");
        ok &= require(planner.transitions().front().constraint.entryDirection == Vec3{1, 0, 0}
                          && planner.transitions().front().constraint.guidePoints.front()
                                 == physical.entry,
                      "oriented constraints must not mutate authored transition data");
    }
    auto restored = ladder;
    restored.id = *transition;
    ok &= require(planner.updateTransition(restored), "original transition must be restored");

    NavDomainTransition shortcut = ladder;
    shortcut.entry = {-1.0F, 0.0F, 0.0F};
    shortcut.exit = {1.0F, 0.0F, 0.0F};
    shortcut.action = NavAction::fromName("test.phase-shift");
    shortcut.traversalCost = 0.0F;
    const auto shortcutId = planner.addTransition(shortcut);
    if (!shortcutId)
        return EXIT_FAILURE;
    const auto cheapest = planner.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F});
    ok &= require(shortcutId && cheapest && cheapest.transitions.front().transition == *shortcutId
                      && std::abs(cheapest.query.path.cost - 6.0F) < 1.0e-5F,
                  "high-level routing must select the cheapest custom transition");
    MultiDomainSettings climbOnly;
    climbOnly.actions = NavigationActionSet{NavAction::fromName("test.climb")};
    const auto restricted =
        planner.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F}, {}, climbOnly);
    ok &= require(restricted && restricted.transitions.front().transition == *transition,
                  "action policies must filter custom transitions before search");
    ok &= require(planner.removeTransition(*shortcutId),
                  "temporary route alternatives must be removable by stable ID");

    MultiDomainSettings oneExpansion;
    oneExpansion.maximumHighLevelExpansions = 1;
    ok &= require(
        planner.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F}, {}, oneExpansion).query.status
            == PathStatus::budgetExceeded,
        "high-level expansion budgets must stop domain search exactly");

    QueryOptions cancelledQuery;
    cancelledQuery.execution.cancellationFlag = std::make_shared<const std::atomic_bool>(true);
    ok &= require(
        planner.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F}, cancelledQuery).query.status
            == PathStatus::cancelled,
        "multi-domain search must honor cancellation before expansion");
    QueryOptions expiredQuery;
    expiredQuery.execution.deadline =
        std::chrono::steady_clock::now() - std::chrono::milliseconds(1);
    ok &=
        require(planner.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F}, expiredQuery).query.status
                    == PathStatus::timedOut,
                "multi-domain search must honor query deadlines");

    NavDomainTransition disabled = planner.transitions().front();
    disabled.enabled = false;
    ok &= require(planner.updateTransition(disabled)
                      && planner.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F}).query.status
                             == PathStatus::noPath,
                  "disabled transitions must be excluded from high-level routing");
    disabled.enabled = true;
    ok &= require(planner.updateTransition(disabled),
                  "domain transitions must be mutable by stable ID");

    NavDomainTransition localTeleport;
    localTeleport.fromProvider = *ground;
    localTeleport.toProvider = *ground;
    localTeleport.entry = {-3.0F, 0.0F, 0.0F};
    localTeleport.exit = {-1.0F, 0.0F, 0.0F};
    localTeleport.action = NavAction::fromName("test.teleport");
    const auto localTeleportId = planner.addTransition(localTeleport);
    MultiDomainSettings oneTransition;
    oneTransition.maximumTransitions = 1;
    ok &=
        require(localTeleportId
                    && planner.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F}, {}, oneTransition)
                               .query.status
                           == PathStatus::budgetExceeded
                    && planner.removeTransition(*localTeleportId),
                "custom links must connect locations in the same provider");

    MultiDomainSettings invalid;
    invalid.maximumHighLevelExpansions = 0;
    ok &= require(planner.findPath({}, {}, {}, invalid).query.status == PathStatus::invalidRequest,
                  "high-level search budgets must be explicit and non-zero");

    MultiDomainPlanner failingPlanner;
    const auto failingProvider =
        failingPlanner.registerProvider(std::make_shared<FailingProvider>());
    const auto providerFailure = failingPlanner.findPath({}, {1.0F, 0.0F, 0.0F});
    ok &= require(failingProvider && providerFailure.query.status == PathStatus::noPath
                      && providerFailure.query.message == "precise provider extraction failure",
                  "multi-domain failures must preserve the provider's actionable diagnostic");

    MultiDomainPlanner disconnectedPlanner;
    const auto disconnectedStart = disconnectedPlanner.registerProvider(
        std::make_shared<BoxProvider>(navigation_domains::ground,
                                      Aabb{{-10.0F, -2.0F, -2.0F}, {-1.0F, 2.0F, 2.0F}},
                                      501,
                                      1,
                                      1.0F));
    const auto disconnectedGoal = disconnectedPlanner.registerProvider(
        std::make_shared<BoxProvider>(navigation_domains::ground,
                                      Aabb{{1.0F, -2.0F, -2.0F}, {10.0F, 2.0F, 2.0F}},
                                      502,
                                      1,
                                      1.0F));
    QueryOptions allowDisconnectedPartial;
    allowDisconnectedPartial.search.allowPartial = true;
    const auto disconnectedPartial = disconnectedPlanner.findPath(
        {-9.0F, 0.0F, 0.0F}, {9.0F, 0.0F, 0.0F}, allowDisconnectedPartial);
    ok &= require(disconnectedStart && disconnectedGoal
                      && disconnectedPartial.query.status == PathStatus::partial
                      && disconnectedPartial.query.path.points.size() == 2
                      && disconnectedPartial.query.path.points.back().position.x == -1.0F,
                  "a streamed query must progress to a reachable local frontier when the distant "
                  "provider graph is not connected yet");

    MultiDomainPlanner partialBridgePlanner;
    const auto partialSource =
        partialBridgePlanner.registerProvider(std::make_shared<PartialBridgeProvider>());
    const auto partialDestination = partialBridgePlanner.registerProvider(
        std::make_shared<BoxProvider>(navigation_domains::ground,
                                      Aabb{{0.0F, -2.0F, -2.0F}, {10.0F, 2.0F, 2.0F}},
                                      404,
                                      1,
                                      1.0F));
    if (!partialSource || !partialDestination)
        return EXIT_FAILURE;
    NavDomainTransition unreachableBridge;
    unreachableBridge.fromProvider = *partialSource;
    unreachableBridge.toProvider = *partialDestination;
    unreachableBridge.entry = {-0.1F, 0.0F, 0.0F};
    unreachableBridge.exit = {0.1F, 0.0F, 0.0F};
    unreachableBridge.bidirectional = false;
    const auto unreachableBridgeId = partialBridgePlanner.addTransition(unreachableBridge);
    QueryOptions allowPartialBridge;
    allowPartialBridge.search.allowPartial = true;
    const auto partialBridge =
        partialBridgePlanner.findPath({-9.0F, 0.0F, 0.0F}, {9.0F, 0.0F, 0.0F}, allowPartialBridge);
    ok &= require(unreachableBridgeId && partialBridge.query.status == PathStatus::partial
                      && partialBridge.query.path.points.size() == 2
                      && partialBridge.query.path.points.back().position.x < -1.0F,
                  "a partial provider path must stop at its real frontier without a fabricated "
                  "inter-provider bridge");
    ok &= require(planner.unregisterProvider(*volume) && planner.transitions().empty()
                      && !planner.provider(*volume),
                  "unregistering a provider must remove its dangling transitions");
    MultiDomainPlanner moved(std::move(planner));
    // NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move): moved-from contract
    ok &= require(moved.provider(*ground) && !planner.provider(*ground),
                  "planner ownership must transfer without copying graph state");
    // NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
