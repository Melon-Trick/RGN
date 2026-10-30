"""Guard private motion-control ownership and CBS contract dependencies.

Public header paths remain stable. This lexical include graph checks the scoped
private boundaries; it does not establish global architectural compliance.
"""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
PREFIX = "rgn/motion/control/"
INCLUDES = re.compile(r"^\s*#\s*include\s*[<\"](rgn/[^>\"]+)[>\"]", re.MULTILINE)
KERNEL_ROOTS = {
    # ControllerIntent is the value-only candidate shared by the physical step kernel.
    # It owns neither a feature implementation nor publication/execution authority.
    "command_application.h", "controller_intent.h", "controller_intent_access.h", "controller_step_transaction.h",
    "kinematic_position.h", "velocity_envelope.h", "velocity_intent.h",
}


def audit(native=ROOT / "modules" / "rgn-engine"):
    private = native / "internal"
    package = private / PREFIX
    sources = {PREFIX + path.relative_to(package).as_posix(): path.read_text(encoding="utf-8")
               for path in sorted(package.rglob("*.h"))}
    graph = {name: set(INCLUDES.findall(text)) & sources.keys() for name, text in sources.items()}
    failures = []
    for name, text in sources.items():
        relative = name.removeprefix(PREFIX)
        if "/" not in relative and relative not in KERNEL_ROOTS:
            failures.append(f"{name}: private feature header needs an owning subpackage")
        if relative.startswith(("departure/", "node_retention/", "coupling_bounds/",
                                "difference_bounds/", "pair_matching/", "relative_bands/",
                                "relative_conflicts/", "route_masks/")):
            failures.append(f"{name}: retired private package")
        for dependency in INCLUDES.findall(text):
            if not (private / dependency).is_file() and not (native / "include" / dependency).is_file():
                failures.append(f"{name}: unresolved owned include {dependency}")
        for dependency in sorted(graph[name]):
            target = dependency.removeprefix(PREFIX)
            if relative.startswith("reservation/") and not target.startswith("reservation/"):
                failures.append(f"{name}: shared reservations must not import {dependency}")
            if relative.startswith("cbs/") and not target.startswith(("cbs/", "reservation/")):
                failures.append(f"{name}: CBS must not import consumer implementation {dependency}")

    visited, active = set(), []

    def visit(name):
        if name in active:
            failures.append("private include cycle: " + " -> ".join(active[active.index(name):] + [name]))
            return
        if name in visited:
            return
        active.append(name)
        for dependency in sorted(graph[name]):
            visit(dependency)
        active.pop()
        visited.add(name)

    for name in sorted(graph):
        visit(name)

    def dependencies(name, seen):
        if name in seen:
            return
        seen.add(name)
        for dependency in graph.get(name, ()):
            dependencies(dependency, seen)

    independent = [name for name in graph if name.startswith(PREFIX + "cbs/domains/")]
    independent.extend(name for name in graph if name == PREFIX + "cbs/domain_composition.h")
    independent.append(PREFIX + "cbs/search/contract.h")
    for name in independent:
        if name not in sources:
            failures.append(f"{name}: required shared contract missing")
        reached = set()
        dependencies(name, reached)
        forbidden = reached & {PREFIX + "cbs/search/" + file for file in
                               ("kernel.h", "algorithms.h", "exact_search.h", "bounded_search.h")}
        if forbidden:
            failures.append(f"{name}: contract/domain imports search implementation {sorted(forbidden)}")
    return failures, len(sources)


if __name__ == "__main__":
    failures, count = audit()
    print("\n".join(failures) if failures else
          f"Motion control: {count} private headers; ownership, include cycles and CBS boundary verified")
    raise SystemExit(bool(failures))
