#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>

namespace {
class HostQueryPolicy final : public beyond_the_stars::NavigationQueryPolicy {
public:
    explicit HostQueryPolicy(const BtsQueryPolicySettings& settings) : settings_(settings) {
        if (settings_.retain)
            settings_.retain(settings_.user_data);
    }
    HostQueryPolicy(const HostQueryPolicy&) = delete;
    HostQueryPolicy& operator=(const HostQueryPolicy&) = delete;
    HostQueryPolicy(HostQueryPolicy&&) = delete;
    HostQueryPolicy& operator=(HostQueryPolicy&&) = delete;
    ~HostQueryPolicy() override {
        if (settings_.release)
            settings_.release(settings_.user_data);
    }
    beyond_the_stars::QueryPolicyOperations operations() const noexcept override {
        return settings_.operations;
    }
    float evaluate(const beyond_the_stars::QueryPolicyContext& value) const override {
        const BtsQueryPolicyContext context{sizeof(BtsQueryPolicyContext),
                                            BTS_NATIVE_STRUCT_VERSION_1,
                                            value.domain.value(),
                                            value.source,
                                            value.revision,
                                            value.referenceFrame,
                                            value.frameRevision,
                                            {value.from.x, value.from.y, value.from.z},
                                            {value.to.x, value.to.y, value.to.z},
                                            value.fromReference,
                                            value.toReference,
                                            static_cast<uint32_t>(value.operation),
                                            value.defaultValue};
        float result = std::numeric_limits<float>::quiet_NaN();
        return settings_.evaluate(settings_.user_data, &context, &result) == BTS_NAVIGATION_SUCCESS
                   ? result
                   : std::numeric_limits<float>::quiet_NaN();
    }

private:
    BtsQueryPolicySettings settings_;
};
} // namespace

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_query_policy_create(
    const BtsQueryPolicySettings* settings, BtsNavigationQueryPolicy** output) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null policy output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(BtsQueryPolicySettings)) || !settings->evaluate
        || (settings->operations & ~allQueryPolicyOperations) != 0 || settings->reserved != 0
        || (!!settings->retain != !!settings->release)
        || (settings->user_data && !settings->retain))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid query policy callbacks or ownership");
    return protect([&]() -> BtsNavigationStatus {
        auto policy = std::make_unique<BtsNavigationQueryPolicy>();
        policy->value = std::make_shared<HostQueryPolicy>(*settings);
        *output = policy.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_query_policy_destroy(BtsNavigationQueryPolicy* policy) {
    delete policy;
}
}
