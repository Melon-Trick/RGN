#include <rgn/ffi/framework/ownership/retained_host_callback.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/trajectory/smoothing_settings.h> // IWYU pragma: keep (context settings definition)
#include <rgn/motion/trajectory/smoothing_strategy.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace {
class HostSmoothing final
    : private rgn::ffi_detail::RetainedHostCallback<RgnSmoothingStrategySettings> {
public:
    explicit HostSmoothing(RgnSmoothingStrategySettings settings)
        : RetainedHostCallback(settings) {}
    bool propose(const rgn::SmoothingContext& context, std::span<rgn::Vec3> points) const {
        using rgn::ffi_detail::convert;
        std::vector<RgnVec3> source;
        source.reserve(context.source.size());
        for (const auto point : context.source)
            source.push_back(convert(point));
        auto output = source;
        const auto& s = context.settings;
        const RgnSmoothingContext borrowed{sizeof(RgnSmoothingContext),
                                           RGN_NATIVE_STRUCT_VERSION_1,
                                           context.stamp.domain.value(),
                                           context.stamp.source,
                                           context.stamp.revision,
                                           context.agentRadius,
                                           {static_cast<uint32_t>(s.mode),
                                            s.maximumKnotOffset,
                                            s.preferredClearance,
                                            s.curvatureWeight,
                                            s.clearanceWeight,
                                            static_cast<uint32_t>(s.iterations)},
                                           source.data(),
                                           source.size()};
        if (settings_.propose(settings_.user_data, &borrowed, output.data())
            != RGN_NAVIGATION_SUCCESS)
            return false;
        for (std::size_t i = 0; i < points.size(); ++i)
            points[i] = convert(output[i]);
        return true;
    }
};
} // namespace

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_smoothing_strategy_create(
    const RgnSmoothingStrategySettings* settings, RgnSmoothingStrategy** output) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null smoothing output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(RgnSmoothingStrategySettings)) || !settings->propose
        || !validCallbackOwnership(*settings))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid smoothing callbacks or ownership");
    return protect([&]() -> RgnNavigationStatus {
        auto host = std::make_shared<HostSmoothing>(*settings);
        auto result = std::make_unique<RgnSmoothingStrategy>();
        result->value = std::make_shared<const SmoothingStrategy>(
            [host = std::move(host)](const SmoothingContext& context, std::span<Vec3> points) {
                return host->propose(context, points);
            });
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_smoothing_strategy_destroy(RgnSmoothingStrategy* strategy) {
    delete strategy;
}
}
