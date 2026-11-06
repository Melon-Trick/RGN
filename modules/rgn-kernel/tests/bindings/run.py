"""Generate and exercise the Java binding probe with explicitly installed tools."""
import argparse
import os
from pathlib import Path
import subprocess


def run(*command, timeout=60):
    subprocess.run(command, check=True, timeout=timeout)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe-dir", type=Path, required=True, help="configured CMake build")
    parser.add_argument("--jdk", type=Path, required=True, help="JDK 25 home")
    parser.add_argument("--jdk21", type=Path, required=True, help="JDK 21 home")
    parser.add_argument("--jextract", type=Path, required=True, help="jextract 25 distribution root")
    parser.add_argument("--measure", action="store_true")
    args = parser.parse_args()
    source = Path(__file__).resolve().parent
    probe = args.probe_dir.resolve(strict=True)
    if not (probe / "CMakeCache.txt").is_file():
        parser.error("--probe-dir must be the configured binding probe")
    windows = os.name == "nt"
    executable = ".exe" if windows else ""
    library = probe / ("librgn.binding-probe.dll" if windows else "librgn.binding-probe.so")
    if not library.is_file():
        parser.error(f"build the binding probe first: {library}")
    generated = probe / "generated"
    classes = probe / "classes"
    legacy = probe / "classes21"
    temporary = probe / "tmp"
    for path in (generated, classes, legacy, temporary):
        path.mkdir(exist_ok=True)

    java = args.jdk.resolve(strict=True) / "bin" / ("java" + executable)
    javac = java.with_name("javac" + executable)
    java21 = args.jdk21.resolve(strict=True) / "bin" / ("java" + executable)
    jextract = args.jextract.resolve(strict=True) / "runtime" / "bin" / ("java" + executable)
    run(jextract, "-m", "org.openjdk.jextract/org.openjdk.jextract.JextractTool", "--version")
    run(jextract, f"-Djava.io.tmpdir={temporary}", "-m",
        "org.openjdk.jextract/org.openjdk.jextract.JextractTool",
        "--output", generated, "--target-package", "rgn.probe.generated",
        "--include-function", "rgnProbePrepare",
        "--include-struct", "RgnProbeInput", "--include-struct", "RgnProbeOutput",
        "--include-typedef", "RgnProbeInput", "--include-typedef", "RgnProbeOutput",
        "--include-typedef", "RgnProbeValidate", source / "probe.h")
    java_sources = source / "java"
    package = generated / "rgn" / "probe" / "generated"
    generated_sources = [package / (name + ".java") for name in (
        "probe_h", "probe_h$shared", "RgnProbeInput", "RgnProbeOutput", "RgnProbeValidate")]
    run(javac, "-d", classes, *sorted(java_sources.glob("*.java")), *generated_sources)
    run(java, "--enable-native-access=ALL-UNNAMED", "-Xcheck:jni",
        "-cp", classes, "rgn.probe.ProbeTest", library)
    run(javac, "--release", "21", "-d", legacy, java_sources / "JniProbe.java",
        java_sources / "Jni21Test.java")
    run(java21, "-Xcheck:jni", "-cp", legacy, "rgn.probe.Jni21Test", library)
    if args.measure:
        run(java, "--enable-native-access=ALL-UNNAMED", "-cp", classes,
            "rgn.probe.ProbeTest", library, "measure", timeout=180)


if __name__ == "__main__":
    main()
