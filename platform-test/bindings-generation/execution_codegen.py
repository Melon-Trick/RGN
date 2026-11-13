# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Checked destruction policy; all reports, settings and host observations come from Clang."""
from values import Values, declaration


def emit(directory, include=None):
    header = "execution_probe.h"
    node = declaration("rgn_probe::ExecutionAssembly", include, header)
    operations = {n["name"] for n in node["inner"] if n["kind"] == "CXXMethodDecl"
                  and not n.get("isImplicit") and not n.get("explicitlyDeleted")}
    if operations != {"report", "observation", "hasPending", "stopping", "pendingSequence", "appliedCommands",
                      "physicsSteps", "navigationUsed", "physicsUsed", "propose", "apply",
                      "reconcile", "requestInterruption", "safetyTick"}:
        raise RuntimeError("Unclassified execution owner operation")
    values = Values(include, header)
    for root in ("rgn_probe::ExecutionSetup", "rgn_probe::ReceiptDelivery",
                 "rgn::ExecutionReport", "rgn::ExecutionUpdate", "rgn::MovementObservation"):
        values.add(root)
    files = values.emit(directory)
    (directory / "execution_maps.i").write_text(values.swig(), encoding="utf-8")
    return files | {"execution_maps.i"}
