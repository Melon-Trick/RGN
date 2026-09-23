#include <beyond_the_stars/engine/diagnostics/navigation_diagnostics.h>
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_state.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/region_publication.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/volume_query_capabilities.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/navigation/surface/surface_query_capabilities.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>

#include <cstdint>

#include "beyond_the_stars/navigation/foundation/memory/budget_allocator.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_query_capabilities.h>
#endif
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>
#include <beyond_the_stars/world/volume/volume.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>
#include <beyond_the_stars/world/volume/volume_builder.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace beyond_the_stars {

using engine_detail::failedRegion;

std::optional<QueryCapabilities>
NavigationEngine::builtinQueryCapabilities(NavDomain domain) noexcept {
    if (domain == navigation_domains::volume)
        return navigation_detail::volumeQueryCapabilities();
    if (domain == navigation_domains::surface)
        return navigation_detail::surfaceQueryCapabilities();
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (domain == navigation_domains::ground)
        return navigation_detail::groundQueryCapabilities();
#endif
    return std::nullopt;
}

std::optional<QueryCapabilities>
NavigationEngine::queryCapabilities(NavigationRegionHandle region) const {
    if (!implementation_)
        return std::nullopt;
    const auto binding = implementation_->regions.resolve(region);
    if (!binding || !binding->implementation)
        return std::nullopt;
    return binding->implementation->queryCapabilities();
}

std::optional<NavigationInspection>
NavigationEngine::inspect(NavigationRegionHandle region, const InspectionSettings& settings) const {
    if (!implementation_)
        return std::nullopt;
    const auto binding = implementation_->regions.resolve(region);
    if (!binding || !binding->implementation)
        return std::nullopt;
    return binding->implementation->inspect(settings);
}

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
    return body.valid() && motion.valid() && !domains.empty() && tracking.valid()
           && observation.valid();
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

bool NavigationEngineSettings::valid() const noexcept {
    return automaticTransitions.valid() && maximumDiagnosticRecords > 0 && workerCount > 0
           && maximumQueuedJobs > 0 && std::isfinite(nearAgentDistance) && nearAgentDistance > 0.0F
           && nearAgentPriorityBoost >= 0 && temporaryObstacles.valid();
}

bool NavigationConnection::valid() const noexcept {
    return from.valid() && to.valid() && entry.finite() && exit.finite()
           && std::isfinite(traversalCost) && traversalCost >= 0.0F && constraint.valid();
}

NavigationEngine::NavigationEngine(NavigationEngineSettings settings) {
    if (settings.valid())
        implementation_ = std::make_unique<Implementation>(std::move(settings));
}

NavigationEngine::~NavigationEngine() = default;
NavigationEngine::NavigationEngine(NavigationEngine&&) noexcept = default;
NavigationEngine& NavigationEngine::operator=(NavigationEngine&&) noexcept = default;

bool NavigationEngine::valid() const noexcept {
    return implementation_ && implementation_->service.valid();
}

bool NavigationEngine::setCongestion(std::shared_ptr<const NavigationCongestion> congestion) {
    if (!implementation_
        || (congestion
            && (congestion->scope() != CongestionScope::world || !congestion->capture())))
        return false;
    std::scoped_lock lock(implementation_->operationMutex);
    implementation_->congestion = std::move(congestion);
    return true;
}

bool NavigationEngine::collectCongestion(std::shared_ptr<NavigationCongestion> congestion,
                                         TrajectoryConstraintStamp stamp,
                                         double seconds,
                                         float padding,
                                         float pressure) {
    if (!implementation_ || !congestion || congestion->scope() != CongestionScope::world
        || !std::isfinite(padding) || padding < 0 || !std::isfinite(pressure) || pressure < 0)
        return false;
    std::scoped_lock lock(implementation_->operationMutex);
    foundation_detail::BudgetVector<NavigationCongestionObservation> observations{
        implementation_->registryMemory.get()};
    observations.reserve(implementation_->liveAgents.size());
    for (const auto agent : implementation_->liveAgents) {
        const auto binding = implementation_->agents.resolve(agent);
        if (!binding || !binding->runtime || !binding->runtime->hasObservation)
            continue;
        const auto& runtime = *binding->runtime;
        const float radius = runtime.settings.body.radius + padding;
        const Vec3 extent{radius, radius, radius};
        const auto id = (static_cast<std::uint64_t>(agent.generation()) << 32U) | agent.index();
        observations.push_back({id,
                                {runtime.lastPosition - extent, runtime.lastPosition + extent},
                                pressure,
                                seconds});
    }
    if (!congestion->collect(stamp, seconds, observations))
        return false;
    implementation_->congestion = std::move(congestion);
    return true;
}

NavigationRegionResult
NavigationEngine::registerProvider(std::shared_ptr<const INavigationProvider> provider) {
    return registerProvider(std::move(provider), {});
}

NavigationRegionResult
NavigationEngine::registerProvider(std::shared_ptr<const INavigationProvider> provider,
                                   const NavigationRegionPolicy& policy) {
    if (!implementation_ || !provider || !provider->valid())
        return failedRegion(NavigationEngineStatus::invalidInput,
                            "navigation provider is null or invalid");
    if (!policy.valid())
        return failedRegion(NavigationEngineStatus::invalidInput,
                            "navigation region policy is invalid");
    engine_detail::RegionRegistration registration;
    registration.binding.authoritativeBounds = provider->bounds();
    registration.binding.implementation = std::move(provider);
    registration.policy = policy;
    NavigationRegionResult failure;
    auto result = engine_detail::RegionPublication::publish(
        *implementation_, std::span(&registration, 1), failure);
    return result.empty() ? std::move(failure) : std::move(result.front());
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
    NavigationRegionResult result = addVolume(build.volume);
    if (result) {
        auto binding = implementation_->regions.resolve(result.region);
        if (binding) {
            binding->mutableVolume = build.volume;
            static_cast<void>(implementation_->regions.replace(result.region, std::move(*binding)));
        }
    }
    return result;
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

bool NavigationEngine::removeRegion(NavigationRegionHandle region) {
    if (!implementation_)
        return false;
    const auto binding = implementation_->regions.resolve(region);
    if (!binding)
        return false;
    std::scoped_lock operationLock(implementation_->operationMutex);
    if (!implementation_->service.unregisterProvider(binding->provider)
        || !implementation_->regions.erase(region))
        return false;
    std::erase(implementation_->liveRegions, region);
    return true;
}

std::optional<NavTransitionId>
NavigationEngine::connectRegions(const NavigationConnection& connection) {
    return connectRegionsImpl(connection, nullptr, 0.0F);
}

std::optional<NavTransitionId>
NavigationEngine::connectGuidedRegions(const NavigationConnection& connection,
                                       const TrajectoryConstraint& collision,
                                       float agentRadius) {
    return connectRegionsImpl(connection, &collision, agentRadius);
}

std::optional<NavTransitionId>
NavigationEngine::connectRegionsImpl(const NavigationConnection& connection,
                                     const TrajectoryConstraint* collision,
                                     float agentRadius) {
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
    return collision ? implementation_->service.addGuidedTransition(
                           std::move(transition), *collision, agentRadius)
                     : implementation_->service.addTransition(std::move(transition));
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

bool NavigationEngine::registerTransitionHandler(NavTransitionId transition,
                                                 NavigationActionRegistration registration) {
    return implementation_
           && implementation_->service.registerTransitionHandler(transition,
                                                                 std::move(registration));
}

bool NavigationEngine::unregisterTransitionHandler(NavTransitionId transition) {
    return implementation_ && implementation_->service.unregisterTransitionHandler(transition);
}

bool NavigationEngine::registerProviderLinkHandler(NavDomain domain,
                                                   NavigationActionRegistration registration) {
    return implementation_
           && implementation_->service.registerProviderLinkHandler(domain, std::move(registration));
}

bool NavigationEngine::unregisterProviderLinkHandler(NavDomain domain) {
    return implementation_ && implementation_->service.unregisterProviderLinkHandler(domain);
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
