
#include <rgn/engine/navigation_engine.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/i_navigation_provider.h>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/path_handle.h>   // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/navigation/navigation.h>
#include <rgn/planning/core/navigation_corridor.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace {
using namespace rgn;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

Path fixture() {
    auto geometry = std::make_shared<NavigationCorridorSnapshot>();
    geometry->domain = navigation_domains::ground;
    geometry->source = 17;
    geometry->bakedAgentRadius = 0.3F;
    geometry->bakedAgentHeight = 2;
    for (std::size_t floor = 0; floor < 3; ++floor) {
        const float x = static_cast<float>(floor) * 6;
        const auto vertex = geometry->vertices.size();
        const auto triangle = geometry->triangles.size();
        geometry->vertices.insert(geometry->vertices.end(),
                                  {{x, 0, 0}, {x + 4, 0, 0}, {x + 4, 4, 0}, {x, 4, 0}});
        geometry->triangles.push_back({vertex, vertex + 1, vertex + 2});
        geometry->triangles.push_back({vertex, vertex + 2, vertex + 3});
        geometry->cells.push_back({floor * 2 + 1, vertex, 4, 4, triangle, 2, false});
        if (floor != 2) {
            geometry->cells.push_back({floor * 2 + 2,
                                       geometry->vertices.size(),
                                       2,
                                       2,
                                       geometry->triangles.size(),
                                       0,
                                       true});
            geometry->vertices.insert(geometry->vertices.end(), {{x + 3, 1, 0}, {x + 7, 1, 0}});
        }
    }
    Path path;
    path.points = {{{1, 1, 0}}, {{3, 1, 0}}, {{7, 1, 0}}, {{9, 1, 0}}, {{13, 1, 0}}, {{15, 1, 0}}};
    path.topology = {{0, 5, geometry}};
    path.discontinuities = {{17, 2, 1, 2}, {17, 4, 3, 4}};
    return path;
}

MultiDomainPathResult routeFor(Path path) {
    MultiDomainPathResult result;
    result.query = {PathStatus::success, std::move(path), {}};
    result.segments = {{1, navigation_domains::ground, 0, result.query.path.points.size() - 1}};
    return result;
}

bool streamedSnapshots() {
    auto path = fixture();
    const auto first = path.topology.front().geometry.snapshot;
    auto second = std::make_shared<NavigationCorridorSnapshot>(*first);
    second->source = 31;
    second->cells[3].reference = 2;
    path.topology = {{0, 3, NavigationCorridorView{first, 0, 3}},
                     {3, 5, NavigationCorridorView{second, 2, 3}}};
    path.discontinuities.back().source = 31;
    path.discontinuities.back().reference = 2;
    const auto plan = MotionPlan::buildRoute(routeFor(path), 0.3F, 1.8F);
    bool ok =
        require(plan.segmentCount() == 3,
                "one streamed provider must split physical links, not certified storage seams");
    if (plan.segmentCount() != 3)
        return false;
    const auto* linkA = plan.departure(0);
    const auto* linkB = plan.departure(1);
    ok &= require(linkA && linkA->providerLink && linkA->providerLink->source == 17 && linkB
                      && linkB->providerLink && linkB->providerLink->source == 31
                      && linkA->providerLink->reference == linkB->providerLink->reference,
                  "streamed link identities remain scoped to their own snapshot");
    const auto middle = plan.segment(1);
    ok &= require(middle && middle->status() == MotionPlanStatus::certifiedGround
                      && middle->path().topology.size() == 2
                      && plan.segmentRange(1)->firstPathPoint == 2
                      && plan.segmentRange(1)->lastPathPoint == 3,
                  "merged motion retains both source views and the exact action boundary indices");
    for (std::size_t index = 0; index < plan.segmentCount(); ++index) {
        const auto leaf = plan.segment(index);
        ok &= require(leaf && leaf->constraint(),
                      "each streamed execution leaf retains its own Ground support evidence");
    }
    path.topology.back().firstPathPoint = 4;
    ok &= require(MotionPlan::buildRoute(routeFor(path), 0.3F, 1.8F).status()
                      == MotionPlanStatus::invalid,
                  "uncovered intervals between snapshots cannot be bridged implicitly");
    path.topology.back().firstPathPoint = 2;
    ok &= require(MotionPlan::buildRoute(routeFor(path), 0.3F, 1.8F).status()
                      == MotionPlanStatus::invalid,
                  "overlapping snapshot intervals are ambiguous and must be rejected");
    return ok;
}

class LinkProvider final : public INavigationProvider {
public:
    explicit LinkProvider(Path path = fixture()) : path_(std::move(path)) {}
    NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{0, 0, -1}, {16, 4, 1}};
    }
    PathResult findPath(Vec3, Vec3, const QueryOptions&) const override {
        return {PathStatus::success, path_, {}};
    }

private:
    Path path_;
};

Path continuousSnapshots(bool split = true) {
    Path path;
    path.points = {{{1, 1, 0}}, {{3, 1, 0}}, {{4, 1, 0}}, {{5, 1, 0}}, {{7, 1, 0}}};
    auto combined = std::make_shared<NavigationCorridorSnapshot>();
    for (std::size_t part = 0; part < 2; ++part) {
        auto data = split ? std::make_shared<NavigationCorridorSnapshot>() : combined;
        data->domain = navigation_domains::ground;
        data->source = split ? 41 + part : 41;
        data->bakedAgentRadius = 0.3F;
        data->bakedAgentHeight = 2;
        const float x = static_cast<float>(part) * 4;
        const auto vertex = data->vertices.size(), triangle = data->triangles.size();
        data->vertices.insert(data->vertices.end(),
                              {{x, 0, 0}, {x + 4, 0, 0}, {x + 4, 4, 0}, {x, 4, 0}});
        data->triangles.push_back({vertex, vertex + 1, vertex + 2});
        data->triangles.push_back({vertex, vertex + 2, vertex + 3});
        data->cells.push_back({split ? 1 : part + 1, vertex, 4, 4, triangle, 2, false});
        if (split)
            path.topology.emplace_back(part * 2, part * 2 + 2, std::move(data));
    }
    if (!split)
        path.topology.emplace_back(0, path.points.size() - 1, std::move(combined));
    return path;
}

bool followsContinuousSnapshots() {
    const auto path = continuousSnapshots();
    const auto plan = MotionPlan::buildRoute(routeFor(path), 0.3F, 1.8F);
    bool ok =
        require(plan.segmentCount() == 1 && plan.status() == MotionPlanStatus::certifiedGround,
                "connected snapshot seams must belong to one certified motion span");
    MotionPlanSettings bounded;
    bounded.maximumCorridorTriangles = 3;
    const auto fallback = MotionPlan::buildRoute(routeFor(path), 0.3F, 1.8F, bounded);
    ok &= require(fallback.segmentCount() == 2 && fallback.segment(0)->constraint()
                      && fallback.segment(1)->constraint(),
                  "an exhausted combined fit must preserve the separately certified leaves");
    NavigationService service;
    if (!service.registerProvider(std::make_shared<LinkProvider>(path)))
        return false;
    NavigationAgentProfile profile;
    profile.radius = 0.3F;
    profile.height = 1.8F;
    profile.maximumSpeed = 4;
    MovementControllerSettings settings;
    settings.slowdownDistance = 1;
    const auto agent = service.registerAgent(profile, settings);
    if (!agent || !service.navigate(*agent, {1, 1, 0}, {7, 1, 0}))
        return false;
    NavigationService control;
    if (!control.registerProvider(std::make_shared<LinkProvider>(continuousSnapshots(false))))
        return false;
    const auto unsplit = control.registerAgent(profile, settings);
    if (!unsplit || !control.navigate(*unsplit, {1, 1, 0}, {7, 1, 0}))
        return false;
    MovementState state;
    state.forward = {1, 0, 0};
    state.velocity = {4, 0, 0};
    // Observed positions across the storage seam: it is not a physical stopping point.
    for (const float x : {2.0F, 3.5F, 4.0F, 4.5F, 5.0F}) {
        state.position = {x, 1, 0};
        const auto output = service.update(*agent, state, 0.05F);
        const auto reference = control.update(*unsplit, state, 0.05F);
        ok &= require(output.state == NavigationServiceState::followingPath && output.movement.valid
                          && !output.movement.reachedPathEnd
                          && output.movement.desiredSpeed == reference.movement.desiredSpeed
                          && output.movement.desiredVelocity == reference.movement.desiredVelocity
                          && output.movement.desiredAcceleration
                                 == reference.movement.desiredAcceleration
                          && output.movement.desiredJerk == reference.movement.desiredJerk
                          && output.movement.target == reference.movement.target
                          && reference.movement.valid && output.movement.target.x > x,
                      "storage seams must not brake, stall or turn the agent backward");
        // Preserve full-speed checks through and beyond the seam. At x=5 the
        // original unsplit controller already brakes for the final endpoint at 7;
        // representation equivalence, rather than forbidding ordinary braking,
        // is the invariant under test. Both commands and actual derivatives agree.
        if (x < 5)
            ok &= require(output.movement.desiredSpeed >= 3.99F,
                          "the storage seam must preserve full-speed traversal");
        if (x == 3.5F)
            ok &= require(output.movement.target.x > 4,
                          "look-ahead must cross a certified storage seam");
    }
    state.position = {7, 1, 0};
    const auto braking = service.update(*agent, state, 0.05F);
    ok &= require(braking.state == NavigationServiceState::followingPath && braking.movement.valid
                      && !braking.movement.reachedPathEnd && braking.movement.desiredVelocity.x > 0
                      && braking.movement.desiredAcceleration.x < 0,
                  "the final destination must retain physical braking while the host is moving");
    // This fixture supplies observations, not a physical integration. Report actual rest before
    // expecting terminal success, just as it supplied each position across the storage seam.
    state.velocity = {};
    state.acceleration = {};
    ok &= require(service.update(*agent, state, 0.05F).state == NavigationServiceState::succeeded,
                  "the actual destination must terminate once the observed body has stopped");
    return ok;
}

bool loopBeforeAction() {
    auto path = fixture();
    path.points = {{{3, 1, 0}},
                   {{1, 1, 0}},
                   {{1, 3, 0}},
                   {{3, 3, 0}},
                   {{3, 1, 0}},
                   {{7, 1, 0}},
                   {{9, 1, 0}},
                   {{13, 1, 0}},
                   {{15, 1, 0}}};
    path.topology.front().lastPathPoint = path.points.size() - 1;
    for (auto& action : path.discontinuities) {
        action.entryPathPoint += 3;
        action.exitPathPoint += 3;
    }
    NavigationService service;
    if (!service.registerProvider(std::make_shared<LinkProvider>(path))
        || !service.registerProviderLinkHandler(navigation_domains::ground,
                                                NavigationActionRegistration::external()))
        return false;
    NavigationAgentProfile profile;
    profile.radius = 0.3F;
    profile.height = 1.8F;
    static_cast<void>(profile.actions.allow(navigation_actions::groundLink));
    const auto agent = service.registerAgent(profile);
    if (!agent
        || !service.navigate(*agent, path.points.front().position, path.points.back().position))
        return false;
    const auto plan = service.motionPlan(*agent);
    const auto leaf = plan ? plan->segment(0) : std::optional<MotionPlan>{};
    if (!require(leaf && leaf->trajectory() && leaf->status() == MotionPlanStatus::certifiedGround,
                 "the prefix before the action must be a certified Ground loop"))
        return false;
    MovementState state;
    state.position = path.points.front().position;
    for (std::size_t index = 0; index < 10; ++index) {
        const auto output = service.update(*agent, state, 0.05F);
        if (!require(output.state == NavigationServiceState::followingPath
                         && !service.pendingAction(*agent),
                     "standing at a loop's future takeoff must not dispatch its action"))
            return false;
    }
    const float length = leaf->trajectory()->length();
    for (std::size_t index = 1; index <= 500; ++index) {
        const float traversed = length * static_cast<float>(index) / 500;
        const auto sample = leaf->trajectory()->sample(traversed);
        if (!sample)
            return false;
        state.position = sample->position;
        const auto output = service.update(*agent, state, 0.05F);
        if (output.state == NavigationServiceState::executingTransition) {
            const auto action = service.pendingAction(*agent);
            return require(length - traversed <= 0.3F && action
                               && action->execution.traversal.providerLink
                               && action->execution.traversal.providerLink->reference == 2,
                           "the first action may dispatch only after its loop prefix is consumed");
        }
        if (!require(output.state == NavigationServiceState::followingPath
                         && !service.pendingAction(*agent),
                     "loop traversal must retain its pending action boundary"))
            return false;
    }
    return require(false, "the loop must eventually release its first action");
}

class RecordingAction final : public INavigationActionHandler {
public:
    explicit RecordingAction(std::shared_ptr<std::vector<NavigationProviderLink>> calls)
        : calls_(std::move(calls)) {}
    bool begin(const NavigationActionContext& context) noexcept override {
        if (!context.traversal.providerLink || context.traversal.transition != 0)
            return false;
        calls_->push_back(*context.traversal.providerLink);
        return true;
    }
    NavigationActionStatus update(const NavigationActionContext&, float) noexcept override {
        return NavigationActionStatus::succeeded;
    }
    void cancel(const NavigationActionContext&) noexcept override {}

private:
    std::shared_ptr<std::vector<NavigationProviderLink>> calls_;
};

bool observeProviderLink(NavigationService& service,
                         NavigationAgentHandle agent,
                         const NavigationServiceOutput& output,
                         MovementState& state,
                         std::vector<NavigationProviderLink>& calls,
                         bool external,
                         bool wrongLanding) {
    if (!output.transition || !output.transition->providerLink
        || service.unregisterProviderLinkHandler(navigation_domains::ground))
        return false;
    if (external) {
        const auto action = service.pendingAction(agent);
        if (!action || action->execution.request != output.request
            || service.pendingAction(agent)->execution.id != action->execution.id
            || service.completeAction({},
                                      action->execution.id,
                                      action->execution.request,
                                      NavigationActionStatus::succeeded)
            || service.completeAction(agent,
                                      action->execution.id,
                                      action->execution.request + 1,
                                      NavigationActionStatus::succeeded)
            || !service.completeAction(agent,
                                       action->execution.id,
                                       action->execution.request,
                                       NavigationActionStatus::succeeded)
            || service.completeAction(agent,
                                      action->execution.id,
                                      action->execution.request,
                                      NavigationActionStatus::succeeded)
            || service.status(agent).state != NavigationServiceState::executingTransition)
            return false;
        calls.push_back(*action->execution.traversal.providerLink);
    } else if (service.pendingAction(agent)) {
        return false;
    }
    // Simulate a host observation, not movement code: the success callback does not
    // itself alter the agent position. Wrong-floor observations must fail admission.
    state.position = output.transition->providerLink->landing;
    if (wrongLanding)
        state.position.z += 2;
    return true;
}

bool registerLinkExecutor(NavigationService& service,
                          const std::shared_ptr<std::vector<NavigationProviderLink>>& calls,
                          bool handler,
                          bool external) {
    return !handler
           || service.registerProviderLinkHandler(
               navigation_domains::ground,
               external ? NavigationActionRegistration::external()
                        : NavigationActionRegistration{
                              [calls] { return std::make_unique<RecordingAction>(calls); }, 1});
}

bool executes(bool handler, bool capability, bool wrongLanding, bool external = false) {
    NavigationService service;
    if (!service.registerProvider(std::make_shared<LinkProvider>()))
        return false;
    auto calls = std::make_shared<std::vector<NavigationProviderLink>>();
    if (!registerLinkExecutor(service, calls, handler, external))
        return false;
    NavigationAgentProfile profile;
    profile.radius = 0.3F;
    profile.height = 1.8F;
    if (capability)
        static_cast<void>(profile.actions.allow(navigation_actions::groundLink));
    const auto agent = service.registerAgent(profile);
    MovementState state;
    state.position = {1, 1, 0};
    if (!agent || !service.navigate(*agent, state.position, {15, 1, 0}))
        return false;
    const auto plan = service.motionPlan(*agent);
    if (!plan || plan->segmentCount() != 3)
        return false;
    for (int iteration = 0; iteration < 100; ++iteration) {
        const auto output = service.update(*agent, state, 0.1F);
        if (output.segmentCount != 3)
            return false;
        if (output.state == NavigationServiceState::executingTransition) {
            if (!observeProviderLink(
                    service, *agent, output, state, *calls, external, wrongLanding))
                return false;
        } else if (output.state == NavigationServiceState::failed) {
            return (!handler || !capability || wrongLanding)
                   && calls->size() == (handler && capability ? 1U : 0U);
        } else if (output.state == NavigationServiceState::succeeded) {
            return handler && capability && !wrongLanding && calls->size() == 2
                   && (*calls)[0].reference == 2 && (*calls)[1].reference == 4
                   && service.unregisterProviderLinkHandler(navigation_domains::ground);
        } else if (output.movement.valid) {
            state.position = output.movement.target;
            state.velocity = {};
            state.acceleration = {};
        }
    }
    return false;
}

bool checksAbi(const MotionPlan& plan) {
    RgnMotionPlan nativePlan;
    nativePlan.value = plan;
    RgnMotionPlanActionInfo info = RGN_MOTION_PLAN_ACTION_INFO_INIT;
    bool ok = rgn_motion_plan_get_departure(&nativePlan, 0, &info) == RGN_NAVIGATION_SUCCESS
              && info.transition == 0 && info.provider_domain == navigation_domains::ground.value()
              && info.provider_source == 17 && info.provider_reference == 2 && info.takeoff.x == 3
              && info.landing.x == 7;
    // An actual short allocation catches a write into the ABI 1.22 tail under Memcheck.
    constexpr std::size_t legacySize = 152;
    auto legacyStorage = std::make_unique<std::byte[]>(legacySize);
    auto* legacy = reinterpret_cast<RgnMotionPlanActionInfo*>(legacyStorage.get());
    legacy->struct_size = legacySize;
    legacy->struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    ok &= rgn_motion_plan_get_departure(&nativePlan, 0, legacy) == RGN_NAVIGATION_SUCCESS
          && legacy->transition == 0 && legacy->takeoff.x == 3 && legacy->guide_point_count == 0;
    legacy->struct_size = legacySize - 1;
    ok &= rgn_motion_plan_get_departure(&nativePlan, 0, legacy) == RGN_NAVIGATION_INVALID_ARGUMENT;
    return ok;
}

bool checksDispatch(const MotionPlan& plan) {
    NavigationActionSystem actions;
    auto local = std::make_shared<std::vector<NavigationProviderLink>>();
    auto global = std::make_shared<std::vector<NavigationProviderLink>>();
    if (!actions.registerProviderLinkHandler(
            navigation_domains::ground,
            {[local] { return std::make_unique<RecordingAction>(local); }, 1})
        || !actions.registerTransitionHandler(
            2, {[global] { return std::make_unique<RecordingAction>(global); }, 1}))
        return false;
    const auto execution = actions.begin(1, *plan.departure(0), {3, 1, 0});
    if (!execution || local->size() != 1 || !global->empty())
        return false;
    auto forged = *plan.departure(0);
    forged.transition = 2;
    return !actions.begin(1, forged, {3, 1, 0})
           && !actions.completeExternal(*execution, 1, NavigationActionStatus::succeeded)
           && !actions.unregisterProviderLinkHandler(navigation_domains::ground)
           && actions.update(*execution, {7, 1, 0}, 0.1F) == NavigationActionStatus::succeeded
           && actions.release(*execution)
           && actions.unregisterProviderLinkHandler(navigation_domains::ground);
}

bool checksExternalLifecycle(const MotionPlan& plan) {
    NavigationActionSystem actions;
    const auto policy = NavigationActionRegistration::external(1, 0.5F);
    if (!policy.valid() || NavigationActionRegistration::external(0).valid()
        || NavigationActionRegistration::external(1, 0).valid()
        || NavigationActionRegistration::external(1, std::numeric_limits<float>::infinity()).valid()
        || !actions.registerProviderLinkHandler(navigation_domains::ground, policy))
        return false;
    const auto traversal = *plan.departure(0);
    const auto first = actions.begin(10, traversal, {3, 1, 0});
    if (!first || actions.execution(*first)->timeoutSeconds != 0.5F
        || actions.execution(*first)->mode != NavigationActionExecutionMode::external
        || actions.begin(11, traversal, {3, 1, 0})
        || actions.completeExternal(*first, 11, NavigationActionStatus::succeeded)
        || actions.completeExternal(*first, 10, NavigationActionStatus::running)
        || actions.completeExternal(*first, 10, NavigationActionStatus::timedOut)
        || actions.completeExternal(*first, 10, NavigationActionStatus::cancelled)
        || !actions.completeExternal(*first, 10, NavigationActionStatus::succeeded)
        || actions.completeExternal(*first, 10, NavigationActionStatus::failed)
        || actions.execution(*first)->status != NavigationActionStatus::running
        || actions.release(*first)
        || actions.unregisterProviderLinkHandler(navigation_domains::ground)
        || actions.update(*first, {7, 1, 0}, 0.5F) != NavigationActionStatus::timedOut
        || actions.completeExternal(*first, 10, NavigationActionStatus::succeeded)
        || !actions.release(*first) || actions.activeCount() != 0)
        return false;
    const auto second = actions.begin(11, traversal, {3, 1, 0}, 2.0F);
    if (!second || *second == *first || actions.execution(*second)->timeoutSeconds != 2.0F
        || actions.completeExternal(*first, 10, NavigationActionStatus::succeeded)
        || actions.update(*second, {3, 1, 0}, 0.5F) != NavigationActionStatus::running
        || !actions.completeExternal(*second, 11, NavigationActionStatus::failed)
        || actions.update(*second, {3, 1, 0}, 0.1F) != NavigationActionStatus::failed
        || !actions.release(*second))
        return false;
    const auto third = actions.begin(12, traversal, {3, 1, 0});
    return third && actions.completeExternal(*third, 12, NavigationActionStatus::succeeded)
           && actions.cancel(*third)
           && actions.update(*third, {7, 1, 0}, 0.1F) == NavigationActionStatus::cancelled
           && !actions.completeExternal(*third, 12, NavigationActionStatus::succeeded)
           && actions.release(*third) && actions.activeCount() == 0
           && actions.unregisterProviderLinkHandler(navigation_domains::ground);
}

bool checksActionAbi() {
    RgnNavigationEngine engine;
    engine.value = std::make_unique<NavigationEngine>();
    if (!engine.value->registerProvider(std::make_shared<LinkProvider>()))
        return false;
    RgnNavigationActionPolicy policy = RGN_NAVIGATION_ACTION_POLICY_INIT;
    const auto domain = navigation_domains::ground.value();
    policy.require_landing_support = 2;
    if (rgn_navigation_engine_register_external_action(
            &engine, RGN_ACTION_TARGET_ACTION, 98, &policy)
        != RGN_NAVIGATION_INVALID_ARGUMENT)
        return false;
    policy.struct_size = offsetof(RgnNavigationActionPolicy, require_landing_support);
    if (rgn_navigation_engine_register_external_action(
            &engine, RGN_ACTION_TARGET_ACTION, 98, &policy)
            != RGN_NAVIGATION_SUCCESS
        || rgn_navigation_engine_unregister_external_action(&engine, RGN_ACTION_TARGET_ACTION, 98)
               != RGN_NAVIGATION_SUCCESS)
        return false;
    policy.struct_size = sizeof(policy);
    policy.require_landing_support = 1;
    if (rgn_navigation_engine_register_external_action(
            &engine, RGN_ACTION_TARGET_DOMAIN, domain, &policy)
        != RGN_NAVIGATION_SUCCESS)
        return false;
    policy.capacity = 0;
    if (rgn_navigation_engine_register_external_action(
            &engine, RGN_ACTION_TARGET_ACTION, 99, &policy)
        != RGN_NAVIGATION_INVALID_ARGUMENT)
        return false;
    NavigationAgentSettings settings;
    settings.body.radius = 0.3F;
    settings.body.height = 1.8F;
    static_cast<void>(settings.actions.allow(navigation_actions::groundLink));
    const auto agent = engine.value->createAgent(settings);
    if (!agent)
        return false;
    RgnNavigationEngineHandle handle{agent->index(), agent->generation()};
    MovementState state;
    state.support = NavigationSupportState::supported;
    state.position = {1, 1, 0};
    if (!engine.value->navigate(*agent, state.position, {15, 1, 0}))
        return false;
    std::unique_ptr<RgnNavigationAction, decltype(&rgn_navigation_action_destroy)> retained(
        nullptr, &rgn_navigation_action_destroy);
    std::size_t executed{};
    for (int iteration = 0; iteration < 100; ++iteration) {
        const auto frame = engine.value->update(*agent, state, 0.1F);
        RgnNavigationAction* captured{};
        const auto status =
            rgn_navigation_engine_capture_pending_action(&engine, &handle, &captured);
        if (status == RGN_NAVIGATION_SUCCESS) {
            retained.reset(captured);
            RgnNavigationActionInfo info = RGN_NAVIGATION_ACTION_INFO_INIT;
            RgnMotionPlanActionInfo traversal = RGN_MOTION_PLAN_ACTION_INFO_INIT;
            info.struct_size = offsetof(RgnNavigationActionInfo, require_landing_support);
            info.require_landing_support = 99;
            if (rgn_navigation_action_get_info(retained.get(), &info, &traversal)
                    != RGN_NAVIGATION_SUCCESS
                || info.require_landing_support != 99)
                return false;
            info.struct_size = sizeof(info);
            if (rgn_navigation_action_get_info(retained.get(), &info, &traversal)
                    != RGN_NAVIGATION_SUCCESS
                || info.require_landing_support != 1 || info.request_id != frame.request
                || traversal.provider_source != 17
                || traversal.provider_reference != 2 + executed * 2
                || rgn_navigation_action_copy_guide_points(retained.get(), 0, 0, nullptr)
                       != RGN_NAVIGATION_SUCCESS
                || rgn_navigation_action_copy_guide_points(retained.get(), UINT64_MAX, 1, nullptr)
                       != RGN_NAVIGATION_INVALID_ARGUMENT
                || rgn_navigation_engine_complete_action(&engine,
                                                         &handle,
                                                         info.execution_id,
                                                         info.request_id + 1,
                                                         RGN_ACTION_SUCCEEDED)
                       != RGN_NAVIGATION_INVALID_ARGUMENT
                || rgn_navigation_engine_complete_action(
                       &engine, &handle, info.execution_id, info.request_id, RGN_ACTION_SUCCEEDED)
                       != RGN_NAVIGATION_SUCCESS
                || rgn_navigation_engine_complete_action(
                       &engine, &handle, info.execution_id, info.request_id, RGN_ACTION_SUCCEEDED)
                       != RGN_NAVIGATION_INVALID_ARGUMENT)
                return false;
            state.position = {traversal.landing.x, traversal.landing.y, traversal.landing.z};
            ++executed;
        } else if (frame.state == NavigationEngineAgentState::succeeded) {
            engine.value.reset();
            RgnNavigationActionInfo info = RGN_NAVIGATION_ACTION_INFO_INIT;
            RgnMotionPlanActionInfo traversal = RGN_MOTION_PLAN_ACTION_INFO_INIT;
            return executed == 2 && status == RGN_NAVIGATION_NOT_READY && captured == nullptr
                   && rgn_navigation_action_get_info(retained.get(), &info, &traversal)
                          == RGN_NAVIGATION_SUCCESS
                   && traversal.provider_reference == 4 && traversal.landing.x == 13;
        } else if (frame.movement.valid) {
            state.position = frame.movement.target;
        }
    }
    return false;
}

bool checksExternalEngine() {
    NavigationEngine engine;
    const auto region = engine.registerProvider(std::make_shared<LinkProvider>());
    NavigationAgentSettings settings;
    settings.body.radius = 0.3F;
    settings.body.height = 1.8F;
    static_cast<void>(settings.actions.allow(navigation_actions::groundLink));
    const auto agent = engine.createAgent(settings);
    const auto other = engine.createAgent(settings);
    if (!region || !agent || !other
        || !engine.registerProviderLinkHandler(navigation_domains::ground,
                                               NavigationActionRegistration::external()))
        return false;
    MovementState state;
    state.position = {1, 1, 0};
    if (!engine.navigate(*agent, state.position, {15, 1, 0}))
        return false;
    const auto plan = engine.motionPlan(*agent);
    if (!plan)
        return false;
    for (std::size_t index = 0; index < plan->segmentCount(); ++index) {
        const auto range = plan->segmentRange(index);
        if (!range || range->providerSnapshot.expired())
            return false; // Splitting provider-local links must preserve query provenance.
    }
    for (int iteration = 0; iteration < 100; ++iteration) {
        const auto output = engine.update(*agent, state, 0.1F);
        if (const auto pending = engine.pendingAction(*agent)) {
            if (engine.completeAction(*other,
                                      pending->execution.id,
                                      pending->execution.request,
                                      NavigationActionStatus::succeeded)
                || !engine.cancel(*agent) || engine.pendingAction(*agent)
                || engine.completeAction(*agent,
                                         pending->execution.id,
                                         pending->execution.request,
                                         NavigationActionStatus::succeeded))
                return false;
            // Generation changes must also reject a late acknowledgement after agent removal.
            if (!engine.destroyAgent(*agent))
                return false;
            const auto replacement = engine.createAgent(settings);
            return replacement && !engine.pendingAction(*agent)
                   && !engine.completeAction(*agent,
                                             pending->execution.id,
                                             pending->execution.request,
                                             NavigationActionStatus::succeeded)
                   && engine.unregisterProviderLinkHandler(navigation_domains::ground);
        }
        if (output.movement.valid)
            state.position = output.movement.target;
    }
    return false;
}
} // namespace

int main() {
    if (!followsContinuousSnapshots())
        return EXIT_FAILURE;
    if (!streamedSnapshots())
        return EXIT_FAILURE;
    bool ok = true;
    auto route = routeFor(fixture());
    const auto backing = route.query.path.topology.front().geometry.snapshot;
    auto plan = MotionPlan::buildRoute(route, 0.3F, 1.8F);
    ok &= require(plan.status() == MotionPlanStatus::composite && plan.segmentCount() == 3,
                  "two selected links in one provider must create three execution portions");
    if (plan.segmentCount() != 3)
        return EXIT_FAILURE;
    for (std::size_t index = 0; index < 3; ++index) {
        const auto leaf = plan.segment(index);
        const auto range = plan.segmentRange(index);
        ok &= require(leaf && leaf->status() == MotionPlanStatus::certifiedGround
                          && leaf->path().discontinuities.empty()
                          && leaf->path().topology.front().geometry.snapshot == backing
                          && leaf->path().topology.front().geometry.cellCount == 1
                          && range->firstPathPoint == index * 2
                          && range->lastPathPoint == index * 2 + 1,
                      "all continuous floors must be fitted using disjoint shared cell views");
    }
    ok &= require(plan.departure(0)->transition == 0 && plan.departure(0)->providerLink
                      && plan.departure(0)->providerLink->reference == 2
                      && plan.departure(0)->traversalCost == 0
                      && plan.departure(1)->providerLink->reference == 4 && !plan.departure(2),
                  "local cell references must not impersonate registered transition IDs");
    ok &= require(checksAbi(plan),
                  "ABI action provenance must preserve the legacy short-output contract");
    ok &= require(checksDispatch(plan),
                  "provider-local references must never dispatch a global transition handler");
    ok &= require(
        checksExternalLifecycle(plan),
        "external acknowledgement must respect identity, capacity, timeout and cancellation");
    ok &= require(checksExternalEngine(),
                  "Engine must reject acknowledgements for another, cancelled or destroyed agent");
    ok &= require(checksActionAbi(),
                  "C action protocol must preserve ownership, identity and exact endpoints");
    auto mixed = routeFor(fixture());
    mixed.query.path.points.push_back({{19, 1, 0}});
    mixed.query.path.points.push_back({{23, 1, 0}});
    mixed.segments.push_back({2, navigation_domains::volume, 6, 7});
    TransitionTraversal external;
    external.transition = 99;
    external.fromProvider = 1;
    external.toProvider = 2;
    external.action = NavAction::fromName("test.portal");
    external.pathPointIndex = 6;
    mixed.transitions = {external};
    const auto mixedPlan = MotionPlan::buildRoute(mixed, 0.3F, 1.8F);
    ok &= require(
        mixedPlan.segmentCount() == 4 && mixedPlan.departure(0)->providerLink
            && mixedPlan.departure(1)->providerLink && mixedPlan.departure(2)->transition == 99
            && !mixedPlan.departure(2)->providerLink && !mixedPlan.departure(3)
            && mixedPlan.segmentRange(3)->firstPathPoint == 6,
        "local actions and registered inter-provider transitions must compose in execution order");
    mixed.transitions.front().providerLink = plan.departure(0)->providerLink;
    ok &= require(MotionPlan::buildRoute(mixed, 0.3F, 1.8F).status() == MotionPlanStatus::invalid,
                  "an inter-provider route descriptor must not forge a local-link identity");
    const auto detached = MotionPlan::buildRoute(routeFor(fixture()), 0.3F, 1.8F).segment(1);
    ok &= require(
        detached && detached->trajectory() && detached->constraint()->contains({8, 1, 0}),
        "a split leaf must retain its geometry after temporary parent and route destruction");
    auto terminalLanding = fixture();
    terminalLanding.points.pop_back();
    terminalLanding.topology.front().lastPathPoint = 4;
    auto terminalPlan = MotionPlan::buildRoute(routeFor(std::move(terminalLanding)), 0.3F, 1.8F);
    const auto last = terminalPlan.segment(2);
    ok &= require(last && last->path().points.size() == 1 && last->constraint()
                      && last->constraint()->contains({13, 1, 0})
                      && !last->constraint()->contains({13, 1, 2}),
                  "a one-point terminal landing must retain support evidence without a fake curve");
    route.query.path.discontinuities.front().reference = 99;
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F).status() == MotionPlanStatus::invalid,
                  "mismatched link evidence must reject the entire plan");
    route = routeFor(fixture());
    route.query.path.points[1].position.x += 0.01F;
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F).status() == MotionPlanStatus::invalid,
                  "a relocated endpoint must not silently preserve an action certificate");
    MovementController controller;
    ok &= require(!controller.setMotionPlan(MotionPlan::buildGround(fixture(), 0.3F, 1.8F)),
                  "a standalone controller must reject an unsplit link path");
    const auto continuous = plan.segment(0);
    if (!continuous || !controller.setMotionPlan(*continuous))
        return EXIT_FAILURE;
    const auto* incumbent = controller.motionPlan();
    ok &= require(!controller.setPath(fixture()) && controller.motionPlan() == incumbent,
                  "raw setPath cannot bypass the action split or replace its incumbent plan");
    RgnMovementController raw;
    raw.value = std::make_unique<MovementController>();
    if (!raw.value->setMotionPlan(*continuous))
        return EXIT_FAILURE;
    const auto* nativeIncumbent = raw.value->motionPlan();
    const RgnNavigationPath rawPath{fixture()};
    ok &=
        require(rgn_movement_controller_set_path(&raw, &rawPath) == RGN_NAVIGATION_INVALID_ARGUMENT
                    && raw.value->motionPlan() == nativeIncumbent,
                "C raw path admission preserves the native action refusal and incumbent");
    ok &= require(executes(true, true, false),
                  "service must execute both local links and resume each floor");
    ok &= loopBeforeAction();
    ok &= require(executes(true, true, true),
                  "host success on the wrong floor must fail landing admission");
    ok &= require(
        executes(true, true, false, true),
        "external execution must acknowledge both links and resume from fresh observations");
    ok &= require(executes(true, true, true, true),
                  "external success must not bypass native landing admission");
    ok &= require(executes(false, true, false),
                  "a missing physical handler must not walk across the gap");
    ok &= require(executes(true, false, false),
                  "an agent without the action capability must not execute links");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
