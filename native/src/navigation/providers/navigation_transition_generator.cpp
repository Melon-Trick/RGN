#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/providers/navigation_transition_generator.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <unordered_set>
#include <vector>

namespace beyond_the_stars {
namespace {

float boundsDistance(const Aabb& first, const Aabb& second) noexcept {
    const float dx = std::max({first.min.x - second.max.x, second.min.x - first.max.x, 0.0F});
    const float dy = std::max({first.min.y - second.max.y, second.min.y - first.max.y, 0.0F});
    const float dz = std::max({first.min.z - second.max.z, second.min.z - first.max.z, 0.0F});
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

Vec3 insetTowards(Vec3 point, Vec3 target, float amount) noexcept {
    const Vec3 delta = target - point;
    const float length = delta.length();
    return length > 1.0e-6F ? point + delta * (std::min(amount, length * 0.5F) / length) : point;
}

bool duplicate(const std::vector<NavDomainTransition>& transitions,
               NavProviderId first,
               NavProviderId second,
               Vec3 entry,
               Vec3 exit,
               float tolerance) {
    const float toleranceSquared = tolerance * tolerance;
    return std::ranges::any_of(transitions, [=](const NavDomainTransition& item) {
        const bool sameDirection = item.fromProvider == first && item.toProvider == second;
        const bool reverseDirection =
            item.bidirectional && item.fromProvider == second && item.toProvider == first;
        return (sameDirection && distanceSquared(item.entry, entry) <= toleranceSquared
                && distanceSquared(item.exit, exit) <= toleranceSquared)
               || (reverseDirection && distanceSquared(item.entry, exit) <= toleranceSquared
                   && distanceSquared(item.exit, entry) <= toleranceSquared);
    });
}

NavigationTransitionGenerationReport
generateTransitions(MultiDomainPlanner& planner,
                    const NavigationTransitionGenerationSettings& settings,
                    const QueryOptions& validationOptions,
                    std::span<const NavProviderId> requiredProviders) {
    NavigationTransitionGenerationReport report;
    if (!settings.valid() || !validationOptions.valid())
        return report;

    const auto ids = planner.providerIds();
    std::unordered_set<NavProviderId> required;
    required.reserve(requiredProviders.size());
    for (const NavProviderId provider : requiredProviders) {
        if (std::ranges::find(ids, provider) == ids.end()) {
            ++report.rejectedByValidation;
            return report;
        }
        required.insert(provider);
    }
    const bool filterProviders = !required.empty() && required.size() != ids.size();
    auto knownTransitions = planner.transitions();
    for (std::size_t firstIndex = 0; firstIndex < ids.size(); ++firstIndex) {
        for (std::size_t secondIndex = firstIndex + 1; secondIndex < ids.size(); ++secondIndex) {
            if (filterProviders && !required.contains(ids[firstIndex])
                && !required.contains(ids[secondIndex]))
                continue;
            if (report.consideredProviderPairs >= settings.maximumProviderPairs) {
                report.pairBudgetExhausted = true;
                return report;
            }
            if (report.generatedTransitions.size() >= settings.maximumGeneratedTransitions) {
                report.transitionBudgetExhausted = true;
                return report;
            }
            ++report.consideredProviderPairs;
            const auto first = planner.provider(ids[firstIndex]);
            const auto second = planner.provider(ids[secondIndex]);
            if (!first || !second || !first->valid() || !second->valid()) {
                ++report.rejectedByValidation;
                continue;
            }
            if (settings.requireMatchingDomains && first->domain() != second->domain()) {
                ++report.rejectedByDomain;
                continue;
            }
            const Aabb firstBounds = first->bounds();
            const Aabb secondBounds = second->bounds();
            const float gap = boundsDistance(firstBounds, secondBounds);
            if (gap > settings.maximumGap) {
                ++report.rejectedByDistance;
                continue;
            }

            Vec3 entry = firstBounds.closestPoint(secondBounds.center());
            Vec3 exit = secondBounds.closestPoint(entry);
            entry = firstBounds.closestPoint(exit);
            entry = insetTowards(entry, firstBounds.center(), settings.endpointInset);
            exit = insetTowards(exit, secondBounds.center(), settings.endpointInset);

            if (settings.validateEndpoints) {
                const PathResult firstProjection = first->findPath(entry, entry, validationOptions);
                const PathResult secondProjection = second->findPath(exit, exit, validationOptions);
                if (!firstProjection || firstProjection.path.points.empty() || !secondProjection
                    || secondProjection.path.points.empty()) {
                    ++report.rejectedByValidation;
                    continue;
                }
                entry = firstProjection.path.points.front().position;
                exit = secondProjection.path.points.front().position;
            }
            const float duplicateTolerance = std::max(1.0e-4F, settings.endpointInset * 0.5F);
            if (duplicate(knownTransitions,
                          ids[firstIndex],
                          ids[secondIndex],
                          entry,
                          exit,
                          duplicateTolerance)) {
                ++report.duplicateTransitions;
                continue;
            }

            NavDomainTransition transition;
            transition.fromProvider = ids[firstIndex];
            transition.toProvider = ids[secondIndex];
            transition.entry = entry;
            transition.exit = exit;
            transition.action = settings.action;
            transition.traversalCost =
                settings.baseTraversalCost + distance(entry, exit) * settings.costPerUnit;
            transition.bidirectional = settings.bidirectional;
            const auto id = planner.addTransition(transition);
            if (!id) {
                ++report.rejectedByValidation;
                continue;
            }
            transition.id = *id;
            knownTransitions.push_back(transition);
            report.generatedTransitions.push_back(*id);
        }
    }
    return report;
}

} // namespace

bool NavigationTransitionGenerationSettings::valid() const noexcept {
    return std::isfinite(maximumGap) && maximumGap >= 0.0F && std::isfinite(endpointInset)
           && endpointInset >= 0.0F && std::isfinite(baseTraversalCost) && baseTraversalCost >= 0.0F
           && std::isfinite(costPerUnit) && costPerUnit >= 0.0F && maximumProviderPairs > 0
           && maximumGeneratedTransitions > 0;
}

NavigationTransitionGenerationReport
NavigationTransitionGenerator::generate(MultiDomainPlanner& planner,
                                        const NavigationTransitionGenerationSettings& settings,
                                        const QueryOptions& validationOptions) {
    return generateTransitions(planner, settings, validationOptions, {});
}

NavigationTransitionGenerationReport NavigationTransitionGenerator::generateForProvider(
    MultiDomainPlanner& planner,
    NavProviderId provider,
    const NavigationTransitionGenerationSettings& settings,
    const QueryOptions& validationOptions) {
    return generateTransitions(planner, settings, validationOptions, std::span{&provider, 1U});
}

NavigationTransitionGenerationReport NavigationTransitionGenerator::generateForProviders(
    MultiDomainPlanner& planner,
    std::span<const NavProviderId> providers,
    const NavigationTransitionGenerationSettings& settings,
    const QueryOptions& validationOptions) {
    return generateTransitions(planner, settings, validationOptions, providers);
}

} // namespace beyond_the_stars
