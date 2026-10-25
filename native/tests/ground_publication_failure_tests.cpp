#include <rgn/engine/streaming/ground/ground_navigation_stream.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>
#include <rgn/planning/multi_domain/navigation_transition_generator.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <thread>

namespace {
// Isolated executable, no production fault hooks. Fail exactly one ordinary C++ allocation,
// either on the synchronization caller or in its refinement/worker threads.
const auto caller = std::this_thread::get_id();
std::atomic_bool armed;
std::atomic_bool failed;
std::atomic_size_t remaining;
bool background;
const rgn::GroundNavigationStream* refinementStream;
std::uint64_t coarseBaseRevision;

void arm(std::size_t ordinal, bool worker) {
    background = worker;
    remaining.store(ordinal);
    failed.store(false);
    armed.store(true);
}

bool disarm() {
    armed.store(false);
    return failed.load();
}

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class Box final : public rgn::INavigationProvider {
public:
    rgn::NavDomain domain() const noexcept override {
        return rgn::navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    rgn::Aabb bounds() const noexcept override {
        return {{0, 0, 0}, {8, 8, 8}};
    }
    rgn::PathResult findPath(rgn::Vec3, rgn::Vec3, const rgn::QueryOptions&) const override {
        return {};
    }
};

bool graphFailures(bool automatic) {
    using namespace rgn;
    std::size_t failures{};
    for (std::size_t ordinal = 0; ordinal < 2048; ++ordinal) {
        NavigationTransitionGenerationSettings generation;
        generation.validateEndpoints = false;
        MultiDomainPlanner planner(generation);
        if (!automatic)
            planner.disableAutomaticTransitions();
        const auto original = std::make_shared<Box>();
        const auto first = planner.registerProvider(original);
        const auto second = planner.registerProvider(original);
        if (!first || !second)
            return false;
        const auto ids = planner.providerIds();
        const auto transitions = planner.transitions();
        const auto replacement = std::make_shared<Box>();
        bool committed{};
        arm(ordinal, false);
        try {
            auto transaction = planner.beginGraphTransaction();
            static_cast<void>(planner.unregisterProvider(*second));
            static_cast<void>(planner.replaceProvider(*first, replacement));
            const auto added = planner.registerProvider(replacement);
            if (!added)
                throw std::runtime_error("fixture registration failed");
            NavDomainTransition connection;
            connection.fromProvider = *first;
            connection.toProvider = *added;
            connection.entry = {1, 1, 1};
            connection.exit = {2, 2, 2};
            static_cast<void>(planner.addTransition(connection));
            transaction.commit();
            committed = true;
        } catch (const std::bad_alloc&) {
            // Consume only our armed failure; unrelated exhaustion must escape.
            if (!failed.load())
                throw;
        }
        const bool injected = disarm();
        if (injected) {
            ++failures;
            if (!require(!committed && planner.providerIds() == ids
                             && planner.provider(*first) == original
                             && planner.transitions().size() == transitions.size()
                             && planner.automaticTransitionsEnabled() == automatic,
                         "allocation failure must restore graph and automatic policy"))
                return false;
            auto retry = planner.beginGraphTransaction();
            if (!planner.replaceProvider(*first, replacement))
                return false;
            retry.commit();
        } else {
            std::cout << "graph auto=" << automatic << " failed allocations=" << failures << '\n';
            return require(committed && failures > 10, "graph sweep must reach publication");
        }
    }
    return false;
}

rgn::TriangleSoup floor(float height) {
    return rgn::TriangleSoup({{{0, 0, height}, {8, 4, height}, {0, 4, height}},
                              {{0, 0, height}, {8, 0, height}, {8, 4, height}}});
}

bool streamFailures(bool refinement, bool launch = false) {
    using namespace rgn;
    GroundBuildSettings build;
    build.cellSize = 0.25F;
    build.agentRadius = 0.25F;
    build.minimumRegionSize = 1;
    build.mergedRegionSize = 1;
    build.maximumGeneratedLinks = 0;
    GroundStreamingSettings settings;
    settings.tileSize = 4;
    settings.tileBorder = 1;
    settings.coarseCellScale = 1;
    settings.asynchronousRefinement = false;
    const Aabb bounds{{0, 0, -1}, {8, 4, 4}};
    const auto original = floor(0);
    const auto changed = floor(0.5F);
    GroundNavigationStream coarseOracle;
    auto coarseBuild = build;
    coarseBuild.cellSize *= 2;
    if (!coarseOracle.synchronize(changed, bounds, coarseBuild, settings))
        return false;
    const int coarseWidth = coarseOracle.field().width;
    std::size_t failures{};
    std::size_t publicationFailures{};
    for (std::size_t ordinal = 0; ordinal < 2048; ++ordinal) {
        GroundNavigationStream stream;
        if (!stream.synchronize(original, bounds, build, settings))
            return false;
        const auto oldRevision = stream.revision();
        const auto oldPath = stream.findPath({1, 2, 0}, {7, 2, 0}, {});
        if (!oldPath)
            return false;
        auto updateSettings = settings;
        updateSettings.coarseCellScale = refinement ? 2.0F : 1.0F;
        GroundStreamingUpdate update;
        refinementStream = refinement ? &stream : nullptr;
        coarseBaseRevision = oldRevision;
        arm(ordinal, refinement && !launch);
        try {
            update = stream.synchronize(changed, bounds, build, updateSettings);
        } catch (const std::bad_alloc&) {
            // Consume only our armed failure; unrelated exhaustion must escape.
            if (!failed.load())
                throw;
        }
        stream.waitForRefinement();
        const bool injected = disarm();
        const auto outcome = refinement ? stream.lastRefinementStatus() : update.status;
        const auto state = stream.state();
        if (!require(state.revision == stream.revision() && state.activeTileCount > 0
                         && state.coarseTileCount <= state.activeTileCount
                         && state.pendingRefinementCount == 0
                         && state.refinementStatus == stream.lastRefinementStatus(),
                     "polled stream state must retain publication and background failure evidence"))
            return false;
        if (injected)
            ++failures;
        if (outcome == GroundStreamingStatus::publicationFailed) {
            ++publicationFailures;
            if (!require(refinement ? stream.field().width == coarseWidth
                                    : stream.revision() == oldRevision,
                         "failed publication must preserve the previous complete generation"))
                return false;
        }
        const auto path = stream.findPath({1, 2, 0}, {7, 2, 0}, {});
        if (!require(path && stream.pendingRefinementCount() == 0,
                     "allocation failure must leave an executable route and finish the job"))
            return false;
        if (!refinement && !update
            && !require(stream.revision() == oldRevision
                            && path.path.points.front().position.z
                                   == oldPath.path.points.front().position.z,
                        "failed synchronize must not advance revision or replace the old floor"))
            return false;
        if (injected) {
            const auto retry = stream.synchronize(changed, bounds, build, updateSettings);
            if (!require(retry && stream.lastRefinementStatus() == GroundStreamingStatus::success,
                         "an identical request must recover after allocation failure"))
                return false;
        } else {
            std::cout << "stream refinement=" << refinement << " launch=" << launch
                      << " failed allocations=" << failures
                      << " publication failures=" << publicationFailures << '\n';
            return require(update && failures > (launch ? 0U : 10U)
                               && publicationFailures > (launch ? 0U : 10U),
                           "stream sweep must exercise failures throughout graph publication");
        }
    }
    return false;
}
} // namespace

void* operator new(std::size_t bytes) {
    if (armed.load() && (std::this_thread::get_id() != caller) == background
        && (!refinementStream || refinementStream->revision() > coarseBaseRevision)
        && remaining.fetch_sub(1) == 0) {
        armed.store(false);
        failed.store(true);
        throw std::bad_alloc();
    }
    // Isolated replacement scalar new: keep the paired malloc/free backend.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    if (void* memory = std::malloc(bytes == 0 ? 1 : bytes))
        return memory;
    throw std::bad_alloc();
}
void operator delete(void* memory) noexcept {
    // Matching deallocator for this executable's replacement scalar new.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    std::free(memory);
}
void operator delete(void* memory, std::size_t) noexcept {
    // Matching deallocator for this executable's replacement scalar new.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    std::free(memory);
}

int main() {
    return graphFailures(false) && graphFailures(true) && streamFailures(false)
                   && streamFailures(true) && streamFailures(true, true)
               ? EXIT_SUCCESS
               : EXIT_FAILURE;
}
