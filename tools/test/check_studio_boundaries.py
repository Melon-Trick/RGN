"""Guard the extracted Studio contracts, including transitive local includes.

This is deliberately a scoped boundary guard, not a global architecture score.
Compilation and shared GUI/headless contracts remain required.
"""

import argparse
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2] / "tools/editor"
INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]([^>"\n]+)[>"]', re.MULTILINE)
RULES = {
    "viewport-backend": ("include/bts_editor/viewport/sokol_renderer.h", "src/viewport/sokol/"),
    "selection": ("include/bts_editor/viewport/selection.h", "src/viewport/selection/"),
    "camera": ("include/bts_editor/presentation/", "src/presentation/"),
    "rendering": ("include/bts_editor/rendering/", "src/rendering/"),
    "tasks": ("include/bts_editor/framework/tasks/",),
    "jobs": ("include/bts_editor/jobs/", "src/jobs/"),
    "view": ("include/bts_editor/view/", "src/view/"),
    "actors": ("include/bts_editor/actors/", "src/actors/"),
    "avoidance-runtime": ("include/bts_editor/avoidance/", "src/avoidance/"),
    "navigation-build": ("include/bts_editor/navigation/", "src/navigation/"),
    "geometry": ("include/bts_editor/geometry/", "src/geometry/"),
    "terrain-brush": ("include/bts_editor/scene/terrain/", "src/scene/terrain/"),
    "timeline": ("include/bts_editor/timeline/", "src/timeline/"),
    "collision": ("include/bts_editor/body_audit.h", "src/body_audit.cpp"),
    "action-geometry": ("include/bts_editor/action_trajectory.h", "src/action_trajectory.cpp"),
    "report-values": ("include/bts_editor/reporting/run_report.h", "src/reporting/run_report.cpp"),
    "file-transport": ("include/bts_editor/framework/io/", "src/framework/io/"),
    "scene": ("include/bts_editor/scene/", "src/scene/"),
}
ISOLATED = {name: RULES[name] for name in ("view", "file-transport", "tasks")}
ORCHESTRATORS = {
    "include/bts_editor/scene/document.h",
    "include/bts_editor/runner.h",
    "include/bts_editor/application.h",
}


def violations(root=ROOT):
    root = root.resolve()
    files = {p.resolve(): p.read_text(encoding="utf-8")
             for tree in (root / "include", root / "src")
             for p in tree.rglob("*") if p.suffix in {".h", ".cpp"}}
    if not files:
        return [f"No Studio sources found under {root}"]
    basenames = {p.name for p in files}
    edges = {}
    external = {}
    errors = set()
    for source, text in files.items():
        name = source.relative_to(root).as_posix()
        # Composition chooses the implementation in the adapter, not in consumers.
        if (name == "include/bts_editor/runner.h"
                or (name.startswith("src/runner") and source.suffix == ".cpp")):
            code = re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.DOTALL)
            if re.search(r'\bLocalAvoidanceSystem\b', code):
                errors.add(f"runner: {name} depends on concrete ORCA implementation")
        edges[source], external[source] = [], []
        for spelling in INCLUDE.findall(text):
            if (name == "src/viewport/window.cpp" or name.startswith("src/viewport/input/")) and spelling.startswith(("sokol", "util/sokol")):
                errors.add(f"viewport: window controller imports backend {spelling}")
            candidates = (source.parent / spelling, root / "include" / spelling,
                          root / "src" / spelling)
            resolved = next((p.resolve() for p in candidates if p.resolve() in files), None)
            if resolved:
                edges[source].append(resolved)
            elif spelling.startswith("bts_editor/") or Path(spelling).name in basenames:
                errors.add(f"Unresolved Studio include {spelling} in {source.relative_to(root)}")
            else:
                external[source].append(spelling)
    for rule, prefixes in RULES.items():
        for source in files:
            name = source.relative_to(root).as_posix()
            if not any(name == prefix or name.startswith(prefix) for prefix in prefixes):
                continue
            pending, visited = [source], set()
            while pending:
                dependency = pending.pop()
                if dependency in visited:
                    continue
                visited.add(dependency)
                relative = dependency.relative_to(root).as_posix()
                forbidden = ORCHESTRATORS if rule != "scene" else {
                    "include/bts_editor/runner.h", "include/bts_editor/application.h",
                    "include/bts_editor/body_audit.h",
                }
                if rule == "jobs":
                    forbidden = {"include/bts_editor/application.h"}
                if rule == "selection":
                    forbidden = {"include/bts_editor/runner.h", "include/bts_editor/application.h"}
                if relative in forbidden:
                    errors.add(f"{rule}: {name} depends on orchestrator {relative}")
                if rule == "geometry" and relative.startswith((
                        "include/bts_editor/actors/", "src/actors/",
                        "include/bts_editor/scene/", "src/scene/")):
                    errors.add(f"geometry: {name} depends on a geometry consumer {relative}")
                if rule == "scene" and any(s.startswith("Jolt/") for s in external[dependency]):
                    errors.add(f"scene: {name} depends on the physics backend")
                if rule in {"actors", "rendering", "camera", "selection"} and any(s.startswith(("Jolt/", "sokol", "imgui", "ImGuizmo"))
                                            for s in external[dependency]):
                    errors.add(f"{rule}: {name} depends on a concrete presentation/physics backend")
                if rule in ISOLATED:
                    if not any(relative.startswith(prefix) for prefix in ISOLATED[rule]):
                        errors.add(f"{rule}: {name} depends on another feature contract {relative}")
                    for spelling in external[dependency]:
                        if spelling.startswith(("beyond_the_stars/", "Jolt/", "sokol", "imgui", "ImGuizmo")):
                            errors.add(f"{rule}: {name} depends on backend {spelling}")
                pending.extend(edges[dependency])
    return sorted(errors)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    args = parser.parse_args()
    errors = violations(args.root)
    for error in errors:
        print(error)
    if not errors:
        print("Studio extracted boundaries: passed (" + ", ".join(RULES) + ")")
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())
