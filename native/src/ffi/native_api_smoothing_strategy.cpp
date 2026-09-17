#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/motion/trajectory/smoothing_strategy.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <span>
#include <vector>

namespace {
class HostSmoothing final {
public:
    explicit HostSmoothing(BtsSmoothingStrategySettings settings) : settings_(settings) {
        if (settings_.retain)
            settings_.retain(settings_.user_data);
    }
    HostSmoothing(const HostSmoothing&) = delete;
    HostSmoothing& operator=(const HostSmoothing&) = delete;
    HostSmoothing(HostSmoothing&&) = delete;
    HostSmoothing& operator=(HostSmoothing&&) = delete;
    ~HostSmoothing() {
        if (settings_.release)
            settings_.release(settings_.user_data);
    }
    bool propose(const beyond_the_stars::SmoothingContext& context,
                 std::span<beyond_the_stars::Vec3> points) const {
        using beyond_the_stars::ffi_detail::convert;
        std::vector<BtsVec3> source;
        source.reserve(context.source.size());
        for (const auto point : context.source)
            source.push_back(convert(point));
        auto output = source;
        const auto& s = context.settings;
        const BtsSmoothingContext borrowed{sizeof(BtsSmoothingContext),
                                           BTS_NATIVE_STRUCT_VERSION_1,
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
            != BTS_NAVIGATION_SUCCESS)
            return false;
        for (std::size_t i = 0; i < points.size(); ++i)
            points[i] = convert(output[i]);
        return true;
    }

private:
    BtsSmoothingStrategySettings settings_;
};
} // namespace

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_smoothing_strategy_create(
    const BtsSmoothingStrategySettings* settings, BtsSmoothingStrategy** output) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null smoothing output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(BtsSmoothingStrategySettings)) || !settings->propose
        || (!!settings->retain != !!settings->release)
        || (settings->user_data && !settings->retain))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid smoothing callbacks or ownership");
    return protect([&]() -> BtsNavigationStatus {
        auto host = std::make_shared<HostSmoothing>(*settings);
        auto result = std::make_unique<BtsSmoothingStrategy>();
        result->value = std::make_shared<const SmoothingStrategy>(
            [host = std::move(host)](const SmoothingContext& context, std::span<Vec3> points) {
                return host->propose(context, points);
            });
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_smoothing_strategy_destroy(BtsSmoothingStrategy* strategy) {
    delete strategy;
}
}
