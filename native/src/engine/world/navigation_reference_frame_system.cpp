#include <beyond_the_stars/engine/world/navigation_reference_frame_system.h>
#include <beyond_the_stars/navigation/foundation/inspection_writer.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <cstddef>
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
class FramedQueryPolicy final : public NavigationQueryPolicy {
public:
    FramedQueryPolicy(std::shared_ptr<const NavigationQueryPolicy> policy,
                      NavigationTransform transform,
                      std::uint64_t frame,
                      std::uint64_t revision)
        : policy_(std::move(policy)), transform_(transform), frame_(frame), revision_(revision) {}
    QueryPolicyOperations operations() const noexcept override {
        return policy_->operations();
    }
    float evaluate(const QueryPolicyContext& context) const override {
        auto world = context;
        world.from = transform_.transformPoint(context.from);
        world.to = transform_.transformPoint(context.to);
        world.referenceFrame = frame_;
        world.frameRevision = revision_;
        return policy_->evaluate(world);
    }

private:
    std::shared_ptr<const NavigationQueryPolicy> policy_;
    NavigationTransform transform_;
    std::uint64_t frame_, revision_;
};
} // namespace
namespace {

template <class TransformPoint>
void transformTopology(Path& path,
                       TransformPoint&& transformPoint,
                       NavigationReferenceFrameId frame,
                       std::uint64_t revision,
                       bool matchingFrameOnly) {
    std::unordered_map<const NavigationCorridorSnapshot*,
                       std::shared_ptr<const NavigationCorridorSnapshot>>
        transformed;
    for (auto& span : path.topology) {
        const auto& original = span.geometry.snapshot;
        if (!original || (matchingFrameOnly && original->referenceFrame != frame))
            continue;
        auto found = transformed.find(original.get());
        if (found == transformed.end()) {
            auto copy = std::make_shared<NavigationCorridorSnapshot>(*original);
            for (auto& vertex : copy->vertices)
                vertex = transformPoint(vertex);
            copy->referenceFrame = frame;
            copy->frameRevision = revision;
            found = transformed.emplace(original.get(), std::move(copy)).first;
        }
        span.geometry.snapshot = found->second;
    }
}

void transformPath(Path& path,
                   const NavigationTransform& transform,
                   NavigationReferenceFrameId frame,
                   std::uint64_t revision) {
    transformTopology(
        path, [&](Vec3 point) { return transform.transformPoint(point); }, frame, revision, false);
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
    std::uint64_t queryGeneration{1};
    std::uint64_t observedFrameRevision{};
    std::optional<std::uint64_t> observedLocalRevision;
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

std::uint64_t NavigationReferenceFrameProvider::revision() const noexcept {
    return queryRevision().value_or(0);
}

std::optional<std::uint64_t> NavigationReferenceFrameProvider::queryRevision() const noexcept {
    if (!implementation_ || !implementation_->localProvider)
        return std::nullopt;
    // Host callbacks can update the frame: never invoke them under its publication lock.
    const auto local = implementation_->localProvider->queryRevision();
    if (!local)
        return std::nullopt;
    std::unique_lock lock(implementation_->mutex);
    auto& state = *implementation_;
    if (state.observedLocalRevision != local || state.observedFrameRevision != state.revision) {
        if (state.queryGeneration == std::numeric_limits<std::uint64_t>::max())
            return std::nullopt;
        ++state.queryGeneration;
        state.observedLocalRevision = local;
        state.observedFrameRevision = state.revision;
    }
    return state.queryGeneration;
}

QueryCapabilities NavigationReferenceFrameProvider::queryCapabilities() const noexcept {
    return implementation_ && implementation_->localProvider
               ? implementation_->localProvider->queryCapabilities()
               : QueryCapabilities{};
}

NavigationInspection
NavigationReferenceFrameProvider::inspect(const InspectionSettings& settings) const {
    if (!valid())
        return INavigationProvider::inspect(settings);
    const auto frame = state();
    auto result = implementation_->localProvider->inspect(settings);
    result.referenceFrame = frame.id;
    result.frameRevision = frame.revision;
    inspection_detail::Writer writer(result, settings);
    for (std::size_t index = 0; index < result.primitives.size(); ++index) {
        auto& primitive = result.primitives[index];
        const std::size_t count = inspectionPointCount(primitive.kind);
        if (!writer.work(settings.layers, count)) {
            result.primitives.resize(index);
            break;
        }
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
    std::optional<QueryOptions> localOptions;
    if (options.policies.generic) {
        localOptions = options;
        localOptions->policies.generic =
            std::make_shared<FramedQueryPolicy>(options.policies.generic, transform, id, revision);
    }
    auto result = implementation_->localProvider->findPath(transform.inverseTransformPoint(start),
                                                           transform.inverseTransformPoint(goal),
                                                           localOptions ? *localOptions : options);
    if (result) {
        transformPath(result.path, transform, id, revision);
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
    for (const auto& reference : path.referenceFrameRevisions)
        if (!reference.transform.valid())
            return false;
    if (pathCurrent(path))
        return true;
    // Retained histories keep their old geometry. Publish only after every source and
    // transformed capture succeeds; a missing later frame must not partially move the route.
    auto updated = path;
    for (auto& reference : updated.referenceFrameRevisions) {
        const auto current = frame(reference.frame);
        if (!current || !current->valid() || !reference.transform.valid())
            return false;
        if (current->revision == reference.revision)
            continue;
        const auto transformPoint = [&](Vec3 point) {
            return current->transform.transformPoint(
                reference.transform.inverseTransformPoint(point));
        };
        transformTopology(updated, transformPoint, reference.frame, current->revision, true);
        for (auto& point : updated.points) {
            if (point.referenceFrame != reference.frame)
                continue;
            point.position = transformPoint(point.position);
            point.direction = current->transform.transformVector(
                reference.transform.inverseTransformVector(point.direction));
            point.facingDirection = current->transform.transformVector(
                reference.transform.inverseTransformVector(point.facingDirection));
        }
        for (auto& sample : updated.corridor) {
            if (sample.referenceFrame != reference.frame)
                continue;
            sample.center = transformPoint(sample.center);
        }
        for (auto& traversal : updated.portalTraversals) {
            if (traversal.pathPointIndex < updated.points.size()
                && updated.points[traversal.pathPointIndex].referenceFrame == reference.frame)
                traversal.portal.entry = transformPoint(traversal.portal.entry);
            if (traversal.pathPointIndex > 0 && traversal.pathPointIndex <= updated.points.size()
                && updated.points[traversal.pathPointIndex - 1].referenceFrame == reference.frame)
                traversal.portal.exit = transformPoint(traversal.portal.exit);
        }
        reference.revision = current->revision;
        reference.transform = current->transform;
    }
    updated.length = pathLength(updated);
    path = std::move(updated);
    return true;
}

} // namespace beyond_the_stars
