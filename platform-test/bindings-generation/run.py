# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Opt-in SWIG consumer. No source downloads, SDK copies or production factory changes."""
import argparse
from functools import lru_cache
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
SOURCE = Path(__file__).resolve().parent
PRODUCT = ROOT / "build/gradle/products/bindings-generation"
GENERATOR_VERSION = "4.5.1"
JAVA_STYLE = "{Language: Java, BasedOnStyle: LLVM, IndentWidth: 4, ColumnLimit: 100, SortIncludes: Never, ReflowComments: Never, BreakStringLiterals: false}"
CATEGORIES = ("generation", "mappings", "ownership", "resources", "consumers")


def run(command, **kwargs):
    subprocess.run(list(map(str, command)), cwd=ROOT, check=True, timeout=180, **kwargs)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def owned(path):
    path = path.resolve()
    if not path.is_relative_to(PRODUCT.resolve()):
        raise RuntimeError(f"Output outside the owned probe tree: {path}")
    return path


def inputs(family="budget"):
    if family not in ("budget", "callback", "profile", "execution"):
        raise ValueError("Unknown generation family")
    paths = [Path(__file__), SOURCE / "budget.i", SOURCE / "policies/java_owner.i",
             ROOT / "modules/rgn-kernel/include/rgn/support/work_budget.h"]
    if family == "callback":
        paths += [SOURCE / name for name in ("callbacks.i", "callback_codegen.py", "values.py",
                  "cpp/callback_probe.h", "cpp/value_policy.h")]
        paths += [ROOT / "modules/rgn-kernel/include/rgn" / name for name in
                  ("motion/avoidance.h", "movement/movement.h", "world/geometry.h", "support/source_revision.h")]
        paths += [ROOT / ".clang-format", ROOT / ".clang-format-version"]
    if family == "profile":
        paths += [SOURCE / name for name in ("profiles.i", "profile_codegen.py", "values.py",
                  "cpp/profile_probe.h", "cpp/profile_binding.h", "cpp/value_policy.h")]
        paths += [ROOT / "modules/rgn-kernel/include/rgn" / name for name in
                  ("navigation/profile.h", "navigation/configuration.h", "navigation/domain.h",
                   "planning/search.h", "movement/movement_catalogue.h")]
        paths += [ROOT / ".clang-format", ROOT / ".clang-format-version"]
    if family == "execution":
        paths += [SOURCE / name for name in ("execution.i", "execution_codegen.py", "values.py", "cpp/execution_probe.h", "cpp/value_policy.h")]
        paths += [ROOT / "modules/rgn-kernel/include/rgn" / name for name in
                  ("navigation/execution.h", "movement/movement.h")]
        paths += [ROOT / ".clang-format", ROOT / ".clang-format-version"]
    return {p.relative_to(ROOT).as_posix(): digest(p) for p in paths}


@lru_cache(maxsize=1)
def clang_root():
    if os.name == "nt":
        return subprocess.check_output(["wsl.exe", "--exec", "wslpath", "-a", str(ROOT)],
                                       text=True, timeout=15).strip()
    return str(ROOT)


def owner_surface(include=None):
    """Fail closed on forms this experimental policy does not implement, using Clang's AST."""
    prefix = clang_root()
    command = ["clang++-22", "-std=c++20", "-fsyntax-only"]
    if include:
        command += ["-I" + prefix + "/" + include.relative_to(ROOT).as_posix()]
    command += ["-I" + prefix + "/modules/rgn-kernel/include", "-Xclang", "-ast-dump=json",
                "-Xclang", "-ast-dump-filter=rgn::WorkBudget", "-x", "c++", "-"]
    if os.name == "nt":
        command = ["wsl.exe", "--exec", *command]
    result = subprocess.run(command, input="#include <rgn/support/work_budget.h>\n",
                            text=True, capture_output=True, timeout=30)
    if result.returncode:
        raise RuntimeError(result.stderr[-2000:])
    if len(result.stdout.encode()) > 8 << 20:
        raise RuntimeError("AST exceeds 8 MiB")
    node = json.loads(result.stdout)
    methods = set()
    access = "private"
    for declaration in node["inner"]:
        kind = declaration["kind"]
        if kind == "AccessSpecDecl":
            access = declaration["access"]
        elif access == "public" and not declaration.get("isImplicit") and not declaration.get("explicitlyDeleted"):
            parameters = [p["type"]["qualType"] for p in declaration.get("inner", [])
                          if p["kind"] == "ParmVarDecl"]
            supported = not declaration.get("virtual") and declaration.get("storageClass") != "static"
            if kind == "CXXConstructorDecl":
                supported &= parameters == ["std::uint64_t"]
            elif kind == "CXXMethodDecl":
                supported &= declaration["type"]["qualType"].split("(", 1)[0].strip() in ("bool", "std::uint64_t")
                supported &= all(p == "std::uint64_t" for p in parameters)
                methods.add(declaration["name"])
            else:
                supported = False
            if not supported:
                raise RuntimeError("Unsupported owner policy shape: " + declaration.get("name", kind))
    return methods


def formatted(data, cpp=False):
    command = ["clang-format-22", "--assume-filename=" + (clang_root() + "/platform-test/bindings-generation/cpp/generated.h" if cpp else "Binding.java"),
               "--style=file" if cpp else "--style=" + JAVA_STYLE]
    if os.name == "nt":
        command = ["wsl.exe", "--exec", *command]
    result = subprocess.run(command, input=data, capture_output=True, check=True, timeout=30).stdout
    if b"".join(data.split()) != b"".join(result.split()):
        raise RuntimeError("Formatter changed tokens")
    again = subprocess.run(command, input=result, capture_output=True, check=True, timeout=30).stdout
    if result != again:
        raise RuntimeError("Formatting is not idempotent")
    return result


def format_java(data):
    result = formatted(data)
    body = re.sub(r"(?m)^\s*(?:package|import)\s+[^;]+;", "", result.decode("utf-8"))
    body = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"', "", body, flags=re.S)
    if re.search(r"\b(?:java|rgn)\.[a-z]\w*\.", body):
        raise RuntimeError("Qualified Java type outside imports")
    return result


def generate(swig, output, interface=None, alias="WorkBudget", include=None, family="budget"):
    methods = owner_surface(include) if family == "budget" else None
    output = owned(output)
    output.mkdir(parents=True, exist_ok=True)
    stage = owned(output / "stage")
    stage.mkdir(exist_ok=True)
    if any(stage.iterdir()):
        raise RuntimeError("Unfinished staging output: inspect before retry")
    try:
        version = subprocess.check_output([str(swig), "-version"], text=True, timeout=15)
        if f"SWIG Version {GENERATOR_VERSION}" not in version:
            raise RuntimeError("Wrong generator version")
        command = [swig, "-c++", "-java", "-Werror", "-package", "rgn.generated.probe"]
        if include:
            command += ["-I" + str(include)]
        if family == "execution":
            import execution_codegen
            allowed = execution_codegen.emit(stage, include) | {"execution_wrap.cpp", "ExecutionJni.java", "ExecutionBindings.java", "ExecutionAssembly.java"}
            wrapper, selected = "execution_wrap.cpp", SOURCE / "execution.i"
        elif family == "profile":
            import profile_codegen
            allowed = profile_codegen.emit(stage) | {"profile_wrap.cpp", "ProfilesJni.java", "ProfileBindings.java",
                                                     "ProfileBuilder.java", "ProfileRouting.java", "ProfileAssembly.java", "ProfileResult.java"}
            wrapper, selected = "profile_wrap.cpp", SOURCE / "profiles.i"
        elif family == "callback":
            import callback_codegen
            allowed = callback_codegen.emit(stage, include) | {"callback_wrap.cpp", "CallbacksJni.java", "CallbackBindings.java", "CallbackOwner.java"}
            wrapper, selected = "callback_wrap.cpp", SOURCE / "callbacks.i"
        else:
            allowed = {"budget_wrap.cpp", "BudgetBindings.java", "BudgetJni.java"}
            wrapper, selected = "budget_wrap.cpp", interface or SOURCE / "budget.i"
        command += ["-I" + str(ROOT / "modules/rgn-kernel/include"), "-I" + str(SOURCE),
                    "-I" + str(SOURCE / "cpp"), "-I" + str(stage),
                    "-outdir", stage, "-o", stage / wrapper, selected]
        if alias:
            if not re.fullmatch(r"[A-Z][A-Za-z0-9]*", alias):
                raise ValueError("Invalid generated class name")
            allowed.add(alias + ".java")
        previous = output / "manifest.json"
        run(command)
        files = list(stage.iterdir())
        if {p.name for p in files} != allowed:
            raise RuntimeError("Unsupported generated surface: " + str(sorted(p.name for p in files)))
        if any(not p.is_file() or p.is_symlink() or p.stat().st_size > 4 << 20 for p in files):
            raise RuntimeError("Invalid/oversized generated file")
        if sum(p.stat().st_size for p in files) > 16 << 20:
            raise RuntimeError("Generated output exceeds 16 MiB")
        for path in files:
            # A single formatting boundary avoids twice formatting AST-produced
            # Java. O(B) guard comparisons/O(largest file) temporary bytes for B
            # output bytes; formatter/process costs excluded, no speed claim.
            if path.suffix == ".java":
                path.write_bytes(format_java(path.read_bytes()))
            elif family != "budget" and path.suffix == ".h":
                path.write_bytes(formatted(path.read_bytes(), cpp=True))
        if alias:
            surface = (stage / (alias + ".java")).read_text(encoding="utf-8")
            exposed = set(re.findall(r"public\s+(?:boolean|BigInteger)\s+(\w+)\s*\(", surface))
            if exposed != methods:
                raise RuntimeError("Generated methods differ from the actual C++ public surface")
        old = json.loads(previous.read_text(encoding="utf-8"))["outputs"] if previous.exists() else {}
        for name, expected in old.items():
            if Path(name).name != name:
                raise RuntimeError("Invalid previous output name")
            path = owned(output / name)
            if path.exists() and digest(path) != expected:
                raise RuntimeError("Generated file was edited: " + name)
        for name in allowed:
            if (output / name).exists() and name not in old:
                raise RuntimeError("Refusing to replace an unowned file: " + name)
        source_inputs = inputs(family)
        if interface:
            source_inputs[interface.relative_to(ROOT).as_posix()] = digest(interface)
        if family == "callback" and include:
            header = include / "callback_probe.h"
            source_inputs[header.relative_to(ROOT).as_posix()] = digest(header)
        manifest = dict(generator=GENERATOR_VERSION, generator_sha256=digest(swig), inputs=source_inputs,
                        outputs={p.name: digest(p) for p in files})
        # F files/B bytes: O(B) comparisons and O(F) metadata plus O(largest
        # file) temporary bytes. Preserve timestamps of byte-identical outputs
        # to avoid recompiling unchanged glue. Compiler/VM/formatter costs excluded.
        for path in files:
            destination = output / path.name
            if destination.exists() and destination.read_bytes() == path.read_bytes():
                path.unlink()
            else:
                path.replace(destination)
        for name in set(old) - allowed:
            path = owned(output / name)
            if path.exists():
                path.unlink()
        encoded = json.dumps(manifest, indent=2) + "\n"
        if not previous.exists() or previous.read_text(encoding="utf-8") != encoded:
            previous.write_text(encoded, encoding="utf-8")
    finally:
        # Only files created by this invocation in its dedicated stage; never
        # recursively delete a user tree or a previous published output.
        for path in stage.iterdir():
            if path.is_file() and not path.is_symlink():
                path.unlink()
        stage.rmdir()


def verify(output, family="budget"):
    manifest = json.loads((output / "manifest.json").read_text(encoding="utf-8"))
    if manifest["generator"] != GENERATOR_VERSION or manifest["inputs"] != inputs(family):
        raise RuntimeError("Generated source is stale; regenerate explicitly")
    for name, expected in manifest["outputs"].items():
        if Path(name).name != name or digest(owned(output / name)) != expected:
            raise RuntimeError("Generated output drift: " + name)


def drift(swig):
    directory = owned(PRODUCT / "drift")
    directory.mkdir(parents=True, exist_ok=True)
    interface = directory / "variant.i"
    baseline = (SOURCE / "budget.i").read_text(encoding="utf-8")
    for alias in ("BudgetBefore", "BudgetAfter"):
        interface.write_text(baseline.replace("RGN_UNIQUE_OWNER", f"%rename({alias}) rgn::WorkBudget;\nRGN_UNIQUE_OWNER", 1), encoding="utf-8")
        generate(swig, directory / "generated", interface, alias)
    generated = directory / "generated"
    before = {p.name: p.stat().st_mtime_ns for p in generated.glob("*.java")}
    generate(swig, generated, interface, "BudgetAfter")
    if before != {p.name: p.stat().st_mtime_ns for p in generated.glob("*.java")}:
        raise RuntimeError("Unchanged output timestamps were rewritten")
    if (generated / "BudgetBefore.java").exists() or not (generated / "BudgetAfter.java").exists():
        raise RuntimeError("Retired class was not removed")
    marker = generated / "user-sentinel.txt"
    marker.write_text("not owned by the generator\n", encoding="utf-8")
    interface.write_text(baseline.replace("%include <rgn/support/work_budget.h>", ""), encoding="utf-8")
    generate(swig, generated, interface, None)
    if (generated / "BudgetAfter.java").exists() or marker.read_text(encoding="utf-8") != "not owned by the generator\n":
        raise RuntimeError("Retirement damaged an unowned file")
    include = directory / "unsupported"
    header = include / "rgn/support/work_budget.h"
    header.parent.mkdir(parents=True, exist_ok=True)
    original = (ROOT / "modules/rgn-kernel/include/rgn/support/work_budget.h").read_text(encoding="utf-8")
    header.write_text(original.replace("private:", "void* unsupportedForProbe();\nprivate:", 1), encoding="utf-8")
    try:
        owner_surface(include)
    except RuntimeError as failure:
        if "unsupportedForProbe" not in str(failure):
            raise
    else:
        raise RuntimeError("An unsupported pointer API was silently accepted")
    print("Generation: drift/retirement/timestamps/unsupported shape passed; no mirrored signatures")


def cache(path):
    return {line.split(":", 1)[0]: line.split("=", 1)[1]
            for line in path.read_text(encoding="utf-8").splitlines()
            if line and not line.startswith(("//", "#")) and ":" in line and "=" in line}


def consume_values(java_home, generated, stem, contract, categories, definitions):
    """Compile one generated owner family against the existing probe, then run its exact scope."""
    system = platform.system()
    binding = ROOT / "build/gradle/products/rgn-java-bindings"
    settings = cache(binding / "native" / system / "CMakeCache.txt")
    java = java_home.resolve() / "bin"
    executable = lambda name: java / (name + (".exe" if os.name == "nt" else ""))
    main_classes = binding / "classes/java/main" / system
    # Additive Java support only; no native declaration/header/product regeneration.
    run([executable("javac"), "-d", main_classes, ROOT / "modules/rgn-java-bindings/src/main/java/rgn/internal/jni/support/NativeOwner.java"])
    classes = PRODUCT / (stem + "-classes") / system
    headers = PRODUCT / (stem + "-headers") / system
    stage = owned(PRODUCT / (stem + "-header-stage") / system)
    for path in (classes, headers, stage):
        path.mkdir(parents=True, exist_ok=True)
    if any(stage.iterdir()):
        raise RuntimeError("Unfinished owner header stage")
    sources = sorted(generated.glob("*.java")) + [SOURCE / "java/rgn/generated/probe/Unsigned64.java", SOURCE / ("java/rgn/generated/probe/" + contract + ".java")]
    try:
        run([executable("javac"), "-cp", main_classes, "-h", stage, "-d", classes, *sources])
        sync_headers(stage, headers)
    finally:
        for path in stage.iterdir():
            if path.is_file() and not path.is_symlink(): path.unlink()
        stage.rmdir()
    binary = PRODUCT / "native" / system
    run([settings["CMAKE_COMMAND"], "-S", SOURCE, "-B", binary,
         "-DRGN_" + stem.upper() + "_GENERATED=" + str(generated),
         "-DRGN_" + stem.upper() + "_HEADERS=" + str(headers), *definitions])
    run([settings["CMAKE_COMMAND"], "--build", binary, "--target", "rgn_generated_probe", "--parallel", "2"])
    library = binary / ("rgn_generated_probe.dll" if os.name == "nt" else "librgn_generated_probe.so")
    for category in categories:
        run([executable("java"), "--enable-native-access=ALL-UNNAMED", "-Xcheck:jni", "-cp", os.pathsep.join(map(str, (classes, main_classes))), "rgn.generated.probe." + contract, library, category])


def sync_headers(stage, destination):
    """Publish the compiler's complete header inventory without timestamp-only rebuilds."""
    destination = owned(destination)
    previous = destination / "manifest.json"
    files = list(stage.iterdir())
    if len(files) > 32 or any(not p.is_file() or p.is_symlink() or
                             not re.fullmatch(r"[A-Za-z0-9_]+\.h", p.name) or
                             p.stat().st_size > 4 << 20 for p in files):
        raise RuntimeError("Invalid generated header inventory")
    if sum(p.stat().st_size for p in files) > 16 << 20:
        raise RuntimeError("Header inventory exceeds 16 MiB")
    old = json.loads(previous.read_text(encoding="utf-8")) if previous.exists() else {}
    for name, expected in old.items():
        if Path(name).name != name:
            raise RuntimeError("Invalid previous header name")
        path = owned(destination / name)
        if path.exists() and digest(path) != expected:
            raise RuntimeError("Generated header was edited: " + name)
    current = {p.name: digest(p) for p in files}
    # H headers/B bytes: O(B) byte comparisons, O(H) digests plus O(largest
    # header) temporary bytes. Source compilation/VM costs excluded. Preserve
    # stable headers and remove only retired files owned by the prior inventory.
    for path in files:
        target = destination / path.name
        if target.exists() and path.name not in old:
            raise RuntimeError("Refusing to replace an unowned header")
        if not target.exists() or path.read_bytes() != target.read_bytes():
            path.replace(target)
    for name in set(old)-set(current):
        path = owned(destination / name)
        if path.exists():
            path.unlink()
    encoded = json.dumps(current, indent=2)+"\n"
    if not previous.exists() or previous.read_text(encoding="utf-8") != encoded:
        previous.write_text(encoded, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--swig", type=Path, help="explicit pinned development tool; enables generation/drift checks")
    parser.add_argument("--java-home", type=Path, default=os.environ.get("JAVA_HOME"))
    args = parser.parse_args()
    system = platform.system()
    if system not in ("Windows", "Linux") or not args.java_home:
        parser.error("Windows/Linux and explicit JAVA_HOME are required")
    PRODUCT.mkdir(parents=True, exist_ok=True)
    generated = PRODUCT / "generated"
    if args.swig:
        generate(args.swig.resolve(), generated)
        drift(args.swig.resolve())
    verify(generated)
    binding = ROOT / "build/gradle/products/rgn-java-bindings"
    binary = PRODUCT / "native" / system
    classes = PRODUCT / "classes" / system
    headers = PRODUCT / "headers" / system
    for path in (classes, headers):
        path.mkdir(parents=True, exist_ok=True)
    native = binding / "native" / system
    support = native / "librgn_java_support.a"
    if not support.is_file():
        raise RuntimeError("Build the actual rgn_java product/support before this opt-in consumer")
    settings = cache(native / "CMakeCache.txt")
    java = args.java_home.resolve() / "bin"
    executable = lambda name: java / (name + (".exe" if os.name == "nt" else ""))
    main_classes = binding / "classes/java/main" / system
    sources = sorted(generated.glob("*.java")) + [SOURCE / "java/rgn/generated/probe/Contract.java",
                                                SOURCE / "java/rgn/generated/probe/Unsigned64.java"]
    temporary_headers = owned(PRODUCT / "header-stage" / system)
    temporary_headers.mkdir(parents=True, exist_ok=True)
    if any(temporary_headers.iterdir()):
        raise RuntimeError("Unfinished header stage: inspect before retry")
    try:
        run([executable("javac"), "-cp", main_classes, "-h", temporary_headers, "-d", classes, *sources])
        sync_headers(temporary_headers, headers)
    finally:
        for path in temporary_headers.iterdir():
            if path.is_file() and not path.is_symlink():
                path.unlink()
        temporary_headers.rmdir()
    cmake = settings["CMAKE_COMMAND"]
    run([cmake, "-S", SOURCE, "-B", binary, "-G", settings["CMAKE_GENERATOR"],
         "-DRGNKernel_DIR=" + settings["RGNKernel_DIR"],
         "-DRGN_GENERATED=" + str(generated), "-DRGN_JAVA_HOME=" + str(args.java_home.resolve()),
         "-DRGN_GENERATED_HEADERS=" + str(headers),
         "-DRGN_JNI_SUPPORT=" + str(support),
         "-DRGN_BINDING_CPP=" + str(ROOT / "modules/rgn-java-bindings/src/main/cpp"),
         "-DCMAKE_CXX_COMPILER=" + settings["CMAKE_CXX_COMPILER"],
         "-DCMAKE_MAKE_PROGRAM=" + settings["CMAKE_MAKE_PROGRAM"],
         "-DCMAKE_BUILD_TYPE=Debug", "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON"])
    run([cmake, "--build", binary, "--target", "rgn_generated_probe", "--parallel", "2"])
    library = binary / ("rgn_generated_probe.dll" if os.name == "nt" else "librgn_generated_probe.so")
    classpath = os.pathsep.join(map(str, (classes, main_classes)))
    for category in CATEGORIES:
        run([executable("java"), "--enable-native-access=ALL-UNNAMED", "-Xcheck:jni", "-cp", classpath,
             "rgn.generated.probe.Contract", library, category])


if __name__ == "__main__":
    main()
