#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/semantic/navigation_semantic.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <vector>

namespace beyond_the_stars {

bool NavAreaMetadata::valid() const noexcept {
    return static_cast<std::uint8_t>(semantic) <= static_cast<std::uint8_t>(NavSemantic::restricted)
           && std::isfinite(traversalCostMultiplier) && traversalCostMultiplier >= 1.0F;
}

std::optional<NavAreaId> NavigationSemanticLayer::addArea(Aabb bounds, NavAreaMetadata metadata) {
    if (!bounds.valid() || !metadata.valid())
        return std::nullopt;
    std::unique_lock lock(mutex_);
    if (nextId_ == std::numeric_limits<NavAreaId>::max())
        return std::nullopt;
    const NavAreaId id = nextId_++;
    areas_.push_back({id, bounds, metadata});
    ++revision_;
    return id;
}

bool NavigationSemanticLayer::updateArea(NavAreaId id, Aabb bounds, NavAreaMetadata metadata) {
    if (id == 0 || !bounds.valid() || !metadata.valid())
        return false;
    std::unique_lock lock(mutex_);
    const auto found = std::find_if(
        areas_.begin(), areas_.end(), [&](const NavAreaMatch& area) { return area.id == id; });
    if (found == areas_.end())
        return false;
    found->bounds = bounds;
    found->metadata = metadata;
    ++revision_;
    return true;
}

bool NavigationSemanticLayer::removeArea(NavAreaId id) {
    std::unique_lock lock(mutex_);
    const std::size_t previous = areas_.size();
    std::erase_if(areas_, [&](const NavAreaMatch& area) { return area.id == id; });
    if (areas_.size() == previous)
        return false;
    ++revision_;
    return true;
}

void NavigationSemanticLayer::clear() {
    std::unique_lock lock(mutex_);
    if (areas_.empty())
        return;
    areas_.clear();
    ++revision_;
}

std::optional<NavAreaMatch> NavigationSemanticLayer::area(NavAreaId id) const {
    std::shared_lock lock(mutex_);
    const auto found = std::find_if(
        areas_.begin(), areas_.end(), [&](const NavAreaMatch& area) { return area.id == id; });
    return found == areas_.end() ? std::nullopt : std::optional<NavAreaMatch>{*found};
}

std::optional<NavAreaMatch> NavigationSemanticLayer::resolve(Vec3 position) const {
    if (!position.finite())
        return std::nullopt;
    std::shared_lock lock(mutex_);
    const NavAreaMatch* selected{};
    for (const NavAreaMatch& candidate : areas_) {
        if (!candidate.bounds.contains(position))
            continue;
        if (!selected || candidate.metadata.priority > selected->metadata.priority
            || (candidate.metadata.priority == selected->metadata.priority
                && candidate.id < selected->id))
            selected = &candidate;
    }
    return selected ? std::optional<NavAreaMatch>{*selected} : std::nullopt;
}

std::vector<NavAreaMatch> NavigationSemanticLayer::areas() const {
    std::shared_lock lock(mutex_);
    return areas_;
}

std::vector<NavigationPathAnnotation> NavigationSemanticLayer::annotate(const Path& path) const {
    std::vector<NavigationPathAnnotation> result;
    result.reserve(path.points.size());
    for (std::size_t index = 0; index < path.points.size(); ++index)
        if (auto match = resolve(path.points[index].position))
            result.push_back({index, *match});
    return result;
}

std::uint64_t NavigationSemanticLayer::revision() const noexcept {
    try {
        std::shared_lock lock(mutex_);
        return revision_;
    } catch (...) {
        return 0;
    }
}

std::shared_ptr<const NavigationSemanticLayer> NavigationSemanticLayer::snapshot() const {
    auto result = std::make_shared<NavigationSemanticLayer>();
    std::shared_lock lock(mutex_);
    result->areas_ = areas_;
    result->nextId_ = nextId_;
    result->revision_ = revision_;
    return result;
}

bool NavigationSemanticPolicy::allowed(Vec3 point) const {
    if (!layer_)
        return false;
    const auto match = layer_->resolve(point);
    if (!match)
        return true;
    return (!match->metadata.blocked || settings_.allowBlockedAreas)
           && (settings_.allowedSemanticsMask & semanticBit(match->metadata.semantic)) != 0;
}

float NavigationSemanticPolicy::multiplier(Vec3 point) const {
    if (!layer_)
        return std::numeric_limits<float>::infinity();
    const auto match = layer_->resolve(point);
    return match ? match->metadata.traversalCostMultiplier : 1.F;
}

bool NavigationSemanticPolicy::allow(const Volume& volume, Int3, Int3 to) const noexcept {
    try {
        return allowed(volume.voxelCenter(to));
    } catch (...) {
        return false;
    }
}

float NavigationSemanticPolicy::cost(const Volume& volume, Int3 from, Int3 to) const noexcept {
    const float base = distance(volume.voxelCenter(from), volume.voxelCenter(to));
    try {
        return base * multiplier(volume.voxelCenter(to));
    } catch (...) {
        return std::numeric_limits<float>::infinity();
    }
}

QueryPolicyOperations NavigationSemanticPolicy::operations() const noexcept {
    return queryPolicyOperation(QueryPolicyOperation::filter)
           | queryPolicyOperation(QueryPolicyOperation::traversalCost);
}

float NavigationSemanticPolicy::evaluate(const QueryPolicyContext& context) const {
    switch (context.operation) {
        case QueryPolicyOperation::filter:
            return allowed(context.to) ? 1.F : 0.F;
        case QueryPolicyOperation::traversalCost:
            return context.defaultValue * multiplier(context.to);
        case QueryPolicyOperation::heuristic:
            return context.defaultValue;
    }
    return context.defaultValue;
}

} // namespace beyond_the_stars
