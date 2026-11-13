# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Opt-in callback generation/consumer using the same checked publisher and built support."""
import argparse
import os
from pathlib import Path
import platform
import run as common


def drift(swig):
    directory = common.owned(common.PRODUCT / "callback-drift")
    include = directory / "include"
    include.mkdir(parents=True, exist_ok=True)
    header = include / "callback_probe.h"
    baseline = (common.SOURCE / "cpp/callback_probe.h").read_text(encoding="utf-8")
    output = directory / "generated"
    for field in ("verificationTag", "replacementTag"):
        header.write_text(baseline.replace("struct QueryLimits {", "struct QueryLimits {\nstd::uint64_t " + field + ";", 1), encoding="utf-8")
        common.generate(swig, output, alias=None, include=include, family="callback")
        if field not in (output / "QueryLimits.java").read_text(encoding="utf-8"):
            raise RuntimeError("Added C++ field was not generated")
    if "verificationTag" in (output / "QueryLimits.java").read_text(encoding="utf-8"):
        raise RuntimeError("Retired C++ field survived regeneration")
    header.write_text(baseline.replace("struct QueryLimits {", "struct QueryLimits {\nvoid* unsupportedBorrow;", 1), encoding="utf-8")
    try:
        common.generate(swig, output, alias=None, include=include, family="callback")
    except RuntimeError as error:
        if "Unsupported value type" not in str(error):
            raise
    else:
        raise RuntimeError("Unknown borrowed pointer was silently accepted")
    print("Callback generation: added/retired fields and unsupported borrow passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--swig", type=Path)
    parser.add_argument("--java-home", type=Path, default=os.environ.get("JAVA_HOME"))
    args = parser.parse_args()
    if platform.system() not in ("Windows", "Linux") or not args.java_home:
        parser.error("Windows/Linux and JAVA_HOME required")
    generated = common.PRODUCT / "generated-callbacks"
    if args.swig:
        common.generate(args.swig.resolve(), generated, alias=None, family="callback")
        common.generate(args.swig.resolve(), common.PRODUCT / "generated")
        drift(args.swig.resolve())
    common.verify(generated, family="callback")
    common.verify(common.PRODUCT / "generated")
    system = platform.system()
    binding = common.ROOT / "build/gradle/products/rgn-java-bindings"
    native = binding / "native" / system
    settings = common.cache(native / "CMakeCache.txt")
    classes = common.PRODUCT / "callback-classes" / system
    headers = common.PRODUCT / "callback-headers" / system
    stage = common.owned(common.PRODUCT / "callback-header-stage" / system)
    for path in (classes, headers, stage):
        path.mkdir(parents=True, exist_ok=True)
    if any(stage.iterdir()):
        raise RuntimeError("Unfinished callback header stage; inspect before retry")
    java = args.java_home.resolve() / "bin"
    executable = lambda name: java / (name + (".exe" if os.name == "nt" else ""))
    main_classes = binding / "classes/java/main" / system
    sources = sorted(generated.glob("*.java")) + [common.SOURCE / "java/rgn/generated/probe/Unsigned64.java",
                                                  common.SOURCE / "java/rgn/generated/probe/CallbackContract.java"]
    try:
        common.run([executable("javac"), "-cp", main_classes, "-h", stage, "-d", classes, *sources])
        common.sync_headers(stage, headers)
    finally:
        for path in stage.iterdir():
            if path.is_file() and not path.is_symlink():
                path.unlink()
        stage.rmdir()
    objects = list((native / "CMakeFiles/rgn_java_jni.dir/src/main/cpp/jni/support").glob("query_values.cpp.*"))
    objects = [p for p in objects if p.suffix in (".obj", ".o")]
    if len(objects) != 1:
        raise RuntimeError("Build the actual query entrypoint object before this consumer")
    binary = common.PRODUCT / "native" / system
    common.run([settings["CMAKE_COMMAND"], "-S", common.SOURCE, "-B", binary,
                "-DRGN_CALLBACK_GENERATED=" + str(generated),
                "-DRGN_CALLBACK_HEADERS=" + str(headers),
                "-DRGN_QUERY_OBJECT=" + str(objects[0])])
    common.run([settings["CMAKE_COMMAND"], "--build", binary, "--target", "rgn_generated_probe", "--parallel", "2"])
    library = binary / ("rgn_generated_probe.dll" if os.name == "nt" else "librgn_generated_probe.so")
    for category in ("generation", "values", "scopes", "resources", "consumers"):
        common.run([executable("java"), "--enable-native-access=ALL-UNNAMED", "-Xcheck:jni", "-cp",
                    os.pathsep.join(map(str, (classes, main_classes))), "rgn.generated.probe.CallbackContract", library, category])


if __name__ == "__main__":
    main()
