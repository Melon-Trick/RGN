"""Keep local JetBrains VCS roots limited to the owning repository.

No Git refs, worktrees or user files are removed. --fix updates only VCS mappings
and ignored-root settings, retaining backups in build/ide-vcs-backups.
"""
import argparse
from datetime import datetime, timezone
from pathlib import Path
import re
import shutil
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]


def component(text, name):
    match = re.search(r'<component\b[^>]*name="' + re.escape(name)
                      + r'"[^>]*(?:/>|>.*?</component>)', text, re.DOTALL)
    return match


def replace_component(text, name, element):
    rendered = ET.tostring(element, encoding="unicode")
    match = component(text, name)
    if match:
        return text[:match.start()] + rendered + text[match.end():]
    return text.replace("</project>", "  " + rendered + "\n</project>")


def save(path, text):
    if path.exists() and path.read_text(encoding="utf-8") == text:
        return
    if path.exists():
        stamp = datetime.now(timezone.utc).strftime("%Y%m%d-%H%M%S-%f")
        backup = ROOT / "build/ide-vcs-backups" / (stamp + "-" + path.name)
        backup.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, backup)
    path.write_text(text, encoding="utf-8", newline="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fix", action="store_true", help="repair local IDE state")
    args = parser.parse_args()
    vcs = ROOT / ".idea/vcs.xml"
    if not vcs.exists():
        print("No local JetBrains VCS settings; nothing to check.")
        return 0
    text = vcs.read_text(encoding="utf-8")
    document = ET.fromstring(text)
    mappings = document.find("./component[@name='VcsDirectoryMappings']")
    roots = [] if mappings is None else list(mappings)
    correct = (len(roots) == 1 and roots[0].tag == "mapping"
               and roots[0].get("directory") in ("", "$PROJECT_DIR$")
               and roots[0].get("vcs") == "Git")
    if not args.fix:
        print("IDE VCS roots: " + ("main repository only" if correct else "unexpected mappings"))
        for root in roots:
            print("  " + root.get("directory", "") + " : " + root.get("vcs", ""))
        return 0 if correct else 1
    ignored = {e.get("directory") for e in roots
               if e.get("directory") not in (None, "", "$PROJECT_DIR$")}
    # Reference snapshots must remain available without appearing as IDE roots.
    ignored.update("$PROJECT_DIR$/" + p.parent.relative_to(ROOT).as_posix()
                   for p in (ROOT / "build").glob("*/.git"))
    clone = ROOT / "tools/codebase-memory-mcp/source/.git"
    if clone.exists():
        ignored.add("$PROJECT_DIR$/tools/codebase-memory-mcp/source")
    workspace = ROOT / ".idea/workspace.xml"
    if workspace.exists():
        state = workspace.read_text(encoding="utf-8")
        match = component(state, "VcsManagerConfiguration")
        config = (ET.fromstring(match.group()) if match else
                  ET.Element("component", name="VcsManagerConfiguration"))
        ignored_roots = config.find("ignored-roots")
        if ignored_roots is None:
            ignored_roots = ET.SubElement(config, "ignored-roots")
        existing = {p.get("value") for p in ignored_roots}
        for path in sorted(ignored - existing):
            ET.SubElement(ignored_roots, "path", value=path)
        save(workspace, replace_component(state, "VcsManagerConfiguration", config))
    only_main = ET.Element("component", name="VcsDirectoryMappings")
    ET.SubElement(only_main, "mapping", directory="$PROJECT_DIR$", vcs="Git")
    save(vcs, replace_component(text, "VcsDirectoryMappings", only_main))
    print("IDE VCS roots repaired: main repository only; reference roots ignored.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
