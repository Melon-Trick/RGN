#pragma once
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_query_policy.h>

#include <cmath>
#include <optional>
namespace rgn::abi_detail {
inline RgnQueryPolicyContext writePolicyContext(const QueryPolicyContext& value) {
    return {sizeof(RgnQueryPolicyContext),
            RGN_NATIVE_STRUCT_VERSION_1,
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
}
inline std::optional<QueryPolicyContext> readPolicyContext(const RgnQueryPolicyContext* value) {
    if (!value || value->struct_size < sizeof(*value)
        || value->struct_version != RGN_NATIVE_STRUCT_VERSION_1
        || value->operation > RGN_QUERY_POLICY_HEURISTIC || !std::isfinite(value->default_value)
        || value->default_value < 0
        || (value->operation == RGN_QUERY_POLICY_FILTER && value->default_value != 0
            && value->default_value != 1))
        return std::nullopt;
    QueryPolicyContext result{NavDomain::fromValue(value->domain),
                              value->source,
                              value->revision,
                              value->reference_frame,
                              value->frame_revision,
                              {value->from.x, value->from.y, value->from.z},
                              {value->to.x, value->to.y, value->to.z},
                              value->from_reference,
                              value->to_reference,
                              static_cast<QueryPolicyOperation>(value->operation),
                              value->default_value};
    return result.domain.valid() && result.from.finite() && result.to.finite()
               ? std::optional{result}
               : std::nullopt;
}
} // namespace rgn::abi_detail
