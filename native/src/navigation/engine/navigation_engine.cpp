#include <beyond_the_stars/navigation/engine/navigation_engine.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_settings.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_state.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_types.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/observability/navigation_diagnostics.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/providers/navigation_transition_generator.h>
#include <beyond_the_stars/navigation/runtime/agent_profile.h>
#include <beyond_the_stars/navigation/runtime/movement_controller.h>
#include <beyond_the_stars/navigation/runtime/navigation_action_system.h>
#include <beyond_the_stars/navigation/runtime/navigation_service.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>
#include <beyond_the_stars/navigation/volume/volume_builder.h>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
    #include <beyond_the_stars/navigation/ground/ground_navigation_stream.h>
#endif

#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

NavigationServiceSettings serviceSettings(const NavigationEngineSettings& settings) {
    NavigationServiceSettings result;
    result.automaticTransitions = settings.automaticTransitions;
    result.maximumDiagnosticRecords = settings.maximumDiagnosticRecords;
    return result;
}

NavigationEngineAgentState facadeState(NavigationServiceState state) noexcept {
    switch (state) {
        case NavigationServiceState::idle:
            return NavigationEngineAgentState::idle;
        case NavigationServiceState::followingPath:
            return NavigationEngineAgentState::moving;
        case NavigationServiceState::executingTransition:
            return NavigationEngineAgentState::traversing;
        case NavigationServiceState::succeeded:
            return NavigationEngineAgentState::succeeded;
        case NavigationServiceState::failed:
            return NavigationEngineAgentState::failed;
        case NavigationServiceState::cancelled:
            return NavigationEngineAgentState::cancelled;
    }
    return NavigationEngineAgentState::unknown;
}

NavigationEngineFrame facadeFrame(NavigationEngineAgentHandle agent,
                                  NavigationServiceOutput output) {
    NavigationEngineFrame frame;
    frame.agent = agent;
    frame.request = output.request;
    frame.state = facadeState(output.state);
    frame.movement = std::move(output.movement);
    frame.progress = output.progress;
    frame.traversal = std::move(output.transition);
    frame.pathStatus = output.pathStatus;
    frame.destination = output.destination;
    frame.segmentIndex = output.segmentIndex;
    frame.segmentCount = output.segmentCount;
    frame.message = std::move(output.message);
    return frame;
}

NavigationRegionResult failedRegion(NavigationEngineStatus status, std::string message) {
    NavigationRegionResult result;
    result.status = status;
    result.message = std::move(message);
    return result;
}

NavigationEngineFrame failedFrame(NavigationEngineAgentHandle agent, std::string message) {
    NavigationEngineFrame frame;
    frame.agent = agent;
    frame.message = std::move(message);
    return frame;
}

} // namespace

bool NavigationBody::valid() const noexcept {
    return std::isfinite(radius) && radius >= 0.0F && std::isfinite(height) && height > 0.0F;
}

bool NavigationMotionLimits::valid() const noexcept {
    return std::isfinite(maximumSpeed) && maximumSpeed > 0.0F && std::isfinite(maximumAcceleration)
           && maximumAcceleration > 0.0F && std::isfinite(maximumDeceleration)
           && maximumDeceleration > 0.0F && std::isfinite(maximumJerk) && maximumJerk > 0.0F
           && std::isfinite(maximumTurnRateRadians) && maximumTurnRateRadians > 0.0F;
}

bool NavigationTraversalCapabilities::valid() const noexcept {
    return std::isfinite(maximumClimb) && maximumClimb >= 0.0F && std::isfinite(maximumJumpRise)
           && maximumJumpRise >= 0.0F && std::isfinite(maximumJumpDistance)
           && maximumJumpDistance >= 0.0F && std::isfinite(maximumFallDistance)
           && maximumFallDistance >= 0.0F && maximumGeneratedLinks > 0;
}

bool NavigationAgentSettings::valid() const noexcept {
    return body.valid() && motion.valid() && !domains.empty() && tracking.valid();
}

NavigationAgentProfile NavigationAgentSettings::profile() const {
    NavigationAgentProfile result;
    result.domains = domains;
    result.actions = actions;
    result.radius = body.radius;
    result.height = body.height;
    result.maximumSpeed = motion.maximumSpeed;
    result.maximumAcceleration = motion.maximumAcceleration;
    result.maximumDeceleration = motion.maximumDeceleration;
    result.maximumJerk = motion.maximumJerk;
    result.maximumTurnRateRadians = motion.maximumTurnRateRadians;
    result.moveOnlyInFacingDirection = motion.moveOnlyInFacingDirection;
    return result;
}

#if defined(BEYONDTHESTARS_HAS_GROUND)
bool NavigationGroundSettings::valid() const noexcept {
    return body.valid() && traversal.valid() && std::isfinite(cellSize) && cellSize > 0.0F
           && std::isfinite(cellHeight) && cellHeight > 0.0F
           && std::isfinite(maximumWalkableSlopeDegrees) && maximumWalkableSlopeDegrees >= 0.0F
           && maximumWalkableSlopeDegrees < 90.0F && maximumTriangles > 0 && maximumCellCount > 0
           && maximumPathPolygons > 0 && maximumStraightPathPoints > 1;
}

GroundBuildSettings NavigationGroundSettings::buildSettings() const {
    GroundBuildSettings result;
    result.cellSize = cellSize;
    result.cellHeight = cellHeight;
    result.maximumWalkableSlopeDegrees = maximumWalkableSlopeDegrees;
    result.regionPartitioning = regionPartitioning;
    result.agentHeight = body.height;
    result.agentRadius = body.radius;
    result.maximumClimb = traversal.maximumClimb;
    result.maximumJumpRise = traversal.maximumJumpRise;
    result.maximumJumpDistance = traversal.maximumJumpDistance;
    result.maximumFallDistance = traversal.maximumFallDistance;
    result.maximumTriangles = maximumTriangles;
    result.maximumCellCount = maximumCellCount;
    result.maximumPathPolygons = maximumPathPolygons;
    result.maximumStraightPathPoints = maximumStraightPathPoints;
    result.maximumGeneratedLinks = traversal.maximumGeneratedLinks;
    return result;
}
#endif

bool NavigationEngineSettings::valid() const noexcept {
    return automaticTransitions.valid() && maximumDiagnosticRecords > 0;
}

bool NavigationConnection::valid() const noexcept {
    return from.valid() && to.valid() && entry.finite() && exit.finite()
           && std::isfinite(traversalCost) && traversalCost >= 0.0F && constraint.valid();
}

struct NavigationEngine::Implementation : engine_detail::NavigationEngineState {
    explicit Implementation(NavigationServiceSettings settings)
        : NavigationEngineState(std::move(settings)) {}
};

NavigationEngine::NavigationEngine(NavigationEngineSettings settings) {
    if (settings.valid())
        implementation_ = std::make_unique<Implementation>(serviceSettings(settings));
}

NavigationEngine::~NavigationEngine() = default;
NavigationEngine::NavigationEngine(NavigationEngine&&) noexcept = default;
NavigationEngine& NavigationEngine::operator=(NavigationEngine&&) noexcept = default;

bool NavigationEngine::valid() const noexcept {
    return implementation_ && implementation_->service.valid();
}

NavigationRegionResult
NavigationEngine::registerProvider(std::shared_ptr<const INavigationProvider> provider) {
    if (!implementation_ || !provider || !provider->valid())
        return failedRegion(NavigationEngineStatus::invalidInput,
                            "navigation provider is null or invalid");
    const NavDomain domain = provider->domain();
    const Aabb bounds = provider->bounds();
    const auto providerId = implementation_->service.registerProvider(provider);
    if (!providerId)
        return failedRegion(NavigationEngineStatus::registrationFailed,
                            "navigation service rejected the provider");
    const auto region = implementation_->regions.insert({*providerId, std::move(provider)});
    if (!region) {
        static_cast<void>(implementation_->service.unregisterProvider(*providerId));
        return failedRegion(NavigationEngineStatus::registrationFailed,
                            "navigation region registry exhausted");
    }
    return {NavigationEngineStatus::success, *region, domain, bounds, {}};
}

NavigationRegionResult NavigationEngine::addVolume(std::shared_ptr<const Volume> volume) {
    if (!volume)
        return failedRegion(NavigationEngineStatus::invalidInput, "navigation volume is null");
    return registerProvider(std::make_shared<VolumeNavigationProvider>(std::move(volume)));
}

NavigationRegionResult NavigationEngine::buildVolume(const GeometryProvider& geometry,
                                                     Aabb bounds,
                                                     const VolumeBuildSettings& settings) {
    if (!bounds.valid())
        return failedRegion(NavigationEngineStatus::invalidInput, "volume bounds are invalid");
    const BuildResult build = VolumeBuilder{}.build(bounds, geometry, settings);
    if (!build)
        return failedRegion(NavigationEngineStatus::buildFailed, build.message);
    return addVolume(build.volume);
}

NavigationRegionResult NavigationEngine::buildSurface(const GeometryProvider& geometry,
                                                      const SurfaceBuildSettings& settings) {
    if (!settings.valid())
        return failedRegion(NavigationEngineStatus::invalidInput,
                            "surface build settings are invalid");
    auto provider = std::make_shared<SurfaceNavigationProvider>();
    const SurfaceBuildResult build = provider->build(geometry, settings);
    if (!build)
        return failedRegion(NavigationEngineStatus::buildFailed, build.message);
    return registerProvider(std::move(provider));
}

#if defined(BEYONDTHESTARS_HAS_GROUND)
NavigationRegionResult NavigationEngine::buildGround(const GeometryProvider& geometry,
                                                     Aabb bounds,
                                                     const NavigationGroundSettings& settings) {
    if (!settings.valid())
        return failedRegion(NavigationEngineStatus::invalidInput, "ground build preset is invalid");
    return buildGround(geometry, bounds, settings.buildSettings());
}

NavigationRegionResult NavigationEngine::buildGround(const GeometryProvider& geometry,
                                                     Aabb bounds,
                                                     const GroundBuildSettings& settings) {
    if (!bounds.valid() || !settings.valid())
        return failedRegion(NavigationEngineStatus::invalidInput,
                            "ground bounds or build settings are invalid");
    auto provider = std::make_shared<GroundNavigationProvider>();
    const GroundBuildResult build = provider->build(geometry, bounds, settings);
    if (!build)
        return failedRegion(NavigationEngineStatus::buildFailed, build.message);
    return registerProvider(std::move(provider));
}

NavigationRegionResult
NavigationEngine::buildGroundStream(const GeometryProvider& geometry,
                                    Aabb bounds,
                                    const GroundBuildSettings& buildSettings,
                                    const GroundStreamingSettings& streamingSettings,
                                    GroundStreamingUpdate* outputUpdate) {
    auto provider = std::make_shared<GroundNavigationStream>();
    const GroundStreamingUpdate update =
        provider->synchronize(geometry, bounds, buildSettings, streamingSettings);
    if (outputUpdate)
        *outputUpdate = update;
    if (!update)
        return failedRegion(NavigationEngineStatus::buildFailed, update.message);
    return registerProvider(std::move(provider));
}

GroundStreamingUpdate
NavigationEngine::synchronizeGroundStream(NavigationRegionHandle region,
                                          const GeometryProvider& geometry,
                                          Aabb bounds,
                                          const GroundBuildSettings& buildSettings,
                                          const GroundStreamingSettings& streamingSettings) {
    if (!implementation_) {
        GroundStreamingUpdate failure;
        failure.message = "navigation engine is not initialized";
        return failure;
    }
    const auto binding = implementation_->regions.resolve(region);
    if (!binding) {
        GroundStreamingUpdate failure;
        failure.message = "region is stale or unknown";
        return failure;
    }
    const auto stream =
        std::dynamic_pointer_cast<const GroundNavigationStream>(binding->implementation);
    if (!stream) {
        GroundStreamingUpdate failure;
        failure.message = "region is not a persistent Ground stream";
        return failure;
    }
    return stream->synchronize(geometry, bounds, buildSettings, streamingSettings);
}

NavigationRegionResult NavigationEngine::replaceGround(NavigationRegionHandle region,
                                                       const GeometryProvider& geometry,
                                                       Aabb bounds,
                                                       const GroundBuildSettings& settings) {
    if (!implementation_ || !bounds.valid() || !settings.valid())
        return failedRegion(NavigationEngineStatus::invalidInput,
                            "ground replacement input is invalid");
    const auto binding = implementation_->regions.resolve(region);
    if (!binding
        || !std::dynamic_pointer_cast<const GroundNavigationProvider>(binding->implementation))
        return failedRegion(NavigationEngineStatus::notFound,
                            "region is stale or is not ground navigation");
    const Aabb previousBounds = binding->implementation->bounds();
    if (previousBounds.min != bounds.min || previousBounds.max != bounds.max)
        return failedRegion(NavigationEngineStatus::invalidInput,
                            "ground replacement must preserve logical bounds");

    auto replacement = std::make_shared<GroundNavigationProvider>();
    const GroundBuildResult build = replacement->build(geometry, bounds, settings);
    if (!build)
        return failedRegion(NavigationEngineStatus::buildFailed, build.message);
    if (!implementation_->service.replaceProvider(binding->provider, replacement)
        || !implementation_->regions.replace(region, {binding->provider, replacement}))
        return failedRegion(NavigationEngineStatus::registrationFailed,
                            "ground replacement could not be published atomically");
    return {NavigationEngineStatus::success, region, navigation_domains::ground, bounds, {}};
}

std::optional<GroundDebugSnapshot>
NavigationEngine::captureGroundDebug(NavigationRegionHandle region) const {
    if (!implementation_)
        return std::nullopt;
    const auto binding = implementation_->regions.resolve(region);
    if (!binding)
        return std::nullopt;
    const auto ground =
        std::dynamic_pointer_cast<const GroundNavigationProvider>(binding->implementation);
    if (ground)
        return ground->debugSnapshot();
    const auto stream =
        std::dynamic_pointer_cast<const GroundNavigationStream>(binding->implementation);
    return stream ? std::optional<GroundDebugSnapshot>{stream->debugSnapshot()} : std::nullopt;
}

std::optional<GroundField> NavigationEngine::groundInfo(NavigationRegionHandle region) const {
    if (!implementation_)
        return std::nullopt;
    const auto binding = implementation_->regions.resolve(region);
    if (!binding)
        return std::nullopt;
    const auto ground =
        std::dynamic_pointer_cast<const GroundNavigationProvider>(binding->implementation);
    if (ground)
        return ground->field();
    const auto stream =
        std::dynamic_pointer_cast<const GroundNavigationStream>(binding->implementation);
    return stream ? std::optional<GroundField>{stream->field()} : std::nullopt;
}
#endif

bool NavigationEngine::removeRegion(NavigationRegionHandle region) {
    if (!implementation_)
        return false;
    const auto binding = implementation_->regions.resolve(region);
    if (!binding || !implementation_->service.unregisterProvider(binding->provider))
        return false;
    return implementation_->regions.erase(region);
}

std::optional<NavigationEngineAgentHandle>
NavigationEngine::createAgent(const NavigationAgentSettings& settings) {
    if (!implementation_ || !settings.valid())
        return std::nullopt;
    const auto serviceAgent =
        implementation_->service.registerAgent(settings.profile(), settings.tracking);
    if (!serviceAgent)
        return std::nullopt;
    const auto agent = implementation_->agents.insert({*serviceAgent});
    if (!agent) {
        static_cast<void>(implementation_->service.unregisterAgent(*serviceAgent));
        return std::nullopt;
    }
    return agent;
}

bool NavigationEngine::destroyAgent(NavigationEngineAgentHandle agent) {
    if (!implementation_)
        return false;
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding || !implementation_->service.unregisterAgent(binding->serviceAgent))
        return false;
    return implementation_->agents.erase(agent);
}

NavigationStartResult NavigationEngine::navigate(NavigationEngineAgentHandle agent,
                                                 Vec3 currentPosition,
                                                 Vec3 destination) {
    return navigate(agent, currentPosition, destination, {});
}

NavigationStartResult NavigationEngine::navigate(NavigationEngineAgentHandle agent,
                                                 Vec3 currentPosition,
                                                 Vec3 destination,
                                                 const NavigationRequestSettings& settings) {
    if (!implementation_ || !currentPosition.finite() || !destination.finite() || !settings.valid())
        return {NavigationEngineStatus::invalidInput,
                {},
                PathStatus::invalidRequest,
                "agent, positions or request settings are invalid"};
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return {NavigationEngineStatus::notFound,
                {},
                PathStatus::invalidRequest,
                "unknown or stale navigation agent"};
    NavigationServiceRequestSettings requestSettings;
    requestSettings.pathfinding = settings.pathfinding;
    requestSettings.routing = settings.routing;
    const auto request = implementation_->service.navigate(
        binding->serviceAgent, currentPosition, destination, std::move(requestSettings));
    if (!request) {
        const NavigationServiceOutput output =
            implementation_->service.status(binding->serviceAgent);
        return {NavigationEngineStatus::noRoute, {}, output.pathStatus, output.message};
    }
    const NavigationServiceOutput output = implementation_->service.status(binding->serviceAgent);
    if (output.state == NavigationServiceState::failed)
        return {NavigationEngineStatus::noRoute, *request, output.pathStatus, output.message};
    if (output.state == NavigationServiceState::cancelled)
        return {NavigationEngineStatus::cancelled, *request, output.pathStatus, output.message};
    return {NavigationEngineStatus::success, *request, output.pathStatus, output.message};
}

bool NavigationEngine::cancel(NavigationEngineAgentHandle agent) {
    if (!implementation_)
        return false;
    const auto binding = implementation_->agents.resolve(agent);
    return binding && implementation_->service.cancel(binding->serviceAgent);
}

void NavigationEngine::cancelAll() {
    if (implementation_)
        implementation_->service.cancelAll();
}

NavigationEngineFrame NavigationEngine::update(NavigationEngineAgentHandle agent,
                                               const MovementState& state,
                                               float deltaTime) {
    if (!implementation_)
        return failedFrame(agent, "navigation engine is invalid");
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return failedFrame(agent, "unknown or stale navigation agent");
    return facadeFrame(agent,
                       implementation_->service.update(binding->serviceAgent, state, deltaTime));
}

NavigationEngineFrame NavigationEngine::status(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return failedFrame(agent, "navigation engine is invalid");
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return failedFrame(agent, "unknown or stale navigation agent");
    return facadeFrame(agent, implementation_->service.status(binding->serviceAgent));
}

std::optional<NavigationRouteView>
NavigationEngine::route(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return std::nullopt;
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return std::nullopt;
    auto result = implementation_->service.route(binding->serviceAgent);
    if (!result)
        return std::nullopt;
    NavigationRouteView view;
    view.status = result->query.status;
    view.path = std::move(result->query.path);
    view.segmentCount = result->segments.size();
    view.transitionCount = result->transitions.size();
    view.highLevelExpansions = result->highLevelExpansions;
    view.message = std::move(result->query.message);
    return view;
}

std::optional<NavTransitionId>
NavigationEngine::connectRegions(const NavigationConnection& connection) {
    if (!implementation_ || !connection.valid())
        return std::nullopt;
    const auto from = implementation_->regions.resolve(connection.from);
    const auto to = implementation_->regions.resolve(connection.to);
    if (!from || !to)
        return std::nullopt;
    NavDomainTransition transition;
    transition.fromProvider = from->provider;
    transition.toProvider = to->provider;
    transition.entry = connection.entry;
    transition.exit = connection.exit;
    transition.action = connection.action;
    transition.traversalCost = connection.traversalCost;
    transition.bidirectional = connection.bidirectional;
    transition.enabled = connection.enabled;
    transition.userData = connection.userData;
    transition.constraint = connection.constraint;
    return implementation_->service.addTransition(std::move(transition));
}

bool NavigationEngine::registerTraversalAction(
    NavAction action,
    NavigationActionRegistration registration) { // NOLINT(performance-unnecessary-value-param)
    return implementation_
           && implementation_->service.registerActionHandler(action, std::move(registration));
}

bool NavigationEngine::unregisterTraversalAction(NavAction action) {
    return implementation_ && implementation_->service.unregisterActionHandler(action);
}

std::size_t NavigationEngine::regionCount() const noexcept {
    return implementation_ ? implementation_->regions.size() : 0;
}

std::size_t NavigationEngine::agentCount() const noexcept {
    return implementation_ ? implementation_->agents.size() : 0;
}

NavigationTransitionGenerationReport NavigationEngine::automaticTransitionReport() const {
    return implementation_ ? implementation_->service.automaticTransitionReport()
                           : NavigationTransitionGenerationReport{};
}

std::vector<NavigationLogRecord> NavigationEngine::diagnosticRecords() const {
    return implementation_ ? implementation_->service.diagnostics()
                           : std::vector<NavigationLogRecord>{};
}

void NavigationEngine::clearDiagnostics() noexcept {
    if (implementation_)
        implementation_->service.clearDiagnostics();
}

} // namespace beyond_the_stars
