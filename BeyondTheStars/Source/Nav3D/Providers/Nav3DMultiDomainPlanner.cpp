#include <BeyondTheStars/Nav3D/Providers/Nav3DMultiDomainPlanner.h>

#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPath.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>
#include <queue>
#include <utility>

namespace beyond_the_stars {
namespace {

constexpr std::size_t invalidIndex = std::numeric_limits<std::size_t>::max();

struct OrientedTransition {
    NavDomainTransition transition{};
    NavProviderId from{};
    NavProviderId to{};
    Vec3 entry{};
    Vec3 exit{};
};

struct SearchNode {
    NavProviderId provider{};
    Vec3 position{};
    std::size_t orientation{invalidIndex};
};

struct SearchRecord {
    float cost{std::numeric_limits<float>::infinity()};
    std::size_t parent{invalidIndex};
    Path incomingPath;
    std::size_t orientation{invalidIndex};
    bool closed{};
};

struct QueueEntry {
    float cost{};
    std::size_t node{};
};

struct QueueGreater {
    bool operator()(const QueueEntry& lhs, const QueueEntry& rhs) const noexcept {
        return lhs.cost > rhs.cost;
    }
};

template <typename ProviderEntries>
std::shared_ptr<const INavigationProvider> findProvider(
    const ProviderEntries& providers, NavProviderId id) {
    const auto found = std::find_if(
        providers.begin(), providers.end(),
        [&](const auto& entry) { return entry.id == id; });
    return found == providers.end() ? nullptr : found->provider;
}

std::pair<std::size_t, std::size_t> appendPath(Path& combined, const Path& addition) {
    if (addition.points.empty()) return {invalidIndex, invalidIndex};
    std::size_t sourceIndex{};
    std::size_t first = combined.points.size();
    if (!combined.points.empty() &&
        distanceSquared(combined.points.back().position,
                        addition.points.front().position) < 1.0e-8F) {
        sourceIndex = 1;
        first = combined.points.size() - 1;
    }
    combined.points.insert(
        combined.points.end(),
        addition.points.begin() + static_cast<std::ptrdiff_t>(sourceIndex),
        addition.points.end());
    combined.expandedNodes += addition.expandedNodes;
    combined.lineOfSightChecks += addition.lineOfSightChecks;
    combined.hierarchyExpandedNodes += addition.hierarchyExpandedNodes;
    combined.hierarchyFallback = combined.hierarchyFallback || addition.hierarchyFallback;
    if (addition.hierarchyLayer != NodeAddress::invalidLayer &&
        (combined.hierarchyLayer == NodeAddress::invalidLayer ||
         addition.hierarchyLayer > combined.hierarchyLayer))
        combined.hierarchyLayer = addition.hierarchyLayer;
    return {first, combined.points.size() - 1};
}

} // namespace

bool NavDomainTransition::valid() const noexcept {
    return fromProvider != 0 && toProvider != 0 && fromProvider != toProvider &&
           entry.finite() && exit.finite() && std::isfinite(traversalCost) &&
           traversalCost >= 0.0F &&
           (requiredCapabilities & ~allNavCapabilities) == 0 &&
           static_cast<std::uint8_t>(action) <
               static_cast<std::uint8_t>(NavAction::count);
}

std::optional<NavProviderId> Nav3DMultiDomainPlanner::registerProvider(
    std::shared_ptr<const INavigationProvider> providerValue) {
    if (!providerValue || !providerValue->valid() || !providerValue->bounds().valid())
        return std::nullopt;
    std::unique_lock lock(mutex_);
    if (nextProviderId_ == std::numeric_limits<NavProviderId>::max())
        return std::nullopt;
    const NavProviderId id = nextProviderId_++;
    providers_.push_back({id, std::move(providerValue)});
    return id;
}

bool Nav3DMultiDomainPlanner::unregisterProvider(NavProviderId id) {
    std::unique_lock lock(mutex_);
    const std::size_t previous = providers_.size();
    std::erase_if(providers_, [&](const ProviderEntry& entry) { return entry.id == id; });
    if (providers_.size() == previous) return false;
    std::erase_if(transitions_, [&](const NavDomainTransition& transition) {
        return transition.fromProvider == id || transition.toProvider == id;
    });
    return true;
}

std::shared_ptr<const INavigationProvider> Nav3DMultiDomainPlanner::provider(
    NavProviderId id) const {
    std::shared_lock lock(mutex_);
    const auto found = std::find_if(
        providers_.begin(), providers_.end(),
        [&](const ProviderEntry& entry) { return entry.id == id; });
    return found == providers_.end() ? nullptr : found->provider;
}

std::vector<NavProviderId> Nav3DMultiDomainPlanner::providerIds() const {
    std::shared_lock lock(mutex_);
    std::vector<NavProviderId> result;
    result.reserve(providers_.size());
    for (const ProviderEntry& entry : providers_) result.push_back(entry.id);
    return result;
}

std::optional<NavTransitionId> Nav3DMultiDomainPlanner::addTransition(
    NavDomainTransition transition) {
    if (!transition.valid()) return std::nullopt;
    std::unique_lock lock(mutex_);
    const auto exists = [&](NavProviderId id) {
        return std::any_of(providers_.begin(), providers_.end(),
                           [&](const ProviderEntry& entry) { return entry.id == id; });
    };
    if (!exists(transition.fromProvider) || !exists(transition.toProvider) ||
        nextTransitionId_ == std::numeric_limits<NavTransitionId>::max())
        return std::nullopt;
    const auto from = findProvider(providers_, transition.fromProvider);
    const auto to = findProvider(providers_, transition.toProvider);
    if (!from->bounds().contains(transition.entry, 1.0e-3F) ||
        !to->bounds().contains(transition.exit, 1.0e-3F))
        return std::nullopt;
    transition.id = nextTransitionId_++;
    transitions_.push_back(transition);
    return transition.id;
}

bool Nav3DMultiDomainPlanner::updateTransition(NavDomainTransition transition) {
    if (transition.id == 0 || !transition.valid()) return false;
    std::unique_lock lock(mutex_);
    const auto found = std::find_if(
        transitions_.begin(), transitions_.end(),
        [&](const NavDomainTransition& value) { return value.id == transition.id; });
    if (found == transitions_.end()) return false;
    const auto exists = [&](NavProviderId id) {
        return std::any_of(providers_.begin(), providers_.end(),
                           [&](const ProviderEntry& entry) { return entry.id == id; });
    };
    if (!exists(transition.fromProvider) || !exists(transition.toProvider)) return false;
    const auto from = findProvider(providers_, transition.fromProvider);
    const auto to = findProvider(providers_, transition.toProvider);
    if (!from->bounds().contains(transition.entry, 1.0e-3F) ||
        !to->bounds().contains(transition.exit, 1.0e-3F))
        return false;
    *found = transition;
    return true;
}

bool Nav3DMultiDomainPlanner::removeTransition(NavTransitionId id) {
    std::unique_lock lock(mutex_);
    const std::size_t previous = transitions_.size();
    std::erase_if(transitions_, [&](const NavDomainTransition& value) {
        return value.id == id;
    });
    return transitions_.size() != previous;
}

std::vector<NavDomainTransition> Nav3DMultiDomainPlanner::transitions() const {
    std::shared_lock lock(mutex_);
    return transitions_;
}

void Nav3DMultiDomainPlanner::clear() {
    std::unique_lock lock(mutex_);
    providers_.clear();
    transitions_.clear();
}

Nav3DMultiDomainPathResult Nav3DMultiDomainPlanner::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& queryOptions,
    const Nav3DMultiDomainSettings& settings) const {
    Nav3DMultiDomainPathResult result;
    if (!start.finite() || !goal.finite() || !settings.valid()) {
        result.query = {PathStatus::invalidRequest, {}, "invalid multi-domain query"};
        return result;
    }

    std::vector<ProviderEntry> providers;
    std::vector<NavDomainTransition> transitions;
    {
        std::shared_lock lock(mutex_);
        providers = providers_;
        transitions = transitions_;
    }
    if (providers.empty() || transitions.size() > settings.maximumTransitions) {
        result.query = {transitions.size() > settings.maximumTransitions
                            ? PathStatus::budgetExceeded : PathStatus::invalidRequest,
                        {}, transitions.size() > settings.maximumTransitions
                                ? "multi-domain transition budget exceeded"
                                : "multi-domain planner has no providers"};
        return result;
    }

    std::vector<OrientedTransition> orientations;
    orientations.reserve(transitions.size() * 2U);
    const auto providerAllowed = [&](NavProviderId id) {
        const auto value = findProvider(providers, id);
        return value &&
               (settings.allowedDomains & domainBit(value->domain())) != 0;
    };
    for (const NavDomainTransition& transition : transitions) {
        const NavCapabilityMask required =
            transition.requiredCapabilities | capabilityForAction(transition.action);
        if (!transition.enabled ||
            !hasCapabilities(settings.capabilities, required) ||
            !providerAllowed(transition.fromProvider) ||
            !providerAllowed(transition.toProvider))
            continue;
        orientations.push_back({transition, transition.fromProvider,
                                transition.toProvider, transition.entry, transition.exit});
        if (transition.bidirectional)
            orientations.push_back({transition, transition.toProvider,
                                    transition.fromProvider, transition.exit, transition.entry});
    }

    std::vector<SearchNode> nodes;
    for (const ProviderEntry& entry : providers)
        if (entry.provider->valid() && providerAllowed(entry.id) &&
            entry.provider->bounds().contains(start))
            nodes.push_back({entry.id, start, invalidIndex});
    const std::size_t seedCount = nodes.size();
    if (seedCount == 0) {
        result.query = {PathStatus::invalidRequest, {},
                        "start is outside every navigation provider"};
        return result;
    }
    for (std::size_t index = 0; index < orientations.size(); ++index)
        nodes.push_back({orientations[index].to, orientations[index].exit, index});

    std::vector<SearchRecord> records(nodes.size());
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, QueueGreater> pending;
    for (std::size_t index = 0; index < seedCount; ++index) {
        records[index].cost = 0.0F;
        pending.push({0.0F, index});
    }

    float bestGoalCost = std::numeric_limits<float>::infinity();
    std::size_t bestGoalNode = invalidIndex;
    Path bestGoalPath;
    while (!pending.empty() &&
           result.highLevelExpansions < settings.maximumHighLevelExpansions) {
        const QueueEntry current = pending.top();
        pending.pop();
        SearchRecord& currentRecord = records[current.node];
        if (currentRecord.closed || current.cost > currentRecord.cost + 1.0e-5F) continue;
        if (current.cost >= bestGoalCost) break;
        currentRecord.closed = true;
        ++result.highLevelExpansions;
        const SearchNode& currentNode = nodes[current.node];
        const auto currentProvider = findProvider(providers, currentNode.provider);
        if (!currentProvider || !currentProvider->valid()) continue;

        if (currentProvider->bounds().contains(goal)) {
            PathResult finalPath = currentProvider->findPath(
                currentNode.position, goal, queryOptions);
            if (finalPath && current.cost + finalPath.path.cost < bestGoalCost) {
                bestGoalCost = current.cost + finalPath.path.cost;
                bestGoalNode = current.node;
                bestGoalPath = std::move(finalPath.path);
            }
        }

        for (std::size_t orientationIndex = 0;
             orientationIndex < orientations.size(); ++orientationIndex) {
            const OrientedTransition& orientation = orientations[orientationIndex];
            if (orientation.from != currentNode.provider) continue;
            PathResult segment = currentProvider->findPath(
                currentNode.position, orientation.entry, queryOptions);
            if (!segment) continue;
            const float candidate = current.cost + segment.path.cost +
                                    distance(orientation.entry, orientation.exit) +
                                    orientation.transition.traversalCost;
            const std::size_t nextNode = seedCount + orientationIndex;
            SearchRecord& nextRecord = records[nextNode];
            if (nextRecord.closed || candidate + 1.0e-5F >= nextRecord.cost) continue;
            nextRecord.cost = candidate;
            nextRecord.parent = current.node;
            nextRecord.incomingPath = std::move(segment.path);
            nextRecord.orientation = orientationIndex;
            pending.push({candidate, nextNode});
        }
    }

    if (bestGoalNode == invalidIndex) {
        const bool exhausted = !pending.empty() &&
                               result.highLevelExpansions >= settings.maximumHighLevelExpansions;
        result.query = {exhausted ? PathStatus::budgetExceeded : PathStatus::noPath, {},
                        exhausted ? "multi-domain expansion budget exhausted"
                                  : "no connected domain route"};
        return result;
    }

    std::vector<std::size_t> steps;
    for (std::size_t node = bestGoalNode; records[node].parent != invalidIndex;
         node = records[node].parent)
        steps.push_back(node);
    std::reverse(steps.begin(), steps.end());

    Path combined;
    for (const std::size_t node : steps) {
        const SearchRecord& record = records[node];
        const OrientedTransition& orientation = orientations[record.orientation];
        const auto sourceProvider = findProvider(providers, orientation.from);
        const auto [first, last] = appendPath(combined, record.incomingPath);
        if (first != invalidIndex)
            result.segments.push_back(
                {orientation.from, sourceProvider->domain(), first, last});
        if (combined.points.empty() ||
            distanceSquared(combined.points.back().position, orientation.entry) >= 1.0e-8F)
            combined.points.push_back({orientation.entry, 0, {}});
        if (distanceSquared(orientation.entry, orientation.exit) >= 1.0e-8F)
            combined.points.push_back({orientation.exit, 0, {}});
        result.transitions.push_back(
            {orientation.transition.id, orientation.from, orientation.to,
             orientation.transition.action, combined.points.size() - 1,
             orientation.transition.traversalCost, orientation.transition.userData});
    }
    const SearchNode& goalNode = nodes[bestGoalNode];
    const auto goalProvider = findProvider(providers, goalNode.provider);
    const auto [first, last] = appendPath(combined, bestGoalPath);
    if (first != invalidIndex)
        result.segments.push_back({goalNode.provider, goalProvider->domain(), first, last});
    combined.cost = bestGoalCost;
    result.query = {PathStatus::success, std::move(combined), {}};
    return result;
}

} // namespace beyond_the_stars
