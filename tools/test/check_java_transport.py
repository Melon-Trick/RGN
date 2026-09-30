"""Boundaries of the extracted Java transport foundation and value codecs."""

import re
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
JAVA = ROOT / "bindings/java/src/main/java/fr/vriege/beyondthestar"
BASE = "fr.vriege.beyondthestar."
POLICY = ROOT / "bindings/java/internal-packages.json"

# Imports and qualified references have identical rules. Keep these narrow:
# the memory protocol is not allowed to acquire geometry or navigation policy.
BOUNDARIES = {
    "internal/framework/memory": ("internal.framework.abi.", "internal.framework.memory."),
    "internal/framework/abi": (),
    "internal/framework/ownership": (),
    "internal/framework/loading": (),
    "internal/framework/invocation": (),
    "internal/geometry": ("internal.framework.abi.", "internal.framework.memory.", "geometry."),
}


def package_failures(packages):
    """The permitted dependency graph itself must remain acyclic."""
    failures, done = [], set()

    def visit(owner, stack):
        if owner in stack:
            failures.append("Package cycle: " + " -> ".join(stack + [owner]))
            return
        if owner in done:
            return
        for dependency in packages[owner]:
            if dependency not in packages:
                failures.append(f"Unknown package dependency {owner} -> {dependency}")
            else:
                visit(dependency, stack + [owner])
        done.add(owner)

    for owner in packages:
        visit(owner, [])
    return failures


def check(sources, packages=None):
    failures = []
    if packages is not None:
        failures.extend(package_failures(packages))
    for path, source in sources.items():
        if path == "internal/NativeMemory.java":
            failures.append("Retired aggregate NativeMemory; use the owning codec")
        clean = re.sub(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"', " ", source)
        if path == "module-info.java" and re.search(r"\bexports\s+[\w.]*\.internal(?:[.;\s])", clean):
            failures.append("Internal transport packages must not be exported")
        if path == "internal/calls/NativeFunctions.java" and re.search(
                r"\b(?:MethodHandle|NativeAbi|NativeDowncalls)\b", clean):
            failures.append("NativeFunctions composes feature adapters; it must not own downcalls")
        if packages is not None and path.startswith("internal/") and path.endswith(".java"):
            owner = ".".join(path.split("/")[1:-1])
            if owner not in packages:
                failures.append(f"Unowned Java transport package: {path}")
            else:
                references = re.sub(r"\bpackage\s+[\w.]+;", " ", clean)
                for dependency in re.findall(re.escape(BASE + "internal.") + r"((?:[a-z]\w*\.)+)[A-Z]", references):
                    target = dependency.rstrip(".")
                    if target != owner and target not in packages[owner]:
                        failures.append(f"{path}: undeclared package dependency {owner} -> {target}")
        for boundary, allowed in BOUNDARIES.items():
            if path != boundary and not path.startswith(boundary + "/"):
                continue
            # Package declarations are ownership, not dependency edges.
            clean = re.sub(r"\bpackage\s+[\w.]+;", " ", clean)
            for dependency in re.findall(re.escape(BASE) + r"([\w.]+)", clean):
                if not any(dependency.startswith(rule) if rule.endswith(".")
                           else dependency == rule or dependency.startswith(rule + ".")
                           for rule in allowed):
                    failures.append(f"{path}: forbidden dependency {dependency}")
    return sorted(set(failures))


def audit():
    policy = json.loads(POLICY.read_text(encoding="utf-8"))
    if policy.get("schema") != 1 or not isinstance(policy.get("packages"), dict):
        raise ValueError("Unsupported Java package ownership policy")
    return check({p.relative_to(JAVA).as_posix(): p.read_text(encoding="utf-8")
                  for p in JAVA.rglob("*.java")}, policy["packages"])


if __name__ == "__main__":
    failures = audit()
    print("\n".join(failures) if failures else "Java transport boundaries passed")
    raise SystemExit(bool(failures))
