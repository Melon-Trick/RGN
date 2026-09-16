#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <cstddef>
#include <beyond_the_stars/engine/world/navigation_reference_frame_system.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

void transformPath(Path& path,
                   const NavigationTransform& transform,
                   NavigationReferenceFrameId frame) {
    for (auto& point : path.points) {
        point.position = transform.transformPoint(point.position);
        point.direction = transform.transformVector(point.direction);
        point.facingDirection = transform.transformVector(point.facingDirection);
        point.referenceFrame = frame;
    }
    for (auto& sample : path.corridor) {
        sample.center = transform.transformPoint(sample.center);
        sample.referenceFrame = frame;
    }
    for (auto& traversal : path.portalTraversals) {
        traversal.portal.exit = transform.transformPoint(traversal.portal.exit);
        traversal.portal.entry = transform.transformPoint(traversal.portal.entry);
    }
}

} // namespace

bool NavigationReferenceFrameState::valid() const noexcept {
    return id != 0 && transform.valid() && linearVelocity.finite() && angularVelocity.finite()
           && revision != 0;
}

NavigationTransform NavigationReferenceFrameState::predict(float seconds) const noexcept {
    return valid() ? transform.integrated(linearVelocity, angularVelocity, seconds)
                   : NavigationTransform{};
}

struct NavigationReferenceFrameProvider::Implementation {
    NavigationReferenceFrameId id{};
    std::shared_ptr<const INavigationProvider> localProvider;
    mutable std::shared_mutex mutex;
    NavigationTransform transform{};
    Vec3 linearVelocity{};
    Vec3 angularVelocity{};
    std::uint64_t revision{1};
};

NavigationReferenceFrameProvider::NavigationReferenceFrameProvider(
    NavigationReferenceFrameId id,
    std::shared_ptr<const INavigationProvider> localProvider,
    NavigationTransform transform,
    Vec3 linearVelocity,
    Vec3 angularVelocity)
    : implementation_(std::make_unique<Implementation>()) {
    implementation_->id = id;
    implementation_->localProvider = std::move(localProvider);
    implementation_->transform = transform;
    implementation_->linearVelocity = linearVelocity;
    implementation_->angularVelocity = angularVelocity;
}

NavigationReferenceFrameProvider::~NavigationReferenceFrameProvider() = default;
NavigationReferenceFrameProvider::NavigationReferenceFrameProvider(
    NavigationReferenceFrameProvider&&) noexcept = default;
NavigationReferenceFrameProvider&
NavigationReferenceFrameProvider::operator=(NavigationReferenceFrameProvider&&) noexcept = default;

NavDomain NavigationReferenceFrameProvider::domain() const noexcept {
    return implementation_ && implementation_->localProvider
               ? implementation_->localProvider->domain()
               : NavDomain{};
}

bool NavigationReferenceFrameProvider::valid() const noexcept {
    if (!implementation_ || !implementation_->localProvider
        || !implementation_->localProvider->valid())
        return false;
    std::shared_lock lock(implementation_->mutex);
    return implementation_->id != 0 && implementation_->transform.valid()
           && implementation_->linearVelocity.finite() && implementation_->angularVelocity.finite();
}

NavigationInspection NavigationReferenceFrameProvider::inspect(const InspectionSettings& settings) const {
    if (!valid())
        return INavigationProvider::inspect(settings);
    const auto frame = state();
    auto result = implementation_->localProvider->inspect(settings);
    result.referenceFrame = frame.id;
    result.frameRevision = frame.revision;
    for (auto& primitive : result.primitives) {
        const std::size_t count = inspectionPointCount(primitive.kind);
        for (std::size_t i = 0; i < count; ++i)
            primitive.points[i] = frame.transform.transformPoint(primitive.points[i]);
    }
    return result;
}

Aabb NavigationReferenceFrameProvider::bounds() const noexcept {
    if (!valid())
        return {};
    std::shared_lock lock(implementation_->mutex);
    return implementation_->transform.transformBounds(implementation_->localProvider->bounds());
}

PathResult NavigationReferenceFrameProvider::findPath(Vec3 start,
                                                      Vec3 goal,
                                                      const QueryOptions& options) const {
    if (!valid() || !start.finite() || !goal.finite())
        return {PathStatus::invalidRequest, {}, "invalid reference frame query"};

    NavigationTransform transform;
    NavigationReferenceFrameId id{};
    std::uint64_t revision{};
    {
        std::shared_lock lock(implementation_->mutex);
        transform = implementation_->transform;
        id = implementation_->id;
        revision = implementation_->revision;
    }
    auto result = implementation_->localProvider->findPath(
        transform.inverseTransformPoint(start), transform.inverseTransformPoint(goal), options);
    if (result) {
        transformPath(result.path, transform, id);
        result.path.referenceFrameRevisions.push_back({id, revision, transform});
    }
    return result;
}

NavigationReferenceFrameState NavigationReferenceFrameProvider::state() const noexcept {
    if (!implementation_)
        return {};
    std::shared_lock lock(implementation_->mutex);
    return {implementation_->id,
            implementation_->transform,
            implementation_->linearVelocity,
            implementation_->angularVelocity,
            implementation_->revision};
}

NavigationTransform NavigationReferenceFrameProvider::predict(float seconds) const noexcept {
    return state().predict(seconds);
}

bool NavigationReferenceFrameProvider::pathCurrent(const Path& path) const noexcept {
    const auto current = state();
    if (!current.valid())
        return false;
    bool referenced = false;
    for (const auto& item : path.referenceFrameRevisions) {
        if (item.frame != current.id)
            continue;
        referenced = true;
        if (item.revision != current.revision)
            return false;
    }
    return referenced;
}

bool NavigationReferenceFrameProvider::update(NavigationTransform transform,
                                              Vec3 linearVelocity,
                                              Vec3 angularVelocity) {
    if (!implementation_ || !transform.valid() || !linearVelocity.finite()
        || !angularVelocity.finite())
        return false;
    std::unique_lock lock(implementation_->mutex);
    if (implementation_->revision == std::numeric_limits<std::uint64_t>::max())
        return false;
    implementation_->transform = transform;
    implementation_->linearVelocity = linearVelocity;
    implementation_->angularVelocity = angularVelocity;
    ++implementation_->revision;
    return true;
}

struct NavigationReferenceFrameSystem::Implementation {
    mutable std::shared_mutex mutex;
    NavigationReferenceFrameId nextId{1};
    std::unordered_map<NavigationReferenceFrameId,
                       std::shared_ptr<NavigationReferenceFrameProvider>>
        frames;
};

NavigationReferenceFrameSystem::NavigationReferenceFrameSystem()
    : implementation_(std::make_unique<Implementation>()) {}
NavigationReferenceFrameSystem::~NavigationReferenceFrameSystem() = default;
NavigationReferenceFrameSystem::NavigationReferenceFrameSystem(
    NavigationReferenceFrameSystem&&) noexcept = default;
NavigationReferenceFrameSystem&
NavigationReferenceFrameSystem::operator=(NavigationReferenceFrameSystem&&) noexcept = default;

std::optional<NavigationReferenceFrameId> NavigationReferenceFrameSystem::registerFrame(
    std::shared_ptr<const INavigationProvider> localProvider,
    NavigationTransform transform,
    Vec3 linearVelocity,
    Vec3 angularVelocity) {
    if (!implementation_ || !localProvider || !localProvider->valid() || !transform.valid()
        || !linearVelocity.finite() || !angularVelocity.finite())
        return std::nullopt;
    std::unique_lock lock(implementation_->mutex);
    if (implementation_->nextId == std::numeric_limits<NavigationReferenceFrameId>::max())
        return std::nullopt;
    const auto id = implementation_->nextId++;
    auto provider = std::make_shared<NavigationReferenceFrameProvider>(
        id, std::move(localProvider), transform, linearVelocity, angularVelocity);
    implementation_->frames.emplace(id, std::move(provider));
    return id;
}

bool NavigationReferenceFrameSystem::updateFrame(NavigationReferenceFrameId id,
                                                 NavigationTransform transform,
                                                 Vec3 linearVelocity,
                                                 Vec3 angularVelocity) const {
    const auto selected = provider(id);
    return selected && selected->update(transform, linearVelocity, angularVelocity);
}

bool NavigationReferenceFrameSystem::removeFrame(NavigationReferenceFrameId id) {
    if (!implementation_)
        return false;
    std::unique_lock lock(implementation_->mutex);
    return implementation_->frames.erase(id) != 0;
}

void NavigationReferenceFrameSystem::clear() {
    if (!implementation_)
        return;
    std::unique_lock lock(implementation_->mutex);
    implementation_->frames.clear();
}

std::shared_ptr<NavigationReferenceFrameProvider>
NavigationReferenceFrameSystem::provider(NavigationReferenceFrameId id) const {
    if (!implementation_)
        return {};
    std::shared_lock lock(implementation_->mutex);
    const auto found = implementation_->frames.find(id);
    return found == implementation_->frames.end() ? nullptr : found->second;
}

std::optional<NavigationReferenceFrameState>
NavigationReferenceFrameSystem::frame(NavigationReferenceFrameId id) const {
    const auto selected = provider(id);
    return selected ? std::optional{selected->state()} : std::nullopt;
}

std::vector<NavigationReferenceFrameState> NavigationReferenceFrameSystem::frames() const {
    std::vector<NavigationReferenceFrameState> result;
    if (!implementation_)
        return result;
    std::shared_lock lock(implementation_->mutex);
    result.reserve(implementation_->frames.size());
    for (const auto& [id, provider] : implementation_->frames) {
        (void)id;
        result.push_back(provider->state());
    }
    std::ranges::sort(result, {}, &NavigationReferenceFrameState::id);
    return result;
}

bool NavigationReferenceFrameSystem::pathCurrent(const Path& path) const {
    if (path.referenceFrameRevisions.empty())
        return true;
    for (const auto& reference : path.referenceFrameRevisions) {
        const auto selected = provider(reference.frame);
        if (!selected || !selected->pathCurrent(path))
            return false;
    }
    return true;
}

bool NavigationReferenceFrameSystem::rebase(Path& path) const {
    for (auto& reference : path.referenceFrameRevisions) {
        const auto current = frame(reference.frame);
        if (!current || !current->valid() || !reference.transform.valid())
            return false;
        for (auto& point : path.points) {
            if (point.referenceFrame != reference.frame)
                continue;
            const Vec3 local = reference.transform.inverseTransformPoint(point.position);
            point.position = current->transform.transformPoint(local);
            point.direction = current->transform.transformVector(
                reference.transform.inverseTransformVector(point.direction));
            point.facingDirection = current->transform.transformVector(
                reference.transform.inverseTransformVector(point.facingDirection));
        }
        for (auto& sample : path.corridor) {
            if (sample.referenceFrame != reference.frame)
                continue;
            sample.center = current->transform.transformPoint(
                reference.transform.inverseTransformPoint(sample.center));
        }
        reference.revision = current->revision;
        reference.transform = current->transform;
    }
    return true;
}

} // namespace beyond_the_stars
