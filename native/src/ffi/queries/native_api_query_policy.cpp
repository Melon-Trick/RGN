#include <rgn/engine/plugins/plugin_query_policy_context.h>
#include <rgn/ffi/framework/ownership/retained_host_callback.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_query_policy.h>

#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>

using namespace rgn;
using namespace rgn::ffi_detail;

namespace {
class HostQueryPolicy final
    : public rgn::NavigationQueryPolicy,
      private rgn::ffi_detail::RetainedHostCallback<RgnQueryPolicySettings> {
public:
    explicit HostQueryPolicy(RgnQueryPolicySettings settings) : RetainedHostCallback(settings) {}
    rgn::QueryPolicyOperations operations() const noexcept override {
        return settings_.operations;
    }
    float evaluate(const rgn::QueryPolicyContext& value) const override {
        const auto context = rgn::abi_detail::writePolicyContext(value);
        float result = std::numeric_limits<float>::quiet_NaN();
        return settings_.evaluate(settings_.user_data, &context, &result) == RGN_NAVIGATION_SUCCESS
                   ? result
                   : std::numeric_limits<float>::quiet_NaN();
    }
};
} // namespace

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_query_policy_create(
    const RgnQueryPolicySettings* settings, RgnNavigationQueryPolicy** output) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null policy output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(RgnQueryPolicySettings)) || !settings->evaluate
        || (settings->operations & ~allQueryPolicyOperations) != 0 || settings->reserved != 0
        || !validCallbackOwnership(*settings))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid query policy callbacks or ownership");
    return protect([&]() -> RgnNavigationStatus {
        auto policy = std::make_unique<RgnNavigationQueryPolicy>();
        policy->value = std::make_shared<HostQueryPolicy>(*settings);
        *output = policy.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_query_policy_destroy(RgnNavigationQueryPolicy* policy) {
    delete policy;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_query_policy_retain(
    const RgnNavigationQueryPolicy* value, RgnNavigationQueryPolicy** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null retained policy output");
    *output = nullptr;
    if (!value || !value->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null query policy");
    return protect([&] {
        *output = new RgnNavigationQueryPolicy{value->value};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_query_policy_evaluate(
    const RgnNavigationQueryPolicy* value, const RgnQueryPolicyContext* context, float* output) {
    const auto in = abi_detail::readPolicyContext(context);
    if (!value || !value->value || !in || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid policy evaluation");
    const auto retained = value->value;
    return protect([&] {
        *output = retained->evaluate(*in);
        return RGN_NAVIGATION_SUCCESS;
    });
}
}
