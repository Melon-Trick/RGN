#include <beyond_the_stars/engine/plugins/plugin_query_policy_context.h>
#include <beyond_the_stars/ffi/framework/ownership/retained_host_callback.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>

#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

namespace {
class HostQueryPolicy final
    : public beyond_the_stars::NavigationQueryPolicy,
      private beyond_the_stars::ffi_detail::RetainedHostCallback<BtsQueryPolicySettings> {
public:
    explicit HostQueryPolicy(BtsQueryPolicySettings settings) : RetainedHostCallback(settings) {}
    beyond_the_stars::QueryPolicyOperations operations() const noexcept override {
        return settings_.operations;
    }
    float evaluate(const beyond_the_stars::QueryPolicyContext& value) const override {
        const auto context = beyond_the_stars::abi_detail::writePolicyContext(value);
        float result = std::numeric_limits<float>::quiet_NaN();
        return settings_.evaluate(settings_.user_data, &context, &result) == BTS_NAVIGATION_SUCCESS
                   ? result
                   : std::numeric_limits<float>::quiet_NaN();
    }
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
        || !validCallbackOwnership(*settings))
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
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_query_policy_retain(
    const BtsNavigationQueryPolicy* value, BtsNavigationQueryPolicy** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null retained policy output");
    *output = nullptr;
    if (!value || !value->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null query policy");
    return protect([&] {
        *output = new BtsNavigationQueryPolicy{value->value};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_query_policy_evaluate(
    const BtsNavigationQueryPolicy* value, const BtsQueryPolicyContext* context, float* output) {
    const auto in = abi_detail::readPolicyContext(context);
    if (!value || !value->value || !in || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid policy evaluation");
    const auto retained = value->value;
    return protect([&] {
        *output = retained->evaluate(*in);
        return BTS_NAVIGATION_SUCCESS;
    });
}
}
