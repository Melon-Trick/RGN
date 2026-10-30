"""Gradle adapter for existing CMake trees and explicit development scopes.

No configure, cleanup, retry or alternate-tool fallback is performed here.
The existing development/cache adapters remain the owners of those contracts.
Gradle serializes this adapter's writers within one invocation; callers must
also keep external builds of the same tree serialized.
"""

import argparse
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/test"))
from development import POLICY, load_policy, resolve_tool
from development_scopes import compose_scopes
from regression.cmake import cache, read_cache


def command(args):
    """Admit one immutable selection before launching the owning build runner."""
    build = args.build.resolve()
    configured = read_cache(build)
    home = configured.get("CMAKE_HOME_DIRECTORY")
    if not home or Path(home).resolve() != ROOT:
        raise ValueError("Build belongs to another checkout; configure this repository first")
    configuration = args.configuration or configured.get("CMAKE_BUILD_TYPE")
    if not configuration:
        raise ValueError("A multi-configuration tree requires --configuration")
    configured = cache(build, {"configuration": configuration, "required_cache": {}})
    cmake = resolve_tool("cmake", configured=configured.get("CMAKE_COMMAND", ""))
    # Do not let CMake silently select a different generator tool after relocation.
    resolve_tool("build tool", configured=configured.get("CMAKE_MAKE_PROGRAM", ""))
    if args.operation == "build":
        if args.scope or not args.target or any(
                not re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.-]*", name) for name in args.target):
            raise ValueError("Build requires explicit target identities and no test scopes")
        return [cmake, "--build", str(build), "--config", configuration,
                "--parallel", str(args.jobs), "--target", *args.target]
    module_path = args.path.replace("\\", "/")
    if args.target or not args.scope or not args.output or module_path not in {"modules/rgn-engine", "modules/rgn-studio"}:
        raise ValueError("Check requires explicit scopes, an owned output and the module source path")
    if "auto" in args.scope or "full" in args.scope:
        raise ValueError("Gradle native checks require component scopes, not auto/full")
    _, selection = compose_scopes(load_policy(POLICY), args.scope, [])
    if selection["java"] or selection["python"] or not selection["tests"]:
        raise ValueError("Gradle native scopes must select CTests only; Java/Python run separately")
    ctest = resolve_tool("ctest", configured=configured.get("CMAKE_CTEST_COMMAND", ""))
    return [sys.executable, "-B", str(ROOT / "tools/test/development.py"),
            "--build", str(build), "--configuration", configuration, "--jobs", str(args.jobs),
            "--cmake", cmake, "--ctest", ctest, "--path", module_path,
            "--output", str(args.output.resolve()),
            *(item for scope in args.scope for item in ("--scope", scope))]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--operation", choices=("build", "check"), required=True)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--configuration")
    parser.add_argument("--jobs", type=int, required=True)
    parser.add_argument("--target", action="append")
    parser.add_argument("--scope", action="append")
    parser.add_argument("--path", required=True)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    try:
        if args.jobs < 1:
            raise ValueError("jobs must be positive")
        selected = command(args)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    # Return the first failure unchanged; no implicit retry or configure on failure.
    return subprocess.run(selected, cwd=ROOT, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
