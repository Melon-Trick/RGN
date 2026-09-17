#pragma once
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>

#include <cmath>
#include <optional>
namespace beyond_the_stars::abi_detail {
inline BtsQueryPolicyContext writePolicyContext(const QueryPolicyContext& value) {
    return {sizeof(BtsQueryPolicyContext),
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
}
inline std::optional<QueryPolicyContext> readPolicyContext(const BtsQueryPolicyContext* value) {
    if (!value || value->struct_size < sizeof(*value)
        || value->struct_version != BTS_NATIVE_STRUCT_VERSION_1
        || value->operation > BTS_QUERY_POLICY_HEURISTIC || !std::isfinite(value->default_value)
        || value->default_value < 0
        || (value->operation == BTS_QUERY_POLICY_FILTER && value->default_value != 0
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
} // namespace beyond_the_stars::abi_detail
