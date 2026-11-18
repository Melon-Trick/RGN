"""Run the pinned clang-format on RGN-owned C++; never format retained upstreams."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
VERSION = (ROOT / ".clang-format-version").read_text(encoding="utf-8").strip()
OWNERS = ("modules/rgn-kernel/include/", "modules/rgn-kernel/src/", "modules/rgn-kernel/tests/",
          "tools/studio/src/", "tools/studio/tests/",
          "modules/rgn-c-bindings/src/", "modules/rgn-c-bindings/tests/",
          "modules/rgn-java-bindings/src/main/cpp/",
          "modules/rgn-java-bindings/src/test/c/",
          "modules/rgn-java-bindings/src/test/cpp/", "platform-test/bindings-generation/cpp/")
UPSTREAM = "modules/rgn-kernel/src/world/ground/recast/"
SUFFIXES = {".h", ".hpp", ".cpp", ".cc", ".c"}


def run(args, **kwargs):
    return subprocess.run(args, cwd=ROOT, check=True, capture_output=True, timeout=60, **kwargs)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--write", action="store_true")
    mode.add_argument("--check", action="store_true")
    parser.add_argument("--formatter", default=os.environ.get("RGN_CLANG_FORMAT"))
    args = parser.parse_args()
    executable = args.formatter or shutil.which("clang-format-" + VERSION.split(".")[0]) or shutil.which("clang-format")
    if not executable and os.name == "nt" and shutil.which("wsl.exe"):
        # The same script/config/version runs in WSL, without a second source
        # tree, cache or shell-built command. An explicit tool path never falls
        # back silently. Other hosts use their installed native executable.
        path = run(["wsl.exe", "--exec", "wslpath", "-a", str(ROOT)], text=True).stdout.strip()
        return subprocess.run(["wsl.exe", "--exec", "python3", path + "/tools/format_cpp.py",
                               "--write" if args.write else "--check"], cwd=ROOT, check=False).returncode
    if not executable:
        raise RuntimeError(f"clang-format {VERSION} requis ; fournir --formatter ou RGN_CLANG_FORMAT")
    version = run([executable, "--version"], text=True).stdout.strip()
    found = re.search(r"\bversion (\d+\.\d+\.\d+)", version)
    if not found or found.group(1) != VERSION:
        raise RuntimeError(f"Version attendue {VERSION}, obtenue : {version}")
    paths = run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", "modules",
                 "tools/studio", "platform-test/bindings-generation/cpp"]).stdout
    changed = []
    selected = sorted({name for name in paths.decode("utf-8").split("\0")
                       if name.startswith(OWNERS) and not name.startswith(UPSTREAM)
                       and "/vendor/" not in name and Path(name).suffix in SUFFIXES})
    for name in selected:
        path = ROOT / name
        relative = path.resolve().relative_to(ROOT).as_posix()
        if not relative.startswith(OWNERS) or relative.startswith(UPSTREAM) or "/vendor/" in relative:
            raise RuntimeError(f"Source hors propriétaire : {name}")
        if not path.is_file():
            raise RuntimeError(f"Source absente : {name}")
        before = path.read_bytes()
        after = run([executable, "--style=file", "--Werror", "--fail-on-incomplete-format",
                     "--assume-filename=" + str(path)], input=before).stdout
        # Conservative guard against include/using reordering or token rewrites.
        # Literal/comment formatting is disabled in .clang-format. This check
        # is NOT a C++ semantic proof; component builds remain separate.
        if b"".join(before.split()) != b"".join(after.split()):
            raise RuntimeError(f"Changement hors espaces refusé : {name}")
        if before != after:
            changed.append(name)
            if args.write:
                path.write_bytes(after)
    print(f"clang-format {VERSION} : {len(selected)} fichiers RGN, {len(changed)} "
          + ("formatés" if args.write else "à formater"))
    if args.check and changed:
        print("\n".join(changed))
        return 1
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
        print(str(error), file=sys.stderr)
        raise SystemExit(2)
