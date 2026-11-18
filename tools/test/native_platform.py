"""Qualify the installed C++, C and JNI products on the process architecture."""

import argparse
import os
from pathlib import Path
import platform
import re
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[2]
SYSTEMS = {"win32": "Windows", "linux": "Linux", "darwin": "Darwin"}
ARCHITECTURES = {"amd64": "x64", "x86_64": "x64", "x64": "x64",
                 "arm64": "arm64", "aarch64": "arm64"}


def run(*command, env=None):
    subprocess.run(command, cwd=ROOT, env=env, check=True)


def cached_path(tree, key):
    text = (tree / "CMakeCache.txt").read_text(encoding="utf-8")
    entry = re.search(rf"^{key}:[^=]+=(.+)$", text, re.MULTILINE)
    if not entry:
        raise RuntimeError(f"Missing {key} in {tree}")
    return Path(entry[1]).resolve(strict=True)


def qualify(system, arch, jobs, configuration, offline):
    executable = "java.exe" if system == "Windows" else "java"
    java = Path(os.environ["JAVA_HOME"]) / "bin" / executable
    settings = subprocess.run([java, "-XshowSettings:properties", "-version"], check=True,
                              capture_output=True, text=True).stderr
    machine = re.search(r"^\s*os\.arch\s*=\s*(\S+)\s*$", settings, re.MULTILINE)
    if not machine or ARCHITECTURES.get(machine[1].lower()) != arch:
        raise RuntimeError(f"JDK and native test process must both be {arch}")

    variant = system if arch == "x64" else f"{system}-{arch}"
    products = ROOT / "build/gradle/products"
    kernel = products / "rgn-kernel/native" / variant
    jni = products / "rgn-java-bindings/native" / variant
    workspace = ROOT / "build/gradle/validation/platforms" / f"{system.lower()}-{arch}"
    sdk = workspace / "sdk"
    bridge = workspace / "c-bindings"
    bridge_install = workspace / "c-package"
    wrapper = ROOT / ("gradlew.bat" if system == "Windows" else "gradlew")
    project_cache = ROOT / "build/gradle/root/cache" / variant
    gradle = [wrapper, "--console=plain", "--project-cache-dir", project_cache, f"-Prgn.jobs={jobs}",
              f"-Prgn.configuration={configuration}"]
    if offline:
        gradle.append("--offline")
    run(*gradle, ":rgn-java-bindings:testBindingPlatform")

    cxx = cached_path(kernel, "CMAKE_CXX_COMPILER")
    ninja = cached_path(kernel, "CMAKE_MAKE_PROGRAM")
    native_env = {**os.environ, "PATH": os.pathsep.join((str(cxx.parent), os.environ["PATH"]))}
    definitions = [f"-DCMAKE_BUILD_TYPE={configuration}", f"-DCMAKE_MAKE_PROGRAM={ninja}",
                   "-DBUILD_TESTING=ON"]
    if system == "Darwin":
        definitions.append(f"-DCMAKE_OSX_ARCHITECTURES={'x86_64' if arch == 'x64' else arch}")
    cpp = [f"-DCMAKE_CXX_COMPILER={cxx}"]

    def configure(source, tree, *settings):
        run("cmake", "-S", ROOT / source, "-B", tree, "-G", "Ninja", *definitions, *settings,
            env=native_env)

    def build(tree):
        run("cmake", "--build", tree, "--config", configuration, "--parallel", str(jobs),
            env=native_env)

    def install(tree, prefix):
        run("cmake", "--install", tree, "--config", configuration, "--prefix", prefix,
            env=native_env)

    def test(tree, name):
        run("ctest", "--test-dir", tree, "-C", configuration, "-R", f"^{re.escape(name)}$",
            "--no-tests=error", "--output-on-failure", env=native_env)

    test(jni, "rgn.java-jni-exports")
    install(kernel, sdk)
    cpp_consumer = workspace / "cpp-consumer"
    configure("modules/rgn-kernel/tests/package", cpp_consumer, f"-DCMAKE_PREFIX_PATH={sdk}", *cpp)
    build(cpp_consumer)
    test(cpp_consumer, "rgn.kernel-installed-consumer")

    configure("modules/rgn-c-bindings", bridge, f"-DCMAKE_PREFIX_PATH={sdk}", *cpp,
              f"-DPython3_EXECUTABLE={sys.executable}")
    build(bridge)
    test(bridge, "rgn.c-bindings-exports")
    install(bridge, bridge_install)
    c_consumer = workspace / "c-consumer"
    configure("modules/rgn-c-bindings/tests/package", c_consumer,
              f"-DCMAKE_PREFIX_PATH={bridge_install}")
    build(c_consumer)
    test(c_consumer, "rgn.c-bindings-installed-consumer")
    print(f"PASS installed C++, C and JNI on {system} {arch}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--arch", required=True, choices=("x64", "arm64"))
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--configuration", choices=("Debug", "Release"), default="Release")
    parser.add_argument("--offline", action="store_true")
    args = parser.parse_args()
    system = SYSTEMS.get(sys.platform)
    if not system or ARCHITECTURES.get(platform.machine().lower()) != args.arch:
        parser.error(f"expected native {args.arch}, found {sys.platform} {platform.machine()}")
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if not os.environ.get("JAVA_HOME"):
        parser.error("JAVA_HOME must point to the native JDK 25")
    qualify(system, args.arch, args.jobs, args.configuration, args.offline)


if __name__ == "__main__":
    main()
