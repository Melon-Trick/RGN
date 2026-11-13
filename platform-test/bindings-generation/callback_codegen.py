# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""One explicit callback-shape policy over Clang declarations, using RGN's existing runtime."""
from values import Values, declaration, qualify, PREAMBLE, PACKAGE, JNI_PACKAGE


def emit(directory, include=None):
    owner = declaration("rgn_probe::CallbackOwner", include)
    operations = {n["name"] for n in owner["inner"] if n["kind"] == "CXXMethodDecl" and not n.get("isImplicit") and not n.get("explicitlyDeleted")}
    if operations != {"description", "query"}:
        raise RuntimeError("Unclassified callback owner operation")
    node = declaration("rgn::MovementContingency", include)
    methods = {n["name"]: n for n in node["inner"] if n["kind"] == "CXXMethodDecl" and not n.get("isImplicit")}
    if set(methods) != {"description", "bounds"}:
        raise RuntimeError("Unclassified MovementContingency operation")
    metadata = methods["description"]
    query = methods["bounds"]
    if metadata["type"]["qualType"] != "const MovementContingencyDescription &() const noexcept":
        raise RuntimeError("Metadata policy requires immutable noexcept reference")
    parameters = [n for n in query["inner"] if n["kind"] == "ParmVarDecl"]
    if [n["type"]["qualType"] for n in parameters] != ["double", "double", "WorkContext &"] or not query.get("pure"):
        raise RuntimeError("Unsupported callback argument policy")
    result = qualify(query["type"]["qualType"].split("(", 1)[0].strip())
    if result != "rgn::MovementBoundsResult" or not query["type"]["qualType"].endswith(") const"):
        raise RuntimeError("Unsupported callback result policy")
    data_type = qualify(metadata["type"]["qualType"].split(" &", 1)[0].removeprefix("const "))
    values = Values(include)
    for root in (data_type, result, "rgn_probe::QueryLimits", "rgn_probe::QueryReport"):
        values.add(root)
    files = values.emit(directory)
    (directory / "value_maps.i").write_text(values.swig(), encoding="utf-8")
    files.add("value_maps.i")
    java_parameters = ", ".join(("double " + p.get("name", "argument" + str(i))) if i < 2 else "QueryContext context" for i, p in enumerate(parameters))
    names = [p.get("name", "argument" + str(i)) for i, p in enumerate(parameters)]
    source = f"public interface ContingencySource {{ {result.split('::')[-1]} {query['name']}({java_parameters}); }}\n"
    source = PREAMBLE + f"package {PACKAGE};\nimport rgn.support.QueryContext;\n" + source
    (directory / "ContingencySource.java").write_text(source, encoding="utf-8")
    bridge = PREAMBLE + f'''package {PACKAGE};
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
final class ContingencyCallbacks extends NativeCallback {{
    private ContingencyCallbacks() {{}}
    private static {result.split('::')[-1]} {query['name']}(ContingencySource source, double {names[0]}, double {names[1]}, long token) {{
        try(var context=NativeQueryContext.open(token)) {{
            return Objects.requireNonNull(source.{query['name']}({names[0]},{names[1]},context));
        }}
    }}
}}
'''
    (directory / "ContingencyCallbacks.java").write_text(bridge, encoding="utf-8")
    native_parameters = ", ".join(("double " + names[i]) if i < 2 else "rgn::WorkContext& " + names[i] for i in range(3))
    native = PREAMBLE + f'''#pragma once
#include "native_values.h"
#include "jni/support/callback_dispatch.h"
#include "jni/support/query_context.h"
#include <rgn/support/quota_resource.h>
#include <limits>
namespace rgn_probe {{
class ContingencyAdapter final : public rgn::MovementContingency {{
public:
    ContingencyAdapter(JNIEnv& env, {data_type} description, jobject source, std::uint64_t bytes)
        : description_(description), dispatch_(env, source, "{JNI_PACKAGE}/ContingencyCallbacks", 64), maximumBytes_(bytes) {{
        auto type=checked(env,env.FindClass("{JNI_PACKAGE}/ContingencySource"));
        requireInstance(env,source,type); env.DeleteLocalRef(type);
        if(bytes>std::numeric_limits<std::size_t>::max()) throw std::invalid_argument("Callback size does not fit this platform");
        bounds_=dispatch_.method(env,"{query['name']}","(L{JNI_PACKAGE}/ContingencySource;DDJ)L{JNI_PACKAGE}/{result.split('::')[-1]};");
    }}
    const {data_type}& {metadata['name']}() const noexcept override {{ return description_; }}
    {result} {query['name']}({native_parameters}) const override {{
        using Kind=rgn::MovementStatus;
        const auto fail=[](Kind status) {{ return {result}{{status,{{}}}}; }};
        // F fixed-shape fields/B callback allocations: O(F+B) conversion/cleanup
        // plus host work; O(B) scratch metadata and its payload use this grant.
        // One structural credit per dispatch. VM/allocator costs are excluded.
        constexpr auto payload=sizeof(double)*2+sizeof({result});
        if(maximumBytes_<payload) return fail(Kind::memoryLimit);
        if(!{names[2]}.work.consume(1)) return fail(Kind::workLimit);
        rgn::QuotaResource memory(static_cast<std::size_t>(maximumBytes_-payload),{names[2]}.memory);
        rgn::WorkContext context{{{names[2]}.work,memory}};
        std::optional<SuspendedQueryScope> suspended;
        if(auto* parent=QueryScope::current()) suspended.emplace(*parent);
        QueryScope scope(context);
        auto output=dispatch_.call(fail(Kind::callbackFailure),[&](JNIEnv& env,jclass type,jobject source) {{
            return readValue<{result}>(env,checked(env,env.CallStaticObjectMethod(type,bounds_,source,{names[0]},{names[1]},scope.token())));
        }});
        switch(scope.failure()) {{
        case ResourceFailure::workLimit: return fail(Kind::workLimit);
        case ResourceFailure::memoryLimit: return fail(Kind::memoryLimit);
        case ResourceFailure::allocationFailure: return fail(Kind::allocationFailure);
        case ResourceFailure::none: break;
        }}
        // Preserve the existing JNI result contract, not merely its field types.
        if(output.status==Kind::ready && !output.bounds) return fail(Kind::callbackFailure);
        if(output.status!=Kind::ready) output.bounds.reset();
        return output;
    }}
private:
    const {data_type} description_;
    CallbackDispatch dispatch_;
    const std::uint64_t maximumBytes_;
    jmethodID bounds_{{}};
}};
inline std::unique_ptr<rgn::MovementContingency> makeContingency({data_type} description,jobject source,std::uint64_t bytes) {{
    auto* call=Call::current();
    if(!call) throw std::logic_error("Callback construction requires its native owner call");
    required(call->environment(),source);
    return std::make_unique<ContingencyAdapter>(call->environment(),description,source,bytes);
}}
}}
'''
    (directory / "callback_adapter.h").write_text(native, encoding="utf-8")
    return files | {"ContingencySource.java", "ContingencyCallbacks.java", "callback_adapter.h"}
