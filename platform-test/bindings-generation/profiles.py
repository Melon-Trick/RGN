# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Opt-in profile views over the actual native builder; reuses every existing product tree."""
import argparse
import os
from pathlib import Path
import platform
import run as common


def drift():
    import profile_codegen
    directory = common.owned(common.PRODUCT / "profile-drift")
    include = directory / "include"
    header = include / "rgn/navigation/profile.h"
    header.parent.mkdir(parents=True, exist_ok=True)
    baseline = (common.ROOT / "modules/rgn-kernel/include/rgn/navigation/profile.h").read_text(encoding="utf-8")
    cases = (
        (baseline.replace("class Routing {", "void unsupportedForProbe();\nclass Routing {", 1),
         "Unclassified public profile builder operation"),
        (baseline.replace("NavigationProfileBuilder& owner_;", "NavigationProfileBuilder& owner_;\nstd::size_t viewState_;", 1),
         "Routing now carries state beyond its parent"),
    )
    for changed, expected in cases:
        if changed == baseline:
            raise RuntimeError("Profile drift injection no longer matches the actual header")
        header.write_text(changed, encoding="utf-8")
        try:
            profile_codegen.emit(directory, include)
        except RuntimeError as error:
            if expected not in str(error):
                raise
        else:
            raise RuntimeError("Unclassified profile drift was silently exported")
    print("Profile generation: unknown operation and stateful borrowed proxy refused")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--swig", type=Path)
    parser.add_argument("--java-home", type=Path, default=os.environ.get("JAVA_HOME"))
    args = parser.parse_args()
    if platform.system() not in ("Windows", "Linux") or not args.java_home:
        parser.error("Windows/Linux and JAVA_HOME required")
    generated = common.PRODUCT / "generated-profiles"
    if args.swig:
        for family, directory in (("profile", "generated-profiles"), ("callback", "generated-callbacks"), ("budget", "generated")):
            common.generate(args.swig.resolve(), common.PRODUCT / directory, alias="WorkBudget" if family == "budget" else None, family=family)
        drift()
    common.verify(generated, family="profile")
    common.verify(common.PRODUCT / "generated-callbacks", family="callback")
    common.verify(common.PRODUCT / "generated")
    system = platform.system()
    binding = common.ROOT / "build/gradle/products/rgn-java-bindings"
    native = binding / "native" / system
    settings = common.cache(native / "CMakeCache.txt")
    java = args.java_home.resolve() / "bin"
    executable = lambda name: java / (name + (".exe" if os.name == "nt" else ""))
    main_classes = binding / "classes/java/main" / system
    # This additive technical Java helper has no native declarations: no javac-h
    # regeneration or product relink is needed for unchanged JNI entrypoints.
    common.run([executable("javac"), "-d", main_classes, common.ROOT / "modules/rgn-java-bindings/src/main/java/rgn/internal/jni/support/NativeOwner.java"])
    classes = common.PRODUCT / "profile-classes" / system
    headers = common.PRODUCT / "profile-headers" / system
    stage = common.owned(common.PRODUCT / "profile-header-stage" / system)
    for path in (classes, headers, stage):
        path.mkdir(parents=True, exist_ok=True)
    if any(stage.iterdir()):
        raise RuntimeError("Unfinished profile header stage")
    sources = sorted(generated.glob("*.java")) + [common.SOURCE / "java/rgn/generated/probe/Unsigned64.java",
                                                 common.SOURCE / "java/rgn/generated/probe/ProfileContract.java"]
    try:
        common.run([executable("javac"), "-cp", main_classes, "-h", stage, "-d", classes, *sources])
        common.sync_headers(stage, headers)
    finally:
        for path in stage.iterdir():
            if path.is_file() and not path.is_symlink(): path.unlink()
        stage.rmdir()
    objects = list((native / "CMakeFiles/rgn_java_jni.dir/src/main/cpp/jni/support").glob("text.cpp.*"))
    objects = [p for p in objects if p.suffix in (".o", ".obj")]
    if len(objects) != 1:
        raise RuntimeError("Build the actual text support object before this consumer")
    binary = common.PRODUCT / "native" / system
    common.run([settings["CMAKE_COMMAND"], "-S", common.SOURCE, "-B", binary,
                "-DRGN_PROFILE_GENERATED=" + str(generated), "-DRGN_PROFILE_HEADERS=" + str(headers),
                "-DRGN_TEXT_OBJECT=" + str(objects[0])])
    common.run([settings["CMAKE_COMMAND"], "--build", binary, "--target", "rgn_generated_probe", "--parallel", "2"])
    library = binary / ("rgn_generated_probe.dll" if os.name == "nt" else "librgn_generated_probe.so")
    for category in ("generation", "composition", "ownership", "resources", "consumers"):
        common.run([executable("java"), "--enable-native-access=ALL-UNNAMED", "-Xcheck:jni", "-cp",
                    os.pathsep.join(map(str, (classes, main_classes))), "rgn.generated.probe.ProfileContract", library, category])


if __name__ == "__main__":
    main()
