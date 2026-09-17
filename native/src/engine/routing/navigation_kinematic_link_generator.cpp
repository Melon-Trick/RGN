#include <beyond_the_stars/engine/routing/navigation_kinematic_link_generator.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/navigation_kinematic_link_builder.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars {

NavigationKinematicLinkReport NavigationKinematicLinkGenerator::generateBallistic(
    MultiDomainPlanner& planner,
    const TrajectoryConstraint& collision,
    const NavigationKinematicLinkSettings& settings) {
    NavigationKinematicLinkReport report;
    if (!settings.valid()) {
        report.status = PathStatus::invalidRequest;
        return report;
    }
    const auto ids = planner.providerIds();
    std::vector<NavigationKinematicLinkSource> sources;
    std::vector<std::shared_ptr<const VolumeNavigationProvider>> owners;
    sources.reserve(ids.size());
    owners.reserve(ids.size());
    for (const auto id : ids) {
        auto provider =
            std::dynamic_pointer_cast<const VolumeNavigationProvider>(planner.provider(id));
        std::shared_ptr<const Volume> snapshot;
        if (provider && provider->volume())
            snapshot = provider->volume()->immutableSnapshot();
        sources.push_back({id, std::move(snapshot)});
        owners.push_back(std::move(provider));
    }
    const auto collisionStamp = collision.stamp();
    auto candidates =
        NavigationKinematicLinkBuilder::generateBallistic(sources, collision, settings);
    report.diagnostics = candidates.diagnostics;
    if (report.diagnostics.staleCollision || collision.stamp() != collisionStamp) {
        report.status = PathStatus::staleVolume;
        return report;
    }
    report.links.reserve(candidates.links.size());
    if (candidates.links.empty())
        return report;

    // Candidate construction is read-only and outside the writer scope. Reject changed inputs
    // before publishing; graph readers see all committed links or none, never a partial batch.
    auto transaction = planner.beginGraphTransaction();
    if (collision.stamp() != collisionStamp) {
        report.status = PathStatus::staleVolume;
        return report;
    }
    for (std::size_t index = 0; index < sources.size(); ++index) {
        if (!owners[index])
            continue;
        if (planner.provider(sources[index].provider) != owners[index]
            || owners[index]->volume()->revision() != sources[index].volume->revision()) {
            report.status = PathStatus::staleVolume;
            return report;
        }
    }
    for (auto& candidate : candidates.links) {
        const auto id = planner.addTransition(std::move(candidate));
        if (!id) {
            report.links.clear();
            report.status = PathStatus::invalidRequest;
            return report;
        }
        report.links.push_back(*id);
    }
    transaction.commit();
    return report;
}

namespace {
template <class Build>
std::optional<NavTransitionId> publishGuided(MultiDomainPlanner& planner,
                                             NavProviderId from,
                                             NavProviderId to,
                                             const TrajectoryConstraint& collision,
                                             Build&& build) {
    const auto fromProvider = planner.provider(from);
    const auto toProvider = planner.provider(to);
    if (!fromProvider || !toProvider)
        return std::nullopt;
    const auto fromRevision = fromProvider->queryRevision();
    const auto toRevision = toProvider->queryRevision();
    if (!fromRevision || !toRevision)
        return std::nullopt;
    const auto collisionStamp = collision.stamp();
    auto candidate = std::forward<Build>(build)();
    if (!candidate)
        return std::nullopt;
    auto transaction = planner.beginGraphTransaction();
    if (collision.stamp() != collisionStamp || planner.provider(from) != fromProvider
        || planner.provider(to) != toProvider || fromProvider->queryRevision() != fromRevision
        || toProvider->queryRevision() != toRevision)
        return std::nullopt;
    const auto result = planner.addTransition(std::move(*candidate));
    if (result)
        transaction.commit();
    return result;
}
} // namespace

std::optional<NavTransitionId>
NavigationKinematicLinkGenerator::addGuided(MultiDomainPlanner& planner,
                                            NavProviderId from,
                                            NavProviderId to,
                                            const TrajectoryConstraint& collision,
                                            std::vector<Vec3> guidePoints,
                                            float maximumSpeed,
                                            float agentRadius,
                                            NavAction action,
                                            bool bidirectional,
                                            float traversalCost) {
    return publishGuided(planner, from, to, collision, [&] {
        return NavigationKinematicLinkBuilder::buildGuided(from,
                                                           to,
                                                           collision,
                                                           std::move(guidePoints),
                                                           maximumSpeed,
                                                           agentRadius,
                                                           action,
                                                           bidirectional,
                                                           traversalCost);
    });
}

std::optional<NavTransitionId>
NavigationKinematicLinkGenerator::addGuided(MultiDomainPlanner& planner,
                                            NavDomainTransition transition,
                                            const TrajectoryConstraint& collision,
                                            float agentRadius) {
    return publishGuided(planner, transition.fromProvider, transition.toProvider, collision, [&] {
        return NavigationKinematicLinkBuilder::validateGuided(transition, collision, agentRadius)
                   ? std::make_optional(std::move(transition))
                   : std::nullopt;
    });
}

} // namespace beyond_the_stars
