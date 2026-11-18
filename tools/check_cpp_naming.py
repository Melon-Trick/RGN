"""Read-only clang-tidy naming audit of owned C++, using existing CMake databases.

No configuration, source fixes, build, installation or download is performed.
JSON goes to stdout; bounded progress/diagnostics go to stderr. A platform's
missing files stay explicit: successful translation units alone do not imply
that every header, platform branch or declaration was inspected.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys

from format_cpp import ROOT, OWNERS, UPSTREAM, SUFFIXES


def owned(name):
    return (name.startswith(OWNERS) and not name.startswith(UPSTREAM)
            and "/vendor/" not in name and Path(name).suffix in SUFFIXES)


def relative(path):
    try:
        return Path(path).resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return ""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--database", type=Path, action="append", required=True,
                        help="existing compile_commands.json directory; repeat for products")
    parser.add_argument("--tidy", default=shutil.which("clang-tidy-22"))
    parser.add_argument("--extra-arg", action="append", default=[],
                        help="explicit target/resource-dir needed by an installed toolchain")
    parser.add_argument("--jobs", type=int, choices=range(1, 5), default=1)
    parser.add_argument("--require-complete", action="store_true",
                        help="fail if this platform did not parse every owned source/header")
    args = parser.parse_args()
    if not args.tidy:
        raise RuntimeError("clang-tidy 22 requis ; fournir --tidy (aucun téléchargement)")
    version = subprocess.run([args.tidy, "--version"], check=True, capture_output=True,
                             text=True, timeout=30).stdout.strip()
    if not re.search(r"\bversion 22\.", version):
        raise RuntimeError(f"clang-tidy 22 attendu, obtenu : {version}")
    config = ROOT / ".clang-tidy"
    verified = subprocess.run([args.tidy, "--config-file=" + str(config), "--verify-config"],
                              check=True, capture_output=True, text=True, timeout=30)
    # LLVM can return zero for an unknown option: do not accept a silently
    # ignored rule as enforcement of the documented convention.
    if re.search(r"\b(warning|error):", verified.stdout + verified.stderr):
        raise RuntimeError(verified.stdout + verified.stderr)
    names = subprocess.run(["git", "ls-files", "-z", "--cached", "--others",
                            "--exclude-standard", "--", "modules", "tools/studio",
                            "platform-test/bindings-generation/cpp"], cwd=ROOT,
                           check=True, capture_output=True, timeout=30).stdout
    inventory = sorted({name for name in names.decode("utf-8").split("\0") if owned(name)})
    units = {}
    for database in args.database:
        database = database.resolve(strict=True)
        for entry in json.loads((database / "compile_commands.json").read_text(encoding="utf-8")):
            source = Path(entry["file"])
            if not source.is_absolute():
                source = Path(entry["directory"]) / source
            name = relative(source)
            if name in inventory and source.suffix in {".cpp", ".cc", ".c"}:
                # One normal TU suffices for declarations shared by sanitized
                # targets. Distinct platform builds are audited separately.
                units.setdefault(name, database)
    if not units:
        raise RuntimeError("Aucune unité RGN dans les bases fournies")

    def scan(item):
        name, database = item
        command = [args.tidy, str(ROOT / name), "-p", str(database),
                   "--config-file=" + str(config), "--quiet", "--extra-arg=-H"]
        command += ["--extra-arg=" + value for value in args.extra_arg]
        result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True,
                                encoding="utf-8", errors="replace", timeout=120)
        output = result.stdout + result.stderr
        if len(output.encode("utf-8")) > 1 << 20:
            raise RuntimeError(f"Diagnostic supérieur à 1 Mio : {name}")
        covered = {name}
        for included in re.findall(r"^\.+ (.+)$", result.stderr, re.MULTILINE):
            candidate = relative(included.strip())
            if candidate in inventory:
                covered.add(candidate)
        diagnostics = [line for line in output.splitlines()
                       if re.search(r":\d+:\d+: (warning|error|fatal error):", line)]
        # A failed parse never contributes to coverage, even if some headers
        # appeared before its error. Full command is retained for reproduction.
        print(f"{name}: exit={result.returncode}, diagnostics={len(diagnostics)}",
              file=sys.stderr, flush=True)
        for line in diagnostics:
            print(line, file=sys.stderr)
        if result.returncode and not diagnostics:
            print(output[-4000:], file=sys.stderr)
        return dict(file=name, command=command, exit=result.returncode,
                    diagnostics=diagnostics, covered=sorted(covered) if not result.returncode else [])

    with ThreadPoolExecutor(max_workers=args.jobs) as executor:
        results = list(executor.map(scan, sorted(units.items())))
    covered = sorted({name for result in results for name in result["covered"]})
    missing = sorted(set(inventory) - set(covered))
    report = dict(tool=version, config_sha256=hashlib.sha256(config.read_bytes()).hexdigest(),
                  inventory={name: hashlib.sha256((ROOT / name).read_bytes()).hexdigest()
                             for name in inventory},
                  covered=covered, missing=missing, results=results)
    encoded = json.dumps(report, indent=2, ensure_ascii=False)
    if len(encoded.encode("utf-8")) > 4 << 20:
        raise RuntimeError("Rapport supérieur à 4 Mio")
    print(encoded)
    return int(any(result["exit"] for result in results) or bool(args.require_complete and missing))


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
        print(str(error), file=sys.stderr)
        raise SystemExit(2)
