# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Routing view policy over the actual profile header; no Java resolver or native root map."""
from values import Values, declaration


def public_methods(node):
    access, methods = "private", {}
    for child in node["inner"]:
        if child["kind"] == "AccessSpecDecl":
            access = child["access"]
        elif access == "public" and child["kind"] == "CXXMethodDecl" and not child.get("isImplicit") and not child.get("explicitlyDeleted"):
            methods[child["name"]] = child
    return methods


def emit(directory, include=None):
    header = "profile_probe.h"
    owners = {
        "ProfileAssembly": {"builder", "workUsed", "storageOwners"},
        "ProfileResult": {"status", "hasProfile", "hasRepair", "strategy", "repairStrategy",
                          "provenance", "memory", "storageOwners", "residentBytes", "share", "solve"},
    }
    for owner, classified in owners.items():
        if set(public_methods(declaration("rgn_probe::" + owner, include, header=header))) != classified:
            raise RuntimeError("Unclassified native peer operation: " + owner)
    builder = public_methods(declaration("rgn::NavigationProfileBuilder", include, header=header))
    supported = {"routing", "status", "compositionStatistics", "build"}
    deferred = {"configuration", "externalRequestPolicy", "commonRepair", "repair", "smoothing", "steering", "following", "execution"}
    if set(builder) != supported | deferred:
        raise RuntimeError("Unclassified public profile builder operation")
    routing = declaration("rgn::NavigationProfileBuilder::Routing", include, header=header)
    methods = public_methods(routing)
    if set(methods) != {"domains", "search", "commonRepair", "repair", "end"}:
        raise RuntimeError("Unclassified public routing operation")
    fields = [n for n in routing["inner"] if n["kind"] == "FieldDecl"]
    if routing.get("bases") or len(fields) != 1 or fields[0]["type"]["qualType"] != "NavigationProfileBuilder &":
        raise RuntimeError("Routing now carries state beyond its parent; revise the view policy")
    values = Values(include, header=header)
    for root in ("rgn_probe::ProfileSetup", "rgn::SearchLimits", "rgn::NavigationIncrementalResources",
                 "rgn::NavigationRoutingDomains", "rgn::NavigationResolutionLimits", "rgn::ConfigurationStatus",
                 "rgn::NavigationCompositionStatistics", "rgn::NavigationProvenance", "rgn::NavigationProfileMemory",
                 "rgn::SearchReport"):
        values.add(root)
    files = values.emit(directory)
    projection = ["// Generated Clang declarations for SWIG only; C++ compiles the real headers.\nnamespace rgn { class WorkBudget;\n"]
    for name, (kind, fields) in values.nodes.items():
        if not name.startswith("rgn::"):
            continue
        short = name.split("::")[-1]
        if kind == "enum":
            projection.append("enum class " + short + " {" + ",".join(fields) + "};\n")
        else:
            node = declaration(name, include, header=header)
            projection.append("struct " + short + " {\n")
            for field, field_type in fields:
                projection.append(field_type + " " + field + ";\n")
            for method in node["inner"]:
                if method["kind"] == "CXXConstructorDecl" and not method.get("isImplicit") and not method.get("explicitlyDeleted"):
                    parameters = [p["type"]["qualType"] for p in method.get("inner", []) if p["kind"] == "ParmVarDecl"]
                    projection.append(short + "(" + ",".join(parameters) + ")" + method["type"]["qualType"].rsplit(")", 1)[1] + ";\n")
            projection.append("};\n")
    def method_declaration(method):
        signature = method["type"]["qualType"]
        parameters = [p["type"]["qualType"] + " " + p.get("name", "argument"+str(i)) for i,p in enumerate(p for p in method.get("inner", []) if p["kind"] == "ParmVarDecl")]
        return signature.split("(", 1)[0] + method["name"] + "(" + ",".join(parameters) + ")" + signature.rsplit(")", 1)[1] + ";\n"
    projection.append("struct NavigationProfileBuild;\nclass NavigationProfileBuilder { public: class Routing { public:\n")
    projection.extend(method_declaration(methods[name]) for name in sorted(methods))
    projection.append("};\n")
    projection.extend(method_declaration(builder[name]) for name in sorted(supported))
    projection.append("};\n}\n")
    ignores = ["%ignore " + name + ";\n" for name,(kind,_) in values.nodes.items() if kind == "enum"]
    (directory / "profile_declarations.i").write_text("".join(ignores + projection), encoding="utf-8")
    (directory / "profile_maps.i").write_text(values.swig(), encoding="utf-8")
    selection = [f"%ignore rgn::NavigationProfileBuilder::{name};" for name in sorted(deferred)]
    (directory / "profile_selection.i").write_text("\n".join(selection)+"\n", encoding="utf-8")
    return files | {"profile_maps.i", "profile_selection.i", "profile_declarations.i"}
