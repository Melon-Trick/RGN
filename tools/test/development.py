"""Explicit, bounded feedback while RGN's replacement architecture is being designed."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
REPORT = ROOT / "test/benchmarks/reports/refoundation-20261103/retirement.json"
DOCUMENTS = ["README.md", "AGENTS.md", "remaining.md", "objectif.md", "docs/developpement.md",
             "docs/architecture.md",
             "docs/build.md",
             "docs/studio.md",
             "docs/navigation.md",
             "docs/kernel.md",
             "cahier_des_charges.md", "third_party.md",
             "docs/research/refoundation_sources.md",
             "test/fixtures/README.md", "test/benchmarks/README.md", "tools/profiling/README.md",
             "tools/test/DEVELOPMENT.md",
             "test/benchmarks/reports/refoundation-20261103/README.md"]


def normalized(data):
    if b"\0" not in data:
        try:
            data.decode("utf-8")
        except UnicodeDecodeError:
            pass
        else:
            return data.replace(b"\r\n", b"\n")
    return data


def retirement():
    for name in ("modules/rgn-engine", "config",
                 "test/lab", "test/runtime", "test/benchmarks/src"):
        assert not (ROOT / name).exists(), f"Old implementation still present: {name}"
    assert (ROOT / "docs/edgn/steering.txt").is_file(), "Missing user steering input"


def entrypoints():
    for name in ("reference/studio",
                 "tools/profiling/run_flamegraphs.sh", "tools/profiling/run_flamegraphs.ps1"):
        assert not (ROOT / name).exists(), f"Retired product entry point: {name}"
    workflows = sorted(p.name for p in (ROOT / ".github/workflows").glob("*.yml"))
    assert workflows == ["refoundation.yml"], f"Unexpected active workflows: {workflows}"
    for name in ("settings.gradle.kts", "build.gradle.kts", "modules/rgn-kernel/CMakeLists.txt",
                 "tools/studio/CMakeLists.txt"):
        assert (ROOT / name).is_file(), f"Missing approved foundation: {name}"


def preserved():
    # This frozen reference gate checks retirement only; replace it when approved
    # implementation work supersedes the reference material. An explicitly
    # authorized documentation pruning has its own snapshot; the original
    # retirement manifest is retained unchanged as historical evidence.
    documentation = REPORT.with_name("markdown-cleanup.json")
    snapshot = documentation if documentation.exists() else REPORT
    historical = json.loads(snapshot.read_text(encoding="utf-8"))["preserved"]
    studio = json.loads(REPORT.with_name("studio-retirement.json").read_text(encoding="utf-8"))["preserved"]
    studio_paths = [ROOT / group["path"] for group in studio]
    groups = [group for group in historical if group["path"] != "reference/studio"] + studio
    for group in groups:
        prefix = ROOT / group["path"]
        nested_studio = [path for path in studio_paths if path.is_relative_to(prefix) and path != prefix]
        paths = sorted(p.relative_to(ROOT).as_posix() for p in prefix.rglob("*") if p.is_file()
                       and "__pycache__" not in p.parts and p != ROOT / "test/fixtures/README.md"
                       and not any(p.is_relative_to(path) for path in nested_studio))
        digest = hashlib.sha256()
        for name in paths:
            content = hashlib.sha256(normalized((ROOT / name).read_bytes())).hexdigest()
            digest.update((name + "\0" + content + "\n").encode("utf-8"))
        assert len(paths) == group["files"], f"Reference file count changed: {prefix}"
        assert digest.hexdigest() == group["sha256_normalized_tree"], f"Reference content changed: {prefix}"


def documents():
    guides = [path for language in ("cpp", "java")
              for path in (ROOT / "docs" / language).rglob("*.md")]
    for path in [*(ROOT / name for name in DOCUMENTS), *sorted(guides)]:
        text = path.read_text(encoding="utf-8")
        # Code spans and backtick-fenced examples can contain patterns such
        # as [.] followed by a group. Those are literal Markdown, not links.
        text = re.sub(r"(?<!`)(`+)(?!`).*?(?<!`)\1(?!`)", "", text, flags=re.DOTALL)
        for link in re.findall(r"\]\(([^)]+)\)", text):
            if "://" not in link and not link.startswith("#"):
                target = (path.parent / link.split("#")[0]).resolve()
                assert target.is_relative_to(ROOT) and target.exists(), f"Broken link: {path}: {link}"


def grounding():
    backend = ROOT / "modules/rgn-kernel/src/world/ground/recast"
    if backend.exists():
        manifest = json.loads((backend / "manifest.json").read_text(encoding="utf-8"))
        listed = set()
        for item in manifest["files"]:
            name = item["path"]
            assert Path(name).name == name and name not in listed, "Invalid/duplicate backend path"
            listed.add(name)
            assert hashlib.sha256((backend / name).read_bytes()).hexdigest() == item["sha256"], name
        assert {p.name for p in backend.iterdir() if p.is_file()} == listed | {"manifest.json"}
    sources = (ROOT / "docs/research/refoundation_sources.md").read_text(encoding="utf-8")
    proposals = []
    for line in (ROOT / "cahier_des_charges.md").read_text(encoding="utf-8").splitlines():
        if re.match(r"\| P\d+", line):
            ids = set(re.findall(r"S\d+", line))
            works = {"ORCA-RVO2" if value in {"S05", "S06"} else value for value in ids}
            assert len(works) >= 3 and all(f"| {value} |" in sources for value in ids), line
            proposals.append(line.split("|")[1].strip())
    assert proposals and len(proposals) == len(set(proposals)), "Missing or duplicate proposal IDs"
    lock = (ROOT / "tools/profiling/analysis-tools.lock").read_text(encoding="utf-8")
    assert re.search(r"^FlameGraph\|https://github.com/brendangregg/FlameGraph.git\|[^|]+\|[0-9a-f]{40}$",
                     lock, re.MULTILINE), "FlameGraph must remain pinned"


def binding_commands(jobs, offline):
    windows = sys.platform == "win32"
    platform = "Windows" if windows else "Linux"
    products = ROOT / "build/gradle/products"
    kernel = products / "rgn-kernel/native" / platform
    jni = products / "rgn-java-bindings/native" / platform
    probe = products / "rgn-kernel/binding-probe" / platform
    bridge = probe / "c-bindings"
    package = bridge / "package"
    gradle = ROOT / ("gradlew.bat" if windows else "gradlew")
    command = [gradle, "--no-daemon", "--console=plain", f"-Prgn.jobs={jobs}"]
    if offline:
        command.append("--offline")
    java_tasks = (
        "testJniPublicSessionCompositionPackage", "testJniPublicSessionContractsPackage",
        "testJniPublicSessionOwnershipPackage", "testJniPublicSessionConsumersPackage",
        "testSourceCompositionRepairJava", "testJniCompatibilityJava",
        "testMovementRequestPackage", "testProfileCompositionPackage",
        "testJniPublicPhaseConsumersPackage", "testJniCoordinationReplayConsumersPackage",
        "testRegionalRoutePackage", "testJniRegionalPlanConsumersPackage",
        "testJniRegionalPlanResourcesPackage",
        "testJniCompositionResourcesPackage", "testVolumeProviderResourcesPackage",
        "testMovementSourceResourcesPackage",
        "testGenericPreparationResourcesPackage", "testSteeringRegistryResourcesPackage",
        "testSmoothingRegistryContractsPackage", "testJniFollowingResourcesPackage",
        "testJniGroundConsumersPackage", "testPreparedMovementResourcesPackage",
        "testJniChoiceCompositionResourcesPackage", "testJniSteeringExecutionResourcesPackage",
        "testJniCoordinatedResourcesPackage",
        "testVolumeHostSmoothingPackage", "testJniCoordinationScheduleResourcesPackage",
        "testJniRawQueryResourcesPackage", "testJniSearchFactoriesResourcesPackage",
        "testJniIncrementalFactoriesResourcesPackage",
    )
    yield [*command, *(f":rgn-java-bindings:{task}" for task in java_tasks)]

    yield ["cmake", "--build", kernel, "--parallel", str(jobs), "--target",
           "rgn.navigation-session-contracts"]
    yield from binding_ctests(kernel, "rgn.navigation-session-authority",
                              "rgn.navigation-session-stop-connector")
    yield from binding_ctests(jni, "rgn.java-jni-exports")

    yield ["cmake", "-S", ROOT / "modules/rgn-c-bindings", "-B", bridge, "-G", "Ninja",
           "-DCMAKE_BUILD_TYPE=Debug", "-DBUILD_TESTING=ON", "-DCMAKE_INSTALL_LIBDIR=lib",
           f"-DRGNKernel_DIR={kernel}"]
    yield ["cmake", "--build", bridge, "--parallel", str(jobs), "--target", "rgn_c_bindings"]
    yield from binding_ctests(bridge, "rgn.c-bindings-exports")
    yield ["cmake", "--install", bridge, "--prefix", package]

    rust_scopes = {
        "execution": ("engagement", "settlement", "layout"),
        "session": ("repair", "ownership", "cancel_planning", "host_model_engagement",
                    "stopped_departure", "path_copy", "path_copy_work", "mixed", "layout"),
    }
    for family, scopes in rust_scopes.items():
        tree = probe / f"{family}-external"
        yield ["cmake", "-S", ROOT / "platform-test/bindings-generation" / family,
               "-B", tree, "-G", "Ninja", "-DBUILD_TESTING=ON",
               f"-DRGNCBindings_DIR={package / 'lib/cmake/RGNCBindings'}"]
        yield ["cmake", "--build", tree, "--parallel", str(jobs), "--target", f"rgn_{family}_rust"]
        yield from binding_ctests(tree, *(f"rgn.{family}-rust-{scope}" for scope in scopes))


def binding_ctests(tree, *tests):
    for name in tests:
        yield ["ctest", "--test-dir", tree, "--output-on-failure", "--no-tests=error",
               "-R", f"^{re.escape(name)}$"]


CHECKS = {"retired-implementation": retirement, "approved-foundation-entrypoints": entrypoints,
          "preserved-reference-inputs": preserved, "active-document-links": documents,
          "proposal-grounding-and-flamegraph": grounding}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scope", required=True,
                        choices=("refoundation", "foundation", "profiling-bootstrap", "bindings"))
    parser.add_argument("--python-test", action="append", default=[])
    parser.add_argument("--jobs", type=int, help="parallel build jobs for the bindings scope")
    parser.add_argument("--offline", action="store_true", help="use Gradle's local cache for bindings")
    parser.add_argument("--plan", action="store_true")
    args = parser.parse_args()
    if args.scope == "bindings":
        if args.python_test or (args.jobs is not None and args.jobs < 1):
            parser.error("The bindings scope takes positive --jobs and no --python-test")
        if sys.platform not in ("win32", "linux"):
            parser.error("The bindings scope requires Windows or Linux")
        commands = [[str(arg) for arg in command]
                    for command in binding_commands(args.jobs or 2, args.offline)]
        if args.plan:
            print(json.dumps(commands, indent=2))
            return 0
        for command in commands:
            # Flush each command before launch so failures show the exact stage.
            print(json.dumps(command), flush=True)
            result = subprocess.run(command, cwd=ROOT, check=False)
            if result.returncode:
                return result.returncode
        print("PASS installed binding contracts on " + sys.platform)
        return 0
    if args.jobs is not None or args.offline:
        parser.error("--jobs and --offline apply to the bindings scope")
    if args.scope == "profiling-bootstrap":
        if args.python_test != ["test_analysis_bootstrap.py"]:
            parser.error("Select exactly --python-test test_analysis_bootstrap.py")
        command = [sys.executable, str(ROOT / "tools/profiling/test_analysis_bootstrap.py")]
        if args.plan:
            print(json.dumps(command))
            return 0
        if sys.platform != "linux":
            parser.error("Profiling bootstrap contracts require Linux/WSL; a skip is not a pass")
        return subprocess.run(command, cwd=ROOT, check=False).returncode
    if args.python_test:
        parser.error("The refoundation scope runs five structural checks, no Python suite")
    if args.plan:
        print(json.dumps(list(CHECKS)))
        return 0
    for name, check in CHECKS.items():
        check()
        print(f"PASS {name}")
    print("5/5 source foundation checks; no compiled navigation, Studio or performance qualification.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
