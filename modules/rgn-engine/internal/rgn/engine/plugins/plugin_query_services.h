#pragma once
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/core/query_policy_invocation.h>
#include <rgn/plugin_api.h>

#include <cstdint>
namespace rgn {
class Volume;
namespace plugin_detail {
std::uint64_t requestedQueryServices(const QueryOptions&) noexcept;
/// Scoped state shared by all service calls from one host query.
class QueryServices final {
public:
    QueryServices(const QueryOptions&, const Volume*);
    const RgnPluginQueryServices& view() const noexcept {
        return view_;
    }
    bool failed() const noexcept {
        return failed_ || policy_.failed();
    }

private:
    static RgnPluginStatus evaluatePolicy(void*, const RgnQueryPolicyContext*, float*);
    static RgnPluginStatus
    evaluateVoxel(void*, std::uint32_t, RgnPluginInt3, RgnPluginInt3, float, float*);
    static RgnPluginStatus expanded(void*, RgnPluginInt3, float);
    RgnPluginStatus reject() noexcept {
        failed_ = true;
        return RGN_PLUGIN_INVALID_ARGUMENT;
    }
    const QueryOptions& options_;
    const Volume* volume_;
    query_detail::QueryPolicyInvocation policy_;
    bool failed_{};
    RgnPluginQueryServices view_;
};
} // namespace plugin_detail
} // namespace rgn
