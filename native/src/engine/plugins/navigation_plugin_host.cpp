#include <beyond_the_stars/engine/plugins/navigation_plugin_host.h>
#include <beyond_the_stars/engine/plugins/plugin_motion_model.h>
#include <beyond_the_stars/engine/plugins/plugin_query_configuration.h>
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_capability_validation.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/search/navigation_path_heuristic_calculator.h>
#include <beyond_the_stars/planning/search/navigation_path_traversal_cost_calculator.h>
#include <beyond_the_stars/planning/search/navigation_query_filter.h>
#include <beyond_the_stars/plugin_api.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#if defined(_WIN32)
    #include <bit>
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h> // IWYU pragma: keep
#else
    #include <dlfcn.h>
#endif

namespace beyond_the_stars {
namespace {

constexpr std::size_t maximumPluginStringSize = 1'024;
constexpr std::size_t maximumPluginPathPoints = 1'000'000;
constexpr std::size_t plannerDescriptorV1Size =
    offsetof(BtsPluginPlannerDescriptor, plan) + sizeof(BtsPluginPlanPathFunction);
constexpr std::size_t traversalCostDescriptorV1Size =
    offsetof(BtsPluginTraversalCostDescriptor, cost) + sizeof(BtsPluginTraversalCostFunction);
constexpr std::size_t constraintDescriptorV1Size =
    offsetof(BtsPluginConstraintDescriptor, cost_multiplier)
    + sizeof(BtsPluginConstraintMultiplierFunction);
constexpr std::size_t heuristicDescriptorV1Size =
    offsetof(BtsPluginHeuristicDescriptor, estimate) + sizeof(BtsPluginHeuristicFunction);
constexpr std::size_t providerDescriptorV1Size =
    offsetof(BtsPluginProviderDescriptor, plan) + sizeof(BtsPluginPlanPathFunction);
constexpr std::size_t geometryDescriptorV1Size =
    offsetof(BtsPluginGeometryDescriptor, enumerate) + sizeof(BtsPluginGeometryEnumerateFunction);
constexpr std::size_t actionDescriptorV1Size =
    offsetof(BtsPluginActionDescriptor, cancel) + sizeof(BtsPluginActionCancelFunction);
constexpr std::size_t motionModelDescriptorV1Size =
    offsetof(BtsPluginMotionModelDescriptor, step) + sizeof(BtsPluginMotionStepFunction);
constexpr std::size_t pluginDescriptorV1Size =
    offsetof(BtsPluginDescriptor, unload) + sizeof(BtsPluginUnloadFunction);

template <typename Structure>
bool validStructure(const Structure* value, std::size_t minimumSize) noexcept {
    return value && value->struct_size >= minimumSize
           && value->struct_version == BTS_PLUGIN_STRUCT_VERSION_1;
}

std::optional<std::string> copyString(BtsPluginStringView value,
                                      std::size_t maximumSize = maximumPluginStringSize) {
    if (!value.data || value.size == 0 || value.size > maximumSize)
        return std::nullopt;
    return std::string(value.data, value.size);
}

bool validPluginId(std::string_view id) noexcept {
    if (id.empty() || id.size() > 128)
        return false;
    return std::all_of(id.begin(), id.end(), [](char value) {
        const auto character = static_cast<unsigned char>(value);
        return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z')
               || (character >= '0' && character <= '9') || character == '.' || character == '_'
               || character == '-';
    });
}

Vec3 convert(BtsVec3 value) noexcept {
    return {value.x, value.y, value.z};
}
BtsVec3 convert(Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}
Int3 convert(BtsPluginInt3 value) noexcept {
    return {value.x, value.y, value.z};
}
BtsPluginInt3 convert(Int3 value) noexcept {
    return {value.x, value.y, value.z};
}
Aabb convert(BtsAabb value) noexcept {
    return {convert(value.min), convert(value.max)};
}
BtsAabb convert(const Aabb& value) noexcept {
    return {convert(value.min), convert(value.max)};
}

// MinGW loader APIs come from windows.h; clang-tidy may otherwise resolve MSVC SDK headers.
// NOLINTBEGIN(misc-include-cleaner)
class DynamicLibrary final {
public:
#if defined(_WIN32)
    explicit DynamicLibrary(const std::filesystem::path& path)
        : handle_(LoadLibraryW(path.c_str())) {
        if (!handle_)
            error_ = "LoadLibraryW failed";
#else
    explicit DynamicLibrary(const std::filesystem::path& path)
        : handle_(dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL)) {
        if (!handle_) {
            // NOLINTNEXTLINE(concurrency-mt-unsafe): POSIX.1-2008 error state is per-thread.
            const char* error = dlerror();
            error_ = error ? error : "dlopen failed";
        }
#endif
    }

    ~DynamicLibrary() {
        if (!handle_)
            return;
#if defined(_WIN32)
        FreeLibrary(handle_);
#else
        dlclose(handle_);
#endif
    }

    DynamicLibrary(const DynamicLibrary&) = delete;
    DynamicLibrary& operator=(const DynamicLibrary&) = delete;
    DynamicLibrary(DynamicLibrary&&) = delete;
    DynamicLibrary& operator=(DynamicLibrary&&) = delete;

    [[nodiscard]] bool valid() const noexcept {
        return handle_ != nullptr;
    }
    [[nodiscard]] const std::string& error() const noexcept {
        return error_;
    }

    template <typename Function>
    [[nodiscard]] Function symbol(const char* name) const noexcept {
        if (!handle_)
            return nullptr;
#if defined(_WIN32)
        const auto address = GetProcAddress(handle_, name);
        static_assert(sizeof(Function) == sizeof(address));
        // Win32 exposes an untyped function pointer. bit_cast preserves the
        // representation without routing it through an object pointer.
        // NOLINTNEXTLINE(bugprone-bitwise-pointer-cast)
        return std::bit_cast<Function>(address);
#else
        return reinterpret_cast<Function>(dlsym(handle_, name));
#endif
    }

private:
#if defined(_WIN32)
    HMODULE handle_{};
#else
    void* handle_{};
#endif
    std::string error_;
};
// NOLINTEND(misc-include-cleaner)

struct PluginLifetime final {
    std::shared_ptr<DynamicLibrary> library;
    BtsPluginDescriptor descriptor{};
    bool initializationStarted{};

    PluginLifetime() = default;
    PluginLifetime(const PluginLifetime&) = delete;
    PluginLifetime& operator=(const PluginLifetime&) = delete;
    PluginLifetime(PluginLifetime&&) = delete;
    PluginLifetime& operator=(PluginLifetime&&) = delete;

    ~PluginLifetime() {
        if (initializationStarted && descriptor.unload) {
            try {
                descriptor.unload(descriptor.plugin_data);
            } catch (...) {
                // Exceptions must never escape a lifetime boundary.
                static_cast<void>(0);
            }
        }
    }
};

int32_t volumeContains(void* context, BtsPluginInt3 coordinate) {
    const auto* volume = static_cast<const Volume*>(context);
    return volume && volume->contains(convert(coordinate)) ? 1 : 0;
}

int32_t volumeOccupied(void* context, BtsPluginInt3 coordinate) {
    const auto* volume = static_cast<const Volume*>(context);
    if (!volume || !volume->contains(convert(coordinate)))
        return 1;
    try {
        return volume->occupied(convert(coordinate)) ? 1 : 0;
    } catch (...) {
        return 1;
    }
}

float volumeClearance(void* context, BtsPluginInt3 coordinate, float maximumDistance) {
    const auto* volume = static_cast<const Volume*>(context);
    if (!volume || !std::isfinite(maximumDistance) || maximumDistance <= 0.0F)
        return 0.0F;
    try {
        return volume->clearance(convert(coordinate), maximumDistance);
    } catch (...) {
        return 0.0F;
    }
}

BtsVec3 volumeVoxelCenter(void* context, BtsPluginInt3 coordinate) {
    const auto* volume = static_cast<const Volume*>(context);
    return volume ? convert(volume->voxelCenter(convert(coordinate))) : BtsVec3{};
}

BtsPluginVolumeView makeVolumeView(const Volume& volume) {
    return {sizeof(BtsPluginVolumeView),
            BTS_PLUGIN_STRUCT_VERSION_1,
            const_cast<Volume*>(&volume),
            convert(volume.navigationBounds()),
            convert(volume.dimensions()),
            volume.voxelSize(),
            volume.revision(),
            &volumeContains,
            &volumeOccupied,
            &volumeClearance,
            &volumeVoxelCenter};
}

BtsPluginQueryOptions convert(const QueryOptions& options) noexcept {
    return {sizeof(BtsPluginQueryOptions),
            BTS_PLUGIN_STRUCT_VERSION_1,
            options.traversal.agentRadius,
            options.traversal.preferredClearance,
            options.traversal.clearanceWeight,
            static_cast<std::uint64_t>(options.search.maximumExpandedNodes),
            options.search.connectivity,
            static_cast<std::uint32_t>(options.search.allowPartial)};
}

int32_t pluginQueryCancelled(void* context) {
    const auto* options = static_cast<const QueryOptions*>(context);
    return options && options->execution.cancellationRequested() ? 1 : 0;
}

std::uint64_t remainingTime(const QueryOptions& options) noexcept {
    using Clock = std::chrono::steady_clock;
    if (options.execution.deadline == Clock::time_point::max())
        return std::numeric_limits<std::uint64_t>::max();
    const auto now = Clock::now();
    if (options.execution.deadline <= now)
        return 0;
    const auto remaining =
        std::chrono::duration_cast<std::chrono::nanoseconds>(options.execution.deadline - now)
            .count();
    return remaining <= 0 ? 0 : static_cast<std::uint64_t>(remaining);
}

struct PluginPathWriteState {
    Path path;
    const Volume* volume{};
    bool invalid{};
    bool hasSummary{};
};

BtsPluginStatus appendPluginPathPoint(void* context, const BtsPathPoint* point) {
    auto* state = static_cast<PluginPathWriteState*>(context);
    if (!state)
        return BTS_PLUGIN_INVALID_ARGUMENT;
    if (!point || state->invalid || state->path.points.size() >= maximumPluginPathPoints) {
        state->invalid = true;
        return BTS_PLUGIN_INVALID_ARGUMENT;
    }
    const Vec3 position = convert(point->position);
    const Vec3 direction = convert(point->direction);
    const Vec3 facing = convert(point->facing_direction);
    if (!position.finite() || !direction.finite() || !facing.finite()
        || !std::isfinite(point->clearance) || point->clearance < 0.0F
        || !std::isfinite(point->recommended_speed) || point->recommended_speed < 0.0F) {
        state->invalid = true;
        return BTS_PLUGIN_INVALID_ARGUMENT;
    }
    PathPoint converted;
    converted.position = position;
    converted.direction = direction;
    converted.facingDirection = facing;
    converted.clearance = point->clearance;
    converted.recommendedSpeed = point->recommended_speed;
    if (state->volume) {
        const auto voxel = state->volume->worldToVoxel(position);
        if (!voxel) {
            state->invalid = true;
            return BTS_PLUGIN_INVALID_ARGUMENT;
        }
        converted.volume = state->volume->id();
        converted.voxel = *voxel;
    }
    try {
        state->path.points.push_back(converted);
    } catch (...) {
        state->invalid = true;
        return BTS_PLUGIN_INTERNAL_ERROR;
    }
    return BTS_PLUGIN_SUCCESS;
}

void setPluginPathSummary(void* context, const BtsPluginPathSummary* summary) {
    auto* state = static_cast<PluginPathWriteState*>(context);
    if (!state || !summary || !std::isfinite(summary->cost) || summary->cost < 0.0F
        || !std::isfinite(summary->minimum_clearance) || summary->minimum_clearance < 0.0F
        || summary->expanded_nodes > std::numeric_limits<std::size_t>::max()
        || summary->line_of_sight_checks > std::numeric_limits<std::size_t>::max()) {
        if (state)
            state->invalid = true;
        return;
    }
    state->path.cost = summary->cost;
    state->path.expandedNodes = static_cast<std::size_t>(summary->expanded_nodes);
    state->path.lineOfSightChecks = static_cast<std::size_t>(summary->line_of_sight_checks);
    state->path.minimumClearance = summary->minimum_clearance;
    state->hasSummary = true;
}

PathStatus convertPathStatus(BtsPluginPathStatus status) noexcept {
    switch (status) {
        case BTS_PLUGIN_PATH_SUCCESS:
            return PathStatus::success;
        case BTS_PLUGIN_PATH_PARTIAL:
            return PathStatus::partial;
        case BTS_PLUGIN_PATH_NO_PATH:
            return PathStatus::noPath;
        case BTS_PLUGIN_PATH_BUDGET_EXCEEDED:
            return PathStatus::budgetExceeded;
        case BTS_PLUGIN_PATH_CANCELLED:
            return PathStatus::cancelled;
        case BTS_PLUGIN_PATH_TIMED_OUT:
            return PathStatus::timedOut;
        default:
            return PathStatus::invalidRequest;
    }
}

PathResult invokePlanner(const BtsPluginPlannerDescriptor& descriptor,
                         const Volume* volume,
                         Vec3 start,
                         Vec3 goal,
                         const QueryOptions& options) {
    if (!descriptor.plan || !start.finite() || !goal.finite() || !options.valid())
        return {PathStatus::invalidRequest, {}, "invalid plugin path request"};
    if (options.execution.cancellationRequested())
        return {PathStatus::cancelled, {}, "plugin query cancelled"};
    if (remainingTime(options) == 0)
        return {PathStatus::timedOut, {}, "plugin query deadline expired"};
    // The plugin ABI does not yet provide invocation ports for native policy/observer owners.
    // Refuse those requests instead of pretending that copying their flags executes them.
    if (options.policies.heuristicCalculator || options.policies.traversalCostCalculator
        || options.policies.queryFilter || options.policies.generic || options.execution.observer)
        return {PathStatus::invalidRequest,
                {},
                "plugin query cannot invoke attached policies or observer"};
    PluginPathWriteState state;
    state.volume = volume;
    const std::optional<BtsPluginVolumeView> volumeView =
        volume ? std::optional<BtsPluginVolumeView>{makeVolumeView(*volume)} : std::nullopt;
    const std::uint64_t attachedFeatures =
        options.execution.memoryBudget ? static_cast<std::uint64_t>(QueryFeature::scratchAdmission)
                                       : 0;
    const BtsPluginQueryConfiguration configuration{
        sizeof(BtsPluginQueryConfiguration),
        BTS_PLUGIN_STRUCT_VERSION_1,
        abi_detail::writePathPolicy(options, start, goal),
        options.traversal.slopeWeight,
        options.traversal.actionWeight,
        attachedFeatures};
    BtsPluginPathRequest request{sizeof(BtsPluginPathRequest),
                                 BTS_PLUGIN_STRUCT_VERSION_1,
                                 convert(start),
                                 convert(goal),
                                 convert(options),
                                 {sizeof(BtsPluginQueryControl),
                                  BTS_PLUGIN_STRUCT_VERSION_1,
                                  const_cast<QueryOptions*>(&options),
                                  &pluginQueryCancelled,
                                  remainingTime(options)},
                                 volumeView ? &*volumeView : nullptr,
                                 {sizeof(BtsPluginPathWriter),
                                  BTS_PLUGIN_STRUCT_VERSION_1,
                                  &state,
                                  &appendPluginPathPoint,
                                  &setPluginPathSummary},
                                 &configuration};
    BtsPluginPathStatus pluginStatus = BTS_PLUGIN_PATH_INVALID_REQUEST;
    try {
        pluginStatus = descriptor.plan(descriptor.user_data, &request);
    } catch (...) {
        return {PathStatus::invalidRequest, {}, "plugin planner threw an exception"};
    }
    if (options.execution.cancellationRequested())
        return {PathStatus::cancelled, {}, "plugin query cancelled"};
    if (remainingTime(options) == 0)
        return {PathStatus::timedOut, {}, "plugin query deadline expired"};
    const PathStatus status = convertPathStatus(pluginStatus);
    if (state.invalid
        || ((status == PathStatus::success || status == PathStatus::partial)
            && state.path.points.empty()))
        return {PathStatus::invalidRequest, {}, "plugin planner produced an invalid path"};
    if (status != PathStatus::success && status != PathStatus::partial)
        return {status, {}, "plugin planner did not produce a route"};
    if (!state.path.points.empty()) {
        state.path.length = pathLength(state.path);
        if (!std::isfinite(state.path.length))
            return {PathStatus::invalidRequest, {}, "plugin path length overflowed"};
        if (!state.hasSummary) {
            state.path.cost = state.path.length;
            state.path.minimumClearance =
                std::min_element(state.path.points.begin(),
                                 state.path.points.end(),
                                 [](const PathPoint& lhs, const PathPoint& rhs) {
                                     return lhs.clearance < rhs.clearance;
                                 })
                    ->clearance;
        }
        if (volume) {
            state.path.volumeRevision = volume->revision();
            state.path.volumeRevisions.push_back({volume->id(), volume->revision()});
        }
    }
    return {status, std::move(state.path), {}};
}

struct PluginPlannerContext {
    BtsPluginPlannerDescriptor descriptor{};
    std::shared_ptr<PluginLifetime> lifetime;
};

PathResult executePluginPlanner(
    const void* context, const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) {
    const auto* planner = static_cast<const PluginPlannerContext*>(context);
    return planner ? invokePlanner(planner->descriptor, &volume, start, goal, options)
                   : PathResult{
                         PathStatus::invalidRequest, {}, "plugin planner context is unavailable"};
}

class PluginTraversalCost final : public NavigationPathTraversalCostCalculator {
public:
    PluginTraversalCost(BtsPluginTraversalCostDescriptor descriptor,
                        std::shared_ptr<PluginLifetime> lifetime)
        : descriptor_(descriptor), lifetime_(std::move(lifetime)) {}

    float cost(const Volume& volume, Int3 from, Int3 to) const noexcept override {
        const auto view = makeVolumeView(volume);
        try {
            const float value =
                descriptor_.cost(descriptor_.user_data, &view, convert(from), convert(to));
            return std::isfinite(value) && value >= 0.0F ? value
                                                         : std::numeric_limits<float>::infinity();
        } catch (...) {
            return std::numeric_limits<float>::infinity();
        }
    }

private:
    BtsPluginTraversalCostDescriptor descriptor_{};
    std::shared_ptr<PluginLifetime> lifetime_;
};

class PluginConstraint final : public NavigationQueryFilter {
public:
    PluginConstraint(BtsPluginConstraintDescriptor descriptor,
                     std::shared_ptr<PluginLifetime> lifetime)
        : descriptor_(descriptor), lifetime_(std::move(lifetime)) {}

    bool allow(const Volume& volume, Int3 from, Int3 to) const noexcept override {
        const auto view = makeVolumeView(volume);
        try {
            return descriptor_.allow(descriptor_.user_data, &view, convert(from), convert(to)) != 0;
        } catch (...) {
            return false;
        }
    }

    float costMultiplier(const Volume& volume, Int3 from, Int3 to) const noexcept override {
        if (!descriptor_.cost_multiplier)
            return 1.0F;
        const auto view = makeVolumeView(volume);
        try {
            const float value = descriptor_.cost_multiplier(
                descriptor_.user_data, &view, convert(from), convert(to));
            return std::isfinite(value) && value >= 1.0F ? value
                                                         : std::numeric_limits<float>::infinity();
        } catch (...) {
            return std::numeric_limits<float>::infinity();
        }
    }

private:
    BtsPluginConstraintDescriptor descriptor_{};
    std::shared_ptr<PluginLifetime> lifetime_;
};

class PluginHeuristic final : public NavigationPathHeuristicCalculator {
public:
    PluginHeuristic(BtsPluginHeuristicDescriptor descriptor,
                    std::shared_ptr<PluginLifetime> lifetime)
        : descriptor_(descriptor), lifetime_(std::move(lifetime)) {}

    float estimate(Int3 from, Int3 to, float voxelSize) const noexcept override {
        try {
            const float value =
                descriptor_.estimate(descriptor_.user_data, convert(from), convert(to), voxelSize);
            return std::isfinite(value) && value >= 0.0F ? value : 0.0F;
        } catch (...) {
            return 0.0F;
        }
    }

private:
    BtsPluginHeuristicDescriptor descriptor_{};
    std::shared_ptr<PluginLifetime> lifetime_;
};

QueryCapabilities providerCapabilities(const BtsPluginProviderDescriptor& descriptor) noexcept {
    const auto& value = descriptor.query_capabilities;
    return {value.native_algorithms,
            value.adapted_algorithms,
            value.supported_features,
            value.adapted_features,
            value.unavailable_features};
}

// Copy only complete fields declared by the sender. In particular, an API 1.0/1.1 descriptor is
// smaller than our C type and cannot be copied by dereferencing the enlarged structure.
std::optional<BtsPluginProviderDescriptor>
copyProviderDescriptor(const BtsPluginProviderDescriptor& source) {
    BtsPluginProviderDescriptor result = BTS_PLUGIN_PROVIDER_DESCRIPTOR_INIT;
    result.name = source.name;
    result.domain = source.domain;
    result.bounds = source.bounds;
    result.user_data = source.user_data;
    result.plan = source.plan;
    if (source.struct_size >= offsetof(BtsPluginProviderDescriptor, query_capabilities)
                                  + sizeof(source.query_capabilities)) {
        const auto& capabilities = source.query_capabilities;
        if (capabilities.struct_size != 0 && !validStructure(&capabilities, sizeof(capabilities)))
            return std::nullopt;
        result.query_capabilities = capabilities;
        if (!providerCapabilities(result).valid())
            return std::nullopt;
    }
    if (source.struct_size
        >= offsetof(BtsPluginProviderDescriptor, revision) + sizeof(source.revision))
        result.revision = source.revision;
    return result;
}

class PluginProvider final : public INavigationProvider {
public:
    PluginProvider(BtsPluginProviderDescriptor descriptor, std::shared_ptr<PluginLifetime> lifetime)
        : descriptor_(descriptor), bounds_(convert(descriptor.bounds)),
          domain_(NavDomain::fromValue(descriptor.domain)), lifetime_(std::move(lifetime)) {}

    NavDomain domain() const noexcept override {
        return domain_;
    }
    bool valid() const noexcept override {
        return descriptor_.plan && domain_.valid() && bounds_.valid();
    }
    Aabb bounds() const noexcept override {
        return bounds_;
    }
    QueryCapabilities queryCapabilities() const noexcept override {
        return providerCapabilities(descriptor_);
    }
    std::uint64_t revision() const noexcept override {
        return readRevision().value_or(0);
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const override {
        const auto capabilities = queryCapabilities();
        if (capabilities.support(options.search.algorithm) == QueryFeatureSupport::unavailable
            || query_detail::unsupportedRequestedFeatures(capabilities, options) != 0
            || (options.policies.generic
                && capabilities.support(QueryFeature::genericPolicy)
                       == QueryFeatureSupport::unavailable))
            return {PathStatus::invalidRequest,
                    {},
                    "plugin provider does not support requested options"};
        const auto before = readRevision();
        if (!before)
            return {PathStatus::invalidRequest, {}, "plugin provider revision failed"};
        BtsPluginPlannerDescriptor planner{sizeof(BtsPluginPlannerDescriptor),
                                           BTS_PLUGIN_STRUCT_VERSION_1,
                                           descriptor_.name,
                                           descriptor_.user_data,
                                           descriptor_.plan};
        auto result = invokePlanner(planner, nullptr, start, goal, options);
        const auto after = readRevision();
        if (!after)
            return {PathStatus::invalidRequest, {}, "plugin provider revision failed"};
        if (before != after)
            return {PathStatus::staleVolume, {}, "plugin provider changed during the query"};
        return result;
    }

private:
    std::optional<std::uint64_t> readRevision() const noexcept {
        try {
            return descriptor_.revision ? descriptor_.revision(descriptor_.user_data) : 0;
        } catch (...) {
            return std::nullopt;
        }
    }
    BtsPluginProviderDescriptor descriptor_{};
    Aabb bounds_{};
    NavDomain domain_;
    std::shared_ptr<PluginLifetime> lifetime_;
};

class PluginGeometry final : public GeometryProvider {
public:
    PluginGeometry(BtsPluginGeometryDescriptor descriptor, std::shared_ptr<PluginLifetime> lifetime)
        : descriptor_(descriptor), lifetime_(std::move(lifetime)) {}

    void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const override {
        struct VisitorContext {
            const std::function<void(const Triangle&)>* visitor{};
            bool failed{};
        } visitorContext{&visitor, false};
        const auto bridge = [](void* raw, const BtsPluginTriangle* triangle) {
            auto* selected = static_cast<VisitorContext*>(raw);
            if (!selected || !triangle || selected->failed)
                return BtsPluginStatus{BTS_PLUGIN_INVALID_ARGUMENT};
            const Triangle convertedTriangle{
                convert(triangle->a), convert(triangle->b), convert(triangle->c)};
            if (!convertedTriangle.a.finite() || !convertedTriangle.b.finite()
                || !convertedTriangle.c.finite()) {
                selected->failed = true;
                return BtsPluginStatus{BTS_PLUGIN_INVALID_ARGUMENT};
            }
            try {
                (*selected->visitor)(convertedTriangle);
                return BtsPluginStatus{BTS_PLUGIN_SUCCESS};
            } catch (...) {
                selected->failed = true;
                return BtsPluginStatus{BTS_PLUGIN_INTERNAL_ERROR};
            }
        };
        try {
            static_cast<void>(
                descriptor_.enumerate(descriptor_.user_data, bridge, &visitorContext));
        } catch (...) {
            // GeometryProvider has no error channel; an exception yields no
            // additional triangles and never crosses the host boundary.
            static_cast<void>(0);
        }
    }

private:
    BtsPluginGeometryDescriptor descriptor_{};
    std::shared_ptr<PluginLifetime> lifetime_;
};

BtsPluginActionContext convert(const NavigationActionContext& context) noexcept {
    return {sizeof(BtsPluginActionContext),
            BTS_PLUGIN_STRUCT_VERSION_1,
            context.execution,
            context.request,
            context.traversal.transition,
            context.traversal.fromProvider,
            context.traversal.toProvider,
            context.traversal.action.value(),
            context.traversal.pathPointIndex,
            context.traversal.userData,
            convert(context.agentPosition),
            context.elapsedSeconds};
}

NavigationActionStatus convertActionStatus(BtsPluginActionStatus status) noexcept {
    switch (status) {
        case BTS_PLUGIN_ACTION_RUNNING:
            return NavigationActionStatus::running;
        case BTS_PLUGIN_ACTION_SUCCEEDED:
            return NavigationActionStatus::succeeded;
        case BTS_PLUGIN_ACTION_CANCELLED:
            return NavigationActionStatus::cancelled;
        default:
            return NavigationActionStatus::failed;
    }
}

class PluginActionHandler final : public INavigationActionHandler {
public:
    PluginActionHandler(BtsPluginActionDescriptor descriptor,
                        std::shared_ptr<PluginLifetime> lifetime)
        : descriptor_(descriptor), lifetime_(std::move(lifetime)) {
        try {
            instance_ = descriptor_.create(descriptor_.user_data);
        } catch (...) {
            instance_ = nullptr;
        }
    }

    ~PluginActionHandler() override {
        if (!instance_)
            return;
        try {
            descriptor_.destroy(descriptor_.user_data, instance_);
        } catch (...) {
            static_cast<void>(0);
        }
    }

    PluginActionHandler(const PluginActionHandler&) = delete;
    PluginActionHandler& operator=(const PluginActionHandler&) = delete;
    PluginActionHandler(PluginActionHandler&&) = delete;
    PluginActionHandler& operator=(PluginActionHandler&&) = delete;

    bool begin(const NavigationActionContext& context) noexcept override {
        if (!instance_)
            return false;
        const auto converted = convert(context);
        try {
            return descriptor_.begin(descriptor_.user_data, instance_, &converted) != 0;
        } catch (...) {
            return false;
        }
    }

    NavigationActionStatus update(const NavigationActionContext& context,
                                  float deltaTime) noexcept override {
        if (!instance_)
            return NavigationActionStatus::failed;
        const auto converted = convert(context);
        try {
            return convertActionStatus(
                descriptor_.update(descriptor_.user_data, instance_, &converted, deltaTime));
        } catch (...) {
            return NavigationActionStatus::failed;
        }
    }

    void cancel(const NavigationActionContext& context) noexcept override {
        if (!instance_)
            return;
        const auto converted = convert(context);
        try {
            descriptor_.cancel(descriptor_.user_data, instance_, &converted);
        } catch (...) {
            static_cast<void>(0);
        }
    }

private:
    BtsPluginActionDescriptor descriptor_{};
    std::shared_ptr<PluginLifetime> lifetime_;
    void* instance_{};
};

struct PluginState {
    std::string id;
    std::string name;
    std::filesystem::path path;
    NavigationPluginVersion version;
    std::uint64_t capabilities{};
    std::uint64_t registeredCapabilities{};
    bool unloading{};
    std::shared_ptr<PluginLifetime> lifetime;
    NavigationPluginExtensions extensions;
};

NavigationPluginInfo makeInfo(const PluginState& state) {
    return {state.id, state.name, state.path, state.version, state.capabilities, state.extensions};
}

std::uint64_t encodeHandle(std::uint32_t index, std::uint32_t generation) noexcept {
    return (static_cast<std::uint64_t>(generation) << 32U) | index;
}

struct LoadingContext;

} // namespace

struct NavigationPluginHost::Impl {
    explicit Impl(NavigationPluginServices selectedServices) : services(selectedServices) {}

    NavigationPluginServices services;
    mutable std::mutex mutex;
    std::map<std::string, std::unique_ptr<PluginState>, std::less<>> loaded;
    std::set<std::string, std::less<>> loading;
    std::atomic_uint64_t nextExtension{1};
};

namespace {

struct LoadingContext {
    NavigationPluginServices services;
    std::atomic_uint64_t* nextExtension{};
    PluginState* plugin{};
    std::string failure;
};

BtsPluginStatus failRegistration(LoadingContext* context, std::string message) {
    if (context && context->failure.empty())
        context->failure = std::move(message);
    return BTS_PLUGIN_REGISTRATION_FAILED;
}

bool prepareRegistration(void* raw, LoadingContext*& context, std::uint64_t* extension) {
    context = static_cast<LoadingContext*>(raw);
    if (!context || !context->services.valid() || !context->plugin || !context->nextExtension
        || !extension)
        return false;
    *extension = 0;
    return true;
}

BtsPluginStatus
registerPlanner(void* raw, const BtsPluginPlannerDescriptor* descriptor, std::uint64_t* extension) {
    LoadingContext* context{};
    if (!prepareRegistration(raw, context, extension)
        || !validStructure(descriptor, plannerDescriptorV1Size) || !descriptor->plan
        || !copyString(descriptor->name))
        return failRegistration(context, "invalid planner descriptor");
    auto adapter = std::make_shared<PluginPlannerContext>(
        PluginPlannerContext{*descriptor, context->plugin->lifetime});
    NavigationPlannerDescriptor registration;
    registration.name = *copyString(descriptor->name);
    registration.execute = &executePluginPlanner;
    registration.context = adapter.get();
    registration.lifetime = adapter;
    const auto handle = context->services.planners->registerPlanner(std::move(registration));
    if (!handle)
        return failRegistration(context, "planner registration failed");
    context->plugin->extensions.planners.push_back(*handle);
    context->plugin->registeredCapabilities |= BTS_PLUGIN_CAPABILITY_PLANNER;
    *extension = encodeHandle(handle->index(), handle->generation());
    return BTS_PLUGIN_SUCCESS;
}

BtsPluginStatus registerTraversalCost(void* raw,
                                      const BtsPluginTraversalCostDescriptor* descriptor,
                                      std::uint64_t* extension) {
    LoadingContext* context{};
    if (!prepareRegistration(raw, context, extension)
        || !validStructure(descriptor, traversalCostDescriptorV1Size) || !descriptor->cost
        || !copyString(descriptor->name))
        return failRegistration(context, "invalid traversal-cost descriptor");
    auto adapter = std::make_shared<PluginTraversalCost>(*descriptor, context->plugin->lifetime);
    const auto handle = context->services.costs->registerCost(adapter);
    if (!handle)
        return failRegistration(context, "traversal-cost registration failed");
    context->plugin->extensions.costs.push_back(*handle);
    context->plugin->registeredCapabilities |= BTS_PLUGIN_CAPABILITY_TRAVERSAL_COST;
    *extension = encodeHandle(handle->index(), handle->generation());
    return BTS_PLUGIN_SUCCESS;
}

BtsPluginStatus registerConstraint(void* raw,
                                   const BtsPluginConstraintDescriptor* descriptor,
                                   std::uint64_t* extension) {
    LoadingContext* context{};
    if (!prepareRegistration(raw, context, extension)
        || !validStructure(descriptor, constraintDescriptorV1Size) || !descriptor->allow
        || !copyString(descriptor->name))
        return failRegistration(context, "invalid constraint descriptor");
    auto adapter = std::make_shared<PluginConstraint>(*descriptor, context->plugin->lifetime);
    const auto handle = context->services.constraints->registerConstraint(adapter);
    if (!handle)
        return failRegistration(context, "constraint registration failed");
    context->plugin->extensions.constraints.push_back(*handle);
    context->plugin->registeredCapabilities |= BTS_PLUGIN_CAPABILITY_CONSTRAINT;
    *extension = encodeHandle(handle->index(), handle->generation());
    return BTS_PLUGIN_SUCCESS;
}

BtsPluginStatus registerHeuristic(void* raw,
                                  const BtsPluginHeuristicDescriptor* descriptor,
                                  std::uint64_t* extension) {
    LoadingContext* context{};
    if (!prepareRegistration(raw, context, extension)
        || !validStructure(descriptor, heuristicDescriptorV1Size) || !descriptor->estimate
        || !copyString(descriptor->name))
        return failRegistration(context, "invalid heuristic descriptor");
    auto adapter = std::make_shared<PluginHeuristic>(*descriptor, context->plugin->lifetime);
    const auto handle = context->services.heuristics->registerHeuristic(adapter);
    if (!handle)
        return failRegistration(context, "heuristic registration failed");
    context->plugin->extensions.heuristics.push_back(*handle);
    context->plugin->registeredCapabilities |= BTS_PLUGIN_CAPABILITY_HEURISTIC;
    *extension = encodeHandle(handle->index(), handle->generation());
    return BTS_PLUGIN_SUCCESS;
}

BtsPluginStatus registerProvider(void* raw,
                                 const BtsPluginProviderDescriptor* descriptor,
                                 std::uint64_t* extension) {
    LoadingContext* context{};
    if (!prepareRegistration(raw, context, extension)
        || !validStructure(descriptor, providerDescriptorV1Size) || !descriptor->plan
        || descriptor->domain == 0 || !convert(descriptor->bounds).valid()
        || !copyString(descriptor->name))
        return failRegistration(context, "invalid provider descriptor");
    const auto copied = copyProviderDescriptor(*descriptor);
    if (!copied)
        return failRegistration(context, "invalid provider query capabilities");
    auto adapter = std::make_shared<PluginProvider>(*copied, context->plugin->lifetime);
    const auto handle = context->services.providers->registerProvider(adapter);
    if (!handle)
        return failRegistration(context, "provider registration failed");
    context->plugin->extensions.providers.push_back(*handle);
    context->plugin->registeredCapabilities |= BTS_PLUGIN_CAPABILITY_PROVIDER;
    *extension = encodeHandle(handle->index(), handle->generation());
    return BTS_PLUGIN_SUCCESS;
}

BtsPluginStatus registerGeometry(void* raw,
                                 const BtsPluginGeometryDescriptor* descriptor,
                                 std::uint64_t* extension) {
    LoadingContext* context{};
    if (!prepareRegistration(raw, context, extension)
        || !validStructure(descriptor, geometryDescriptorV1Size) || !descriptor->enumerate
        || !copyString(descriptor->name))
        return failRegistration(context, "invalid geometry descriptor");
    auto adapter = std::make_shared<PluginGeometry>(*descriptor, context->plugin->lifetime);
    context->plugin->extensions.geometry.push_back(std::move(adapter));
    context->plugin->registeredCapabilities |= BTS_PLUGIN_CAPABILITY_GEOMETRY;
    *extension = context->nextExtension->fetch_add(1, std::memory_order_relaxed);
    return BTS_PLUGIN_SUCCESS;
}

BtsPluginStatus
registerAction(void* raw, const BtsPluginActionDescriptor* descriptor, std::uint64_t* extension) {
    LoadingContext* context{};
    if (!prepareRegistration(raw, context, extension) || !context->services.actions
        || !validStructure(descriptor, actionDescriptorV1Size) || descriptor->action == 0
        || descriptor->capacity == 0
        || descriptor->capacity > std::numeric_limits<std::size_t>::max() || !descriptor->create
        || !descriptor->destroy || !descriptor->begin || !descriptor->update || !descriptor->cancel
        || !copyString(descriptor->name))
        return failRegistration(context, "invalid action descriptor");
    const NavAction action = NavAction::fromValue(descriptor->action);
    const auto lifetime = context->plugin->lifetime;
    const BtsPluginActionDescriptor copied = *descriptor;
    NavigationActionRegistration registration;
    registration.capacity = static_cast<std::size_t>(descriptor->capacity);
    registration.factory = [copied, lifetime] {
        return std::make_unique<PluginActionHandler>(copied, lifetime);
    };
    if (!context->services.actions->registerHandler(action, std::move(registration)))
        return failRegistration(context, "action registration failed");
    context->plugin->extensions.actions.push_back(action);
    context->plugin->registeredCapabilities |= BTS_PLUGIN_CAPABILITY_ACTION;
    *extension = context->nextExtension->fetch_add(1, std::memory_order_relaxed);
    return BTS_PLUGIN_SUCCESS;
}

BtsPluginStatus registerMotionModel(void* raw,
                                    const BtsPluginMotionModelDescriptor* descriptor,
                                    std::uint64_t* extension) {
    LoadingContext* context{};
    if (!prepareRegistration(raw, context, extension) || !context->services.motionModels
        || !validStructure(descriptor, motionModelDescriptorV1Size) || descriptor->model == 0
        || !descriptor->step)
        return failRegistration(context, "invalid motion-model descriptor");
    const auto name = copyString(descriptor->name);
    if (!name)
        return failRegistration(context, "invalid motion-model descriptor");
    const NavigationMotionModelId id = NavigationMotionModelId::fromValue(descriptor->model);
    auto adapter = plugin_detail::makeMotionModel(*descriptor, *name, context->plugin->lifetime);
    if (!context->services.motionModels->registerModel(id, std::move(adapter)))
        return failRegistration(context, "motion-model registration failed");
    context->plugin->extensions.motionModels.push_back(id);
    context->plugin->registeredCapabilities |= BTS_PLUGIN_CAPABILITY_MOTION_MODEL;
    *extension = id.value();
    return BTS_PLUGIN_SUCCESS;
}

BtsPluginHostApi makeHostApi(LoadingContext& context) noexcept {
    return {sizeof(BtsPluginHostApi),
            BTS_PLUGIN_STRUCT_VERSION_1,
            BTS_PLUGIN_API_VERSION_MAJOR,
            BTS_PLUGIN_API_VERSION_MINOR,
            BTS_PLUGIN_API_VERSION_PATCH,
            &context,
            &registerPlanner,
            &registerTraversalCost,
            &registerConstraint,
            &registerHeuristic,
            &registerProvider,
            &registerGeometry,
            &registerAction,
            &registerMotionModel};
}

bool unregisterContributions(NavigationPluginServices services,
                             PluginState& plugin,
                             bool requireIdleActions) {
    if (services.actions) {
        if (requireIdleActions && !services.actions->unregisterHandlers(plugin.extensions.actions))
            return false;
        if (!requireIdleActions)
            for (const NavAction action : plugin.extensions.actions)
                static_cast<void>(services.actions->unregisterHandler(action));
    }
    plugin.extensions.actions.clear();
    if (services.motionModels) {
        for (const auto id : plugin.extensions.motionModels)
            static_cast<void>(services.motionModels->unregisterModel(id));
    }
    plugin.extensions.motionModels.clear();
    for (const auto handle : plugin.extensions.providers)
        static_cast<void>(services.providers->unregisterProvider(handle));
    for (const auto handle : plugin.extensions.heuristics)
        static_cast<void>(services.heuristics->unregisterHeuristic(handle));
    for (const auto handle : plugin.extensions.constraints)
        static_cast<void>(services.constraints->unregisterConstraint(handle));
    for (const auto handle : plugin.extensions.costs)
        static_cast<void>(services.costs->unregisterCost(handle));
    for (const auto handle : plugin.extensions.planners)
        static_cast<void>(services.planners->unregisterPlanner(handle));
    plugin.extensions.providers.clear();
    plugin.extensions.heuristics.clear();
    plugin.extensions.constraints.clear();
    plugin.extensions.costs.clear();
    plugin.extensions.planners.clear();
    plugin.extensions.geometry.clear();
    return true;
}

} // namespace

NavigationPluginHost::NavigationPluginHost(NavigationPluginServices services)
    : impl_(std::make_unique<Impl>(services)) {}

NavigationPluginHost::~NavigationPluginHost() {
    if (!impl_)
        return;
    decltype(impl_->loaded) detached;
    {
        std::lock_guard lock(impl_->mutex);
        detached = std::move(impl_->loaded);
        impl_->loading.clear();
    }
    for (auto& [id, plugin] : detached) {
        static_cast<void>(id);
        static_cast<void>(unregisterContributions(impl_->services, *plugin, false));
    }
    detached.clear();
}

NavigationPluginHost::NavigationPluginHost(NavigationPluginHost&&) noexcept = default;
NavigationPluginHost& NavigationPluginHost::operator=(NavigationPluginHost&&) noexcept = default;

bool NavigationPluginHost::valid() const noexcept {
    return impl_ && impl_->services.valid();
}

NavigationPluginLoadResult NavigationPluginHost::load(const std::filesystem::path& path) {
    if (!valid())
        return {{}, NavigationPluginLoadError::invalidHost, "plugin host services are incomplete"};
    auto library = std::make_shared<DynamicLibrary>(path);
    if (!library->valid())
        return {{}, NavigationPluginLoadError::openFailed, library->error()};
    const auto query = library->symbol<BtsPluginGetDescriptorFunction>("bts_plugin_get_descriptor");
    if (!query)
        return {{},
                NavigationPluginLoadError::entryPointMissing,
                "bts_plugin_get_descriptor is not exported"};

    BtsPluginDescriptor descriptor = BTS_PLUGIN_DESCRIPTOR_INIT;
    BtsPluginStatus queryStatus = BTS_PLUGIN_INTERNAL_ERROR;
    try {
        queryStatus = query(&descriptor);
    } catch (...) {
        return {{},
                NavigationPluginLoadError::invalidDescriptor,
                "plugin descriptor query threw an exception"};
    }
    if (queryStatus != BTS_PLUGIN_SUCCESS || !validStructure(&descriptor, pluginDescriptorV1Size))
        return {{},
                NavigationPluginLoadError::invalidDescriptor,
                "plugin returned an invalid descriptor"};
    if (descriptor.required_api_major != BTS_PLUGIN_API_VERSION_MAJOR
        || descriptor.required_api_minor > BTS_PLUGIN_API_VERSION_MINOR)
        return {{},
                NavigationPluginLoadError::incompatibleApi,
                "plugin requires an incompatible host API"};
    const auto id = copyString(descriptor.id, 128);
    const auto name = copyString(descriptor.name);
    if (!id || !name || !validPluginId(*id) || !descriptor.load)
        return {{},
                NavigationPluginLoadError::invalidDescriptor,
                "plugin metadata or load callback is invalid"};
    {
        std::lock_guard lock(impl_->mutex);
        if (impl_->loaded.contains(*id) || impl_->loading.contains(*id))
            return {{},
                    NavigationPluginLoadError::duplicateId,
                    "a plugin with the same ID is already loaded"};
        impl_->loading.insert(*id);
    }

    struct LoadingReservation final {
        Impl* impl{};
        std::string id;
        bool active{true};

        LoadingReservation(Impl* implementation, std::string identifier)
            : impl(implementation), id(std::move(identifier)) {}
        LoadingReservation(const LoadingReservation&) = delete;
        LoadingReservation& operator=(const LoadingReservation&) = delete;
        LoadingReservation(LoadingReservation&&) = delete;
        LoadingReservation& operator=(LoadingReservation&&) = delete;

        void release() {
            if (!active)
                return;
            std::lock_guard lock(impl->mutex);
            impl->loading.erase(id);
            active = false;
        }

        ~LoadingReservation() {
            release();
        }
    } reservation{impl_.get(), *id};

    auto state = std::make_unique<PluginState>();
    state->id = *id;
    state->name = *name;
    state->path = std::filesystem::absolute(path);
    state->version = {descriptor.version_major, descriptor.version_minor, descriptor.version_patch};
    state->capabilities = descriptor.capabilities;
    state->lifetime = std::make_shared<PluginLifetime>();
    state->lifetime->library = std::move(library);
    state->lifetime->descriptor = descriptor;
    state->lifetime->initializationStarted = true;
    LoadingContext loading{impl_->services, &impl_->nextExtension, state.get(), {}};
    const BtsPluginHostApi hostApi = makeHostApi(loading);
    BtsPluginStatus loadStatus = BTS_PLUGIN_INTERNAL_ERROR;
    try {
        loadStatus = descriptor.load(&hostApi, descriptor.plugin_data);
    } catch (...) {
        loading.failure = "plugin load callback threw an exception";
    }
    if (loadStatus != BTS_PLUGIN_SUCCESS || !loading.failure.empty()) {
        static_cast<void>(unregisterContributions(impl_->services, *state, false));
        NavigationPluginLoadResult failure{{},
                                           NavigationPluginLoadError::initializationFailed,
                                           loading.failure.empty() ? "plugin initialization failed"
                                                                   : std::move(loading.failure)};
        reservation.release();
        state.reset();
        return failure;
    }
    if (state->registeredCapabilities != state->capabilities) {
        static_cast<void>(unregisterContributions(impl_->services, *state, false));
        NavigationPluginLoadResult failure{
            {},
            NavigationPluginLoadError::registrationFailed,
            "declared capabilities do not match registered extensions"};
        reservation.release();
        state.reset();
        return failure;
    }
    NavigationPluginInfo info = makeInfo(*state);
    {
        std::lock_guard lock(impl_->mutex);
        impl_->loaded.emplace(state->id, std::move(state));
    }
    reservation.release();
    return {std::move(info), NavigationPluginLoadError::none, {}};
}

NavigationPluginUnloadStatus NavigationPluginHost::unload(std::string_view id) {
    if (!impl_)
        return NavigationPluginUnloadStatus::notFound;
    PluginState* selected{};
    {
        std::lock_guard lock(impl_->mutex);
        const auto found = impl_->loaded.find(id);
        if (found == impl_->loaded.end())
            return NavigationPluginUnloadStatus::notFound;
        if (found->second->unloading)
            return NavigationPluginUnloadStatus::busy;
        found->second->unloading = true;
        selected = found->second.get();
    }
    if (!unregisterContributions(impl_->services, *selected, true)) {
        std::lock_guard lock(impl_->mutex);
        selected->unloading = false;
        return NavigationPluginUnloadStatus::busy;
    }
    const bool deferred = selected->lifetime.use_count() > 1;
    std::unique_ptr<PluginState> removed;
    {
        std::lock_guard lock(impl_->mutex);
        const auto found = impl_->loaded.find(id);
        if (found == impl_->loaded.end() || found->second.get() != selected)
            return NavigationPluginUnloadStatus::notFound;
        removed = std::move(found->second);
        impl_->loaded.erase(found);
    }
    removed.reset();
    return deferred ? NavigationPluginUnloadStatus::deferredUntilUnused
                    : NavigationPluginUnloadStatus::unloaded;
}

std::optional<NavigationPluginInfo> NavigationPluginHost::plugin(std::string_view id) const {
    if (!impl_)
        return std::nullopt;
    std::lock_guard lock(impl_->mutex);
    const auto found = impl_->loaded.find(id);
    return found == impl_->loaded.end() || found->second->unloading
               ? std::nullopt
               : std::optional<NavigationPluginInfo>{makeInfo(*found->second)};
}

std::vector<NavigationPluginInfo> NavigationPluginHost::plugins() const {
    std::vector<NavigationPluginInfo> result;
    if (!impl_)
        return result;
    std::lock_guard lock(impl_->mutex);
    result.reserve(impl_->loaded.size());
    for (const auto& [id, plugin] : impl_->loaded) {
        static_cast<void>(id);
        if (plugin->unloading)
            continue;
        result.push_back(makeInfo(*plugin));
    }
    return result;
}

} // namespace beyond_the_stars
