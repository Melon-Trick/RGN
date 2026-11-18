"""Select the supported static search factory and query from native declarations."""
from cpp_callables import function, surface

QUERY_HEADER = "rgn/planning/search.h"
REGISTRY_HEADER = "rgn/planning/search_registry.h"
QUERY_SIGNATURES = {
    "advance": "SearchReport (std::uint64_t)",
    "report": "SearchReport () const noexcept",
    "cancel": "void () noexcept",
    "copyPath": "SearchCopyStatus (std::span<SearchPathStep>) noexcept",
}
# Prefix selection is composed inside the native navigation plan. Its selector
# borrows the physical preparer and the same grant, outside the raw query API.
NATIVE_PREFIX_SIGNATURES = {
    "selectPrefix": "SearchPrefixPath (SearchPrefixSelector &)",
    "copyPrefix": "SearchCopyStatus (std::span<SearchPathStep>) noexcept",
}


def query_operations(frontend, query_header=QUERY_HEADER, registry_header=REGISTRY_HEADER):
    factory = function(frontend, "rgn::SearchFactory", registry_header)
    # The callback transfers the query owner. Source, work and upstream are
    # borrowed from the caller and must outlive the query that it returns.
    if factory.result != "std::unique_ptr<SearchQuery>" or factory.parameters != (
        "SearchSpace &",
        "SearchState",
        "WorkBudget &",
        "SearchLimits",
        "std::pmr::memory_resource &",
    ):
        raise RuntimeError("Unclassified native factory role")

    query = surface(frontend, "rgn::SearchQuery", query_header)
    methods = [method for method in query.methods if not method.deleted]
    signatures = QUERY_SIGNATURES | NATIVE_PREFIX_SIGNATURES
    if len(methods) != len(signatures) or {m.name for m in methods} != signatures.keys():
        raise RuntimeError("Unclassified query operation")
    if (
        not query.destructor
        or not query.destructor.declared_virtual
        or query.bases
        or query.fields
        or query.static_fields
        or any(
            method.static
            or method.access != "public"
            or method.type != signatures[method.name]
            or any(parameter.defaulted for parameter in method.parameters)
            for method in methods
        )
        or not query.method("advance").parameters[0].name
    ):
        raise RuntimeError("Unclassified query signature/exception policy")
    return {method.name: method for method in methods if method.name in QUERY_SIGNATURES}
