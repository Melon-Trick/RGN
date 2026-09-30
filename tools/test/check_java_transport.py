"""Boundaries of the extracted Java transport foundation and value codecs."""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
JAVA = ROOT / "bindings/java/src/main/java/fr/vriege/beyondthestar"
BASE = "fr.vriege.beyondthestar."

# Imports and qualified references have identical rules. Keep these narrow:
# the memory protocol is not allowed to acquire geometry or navigation policy.
BOUNDARIES = {
    "internal/framework/memory": ("internal.NativeAbi",),
    "internal/NativeGeometry.java": ("internal.NativeAbi", "internal.framework.memory.", "geometry."),
}


def check(sources):
    failures = []
    for path, source in sources.items():
        if path == "internal/NativeMemory.java":
            failures.append("Retired aggregate NativeMemory; use the owning codec")
        clean = re.sub(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"', " ", source)
        if path == "module-info.java" and re.search(r"\bexports\s+[\w.]*\.internal(?:[.;\s])", clean):
            failures.append("Internal transport packages must not be exported")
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
    return check({p.relative_to(JAVA).as_posix(): p.read_text(encoding="utf-8")
                  for p in JAVA.rglob("*.java")})


if __name__ == "__main__":
    failures = audit()
    print("\n".join(failures) if failures else "Java transport boundaries passed")
    raise SystemExit(bool(failures))
