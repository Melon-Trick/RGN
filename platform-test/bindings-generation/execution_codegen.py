# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Checked destruction policy; all reports, settings and host observations come from Clang."""
from values import Values, declaration


HEADER = "execution_probe.h"
OWNER = "rgn_probe::ExecutionAssembly"
SETUP = "rgn_probe::ExecutionSetup"
DELIVERY = "rgn_probe::ReceiptDelivery"
UPDATE = "rgn::ExecutionUpdate"
COUNTER = "std::uint64_t"

# Classify the operation forms whose arguments/results the probes can copy.
# Location and projection order come from the declaration, not a C/Java DTO.
OPERATIONS = {
    "report": ("rgn::ExecutionReport", (), "const noexcept"),
    "observation": ("rgn::MovementObservation", (), "const"),
    "hasPending": ("bool", (), "const noexcept"),
    "stopping": ("bool", (), "const noexcept"),
    "pendingSequence": (COUNTER, (), "const"),
    "appliedCommands": (COUNTER, (), "const noexcept"),
    "physicsSteps": (COUNTER, (), "const noexcept"),
    "navigationUsed": (COUNTER, (), "const noexcept"),
    "physicsUsed": (COUNTER, (), "const noexcept"),
    "propose": (UPDATE, ("double",), ""),
    "apply": (UPDATE, ("ReceiptDelivery",), ""),
    "reconcile": (UPDATE, (), ""),
    "requestInterruption": (UPDATE, (), "noexcept"),
    "safetyTick": ("void", ("double",), ""),
}


def contract(include=None):
    node = declaration(OWNER, include, HEADER, jni=False)
    methods = [n for n in node["inner"] if n["kind"] == "CXXMethodDecl"
               and not n.get("isImplicit") and not n.get("explicitlyDeleted")]
    if len(methods) != len(OPERATIONS) or {method["name"] for method in methods} != OPERATIONS.keys():
        raise RuntimeError("Unclassified execution owner operation")
    operations = {}
    values = Values(include, HEADER, jni=False)
    for root in (SETUP, DELIVERY):
        values.add(root)
    for method in methods:
        name = method["name"]
        result, forms, qualifiers = OPERATIONS[name]
        parameters = [part for part in method.get("inner", []) if part["kind"] == "ParmVarDecl"]
        signature = f"{result} ({', '.join(forms)}) {qualifiers}".strip()
        if (method["type"]["qualType"] != signature or method.get("storageClass") == "static"
                or any("init" in part or "name" not in part for part in parameters)):
            raise RuntimeError("Unclassified execution signature: " + name)
        operations[name] = (result, [(part["name"], part["type"]["qualType"])
                                     for part in parameters], qualifiers.startswith("const"))
        if result != "void":
            values.add(result)
    return operations, values


def emit_java(directory, values):
    files = values.emit(directory)
    (directory / "execution_maps.i").write_text(values.swig(), encoding="utf-8")
    return files | {"execution_maps.i"}


def emit(directory, include=None):
    _, values = contract(include)
    return emit_java(directory, values)
