#pragma once
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/core/query_policy_invocation.h>
#include <beyond_the_stars/plugin_api.h>

#include <cstdint>
namespace beyond_the_stars {
class Volume;
namespace plugin_detail {
std::uint64_t requestedQueryServices(const QueryOptions&) noexcept;
/// Scoped state shared by all service calls from one host query.
class QueryServices final {
public:
    QueryServices(const QueryOptions&, const Volume*);
    const BtsPluginQueryServices& view() const noexcept {
        return view_;
    }
    bool failed() const noexcept {
        return failed_ || policy_.failed();
    }

private:
    static BtsPluginStatus evaluatePolicy(void*, const BtsQueryPolicyContext*, float*);
    static BtsPluginStatus
    evaluateVoxel(void*, std::uint32_t, BtsPluginInt3, BtsPluginInt3, float, float*);
    static BtsPluginStatus expanded(void*, BtsPluginInt3, float);
    BtsPluginStatus reject() noexcept {
        failed_ = true;
        return BTS_PLUGIN_INVALID_ARGUMENT;
    }
    const QueryOptions& options_;
    const Volume* volume_;
    query_detail::QueryPolicyInvocation policy_;
    bool failed_{};
    BtsPluginQueryServices view_;
};
} // namespace plugin_detail
} // namespace beyond_the_stars
