RGN Java 25 — local development package

Use the package built for the host OS and JVM architecture (x64 or arm64).
The READY file marks a completed package.
Put lib/rgn-java-bindings-<platform>-<architecture>.jar on the application's classpath.
Launch with --enable-native-access=ALL-UNNAMED for a classpath consumer.
Pass the explicit native library path to GroundPlanner.load, VolumePlanner.load
or MixedPlanner.load. The filenames are native/rgn_java.dll on Windows,
native/librgn_java.so on Linux and native/librgn_java.dylib on macOS.
The application owns this location and keeps the JAR and library paired.
The package contains the JNI library. The Java loader checks its JNI revision
before navigation. The independent C package has a separate ABI.

GNU/MinGW builds link their runtimes into the Windows DLL. MSVC builds
use the corresponding Microsoft Visual C++ Redistributable when required.
The Linux build uses the host's glibc, libstdc++ and libgcc_s. Required symbol
versions depend on the native build. Inspect them with readelf --version-info
on the packaged .so before using it on a different Linux baseline.
The build documentation records the versions for the qualified toolchain.

The package omits separate symbol files and strips the library when the
toolchain supplies a strip utility. License and provenance documents are in
licenses/.
