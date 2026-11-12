RGN Java 25 — local development package

Use the package built for the host OS and x64 architecture.
The READY file marks a completed package.
Put lib/rgn-java-bindings-<platform>-x64.jar on the application's classpath.
Launch with --enable-native-access=ALL-UNNAMED for a classpath consumer.
Pass the explicit path to native/rgn_java.dll on Windows or
native/librgn_java.so on Linux to GroundPlanner.load, VolumePlanner.load
or MixedPlanner.load.
The application owns this location and keeps the JAR and library paired.
JNI revision 1 serves public geometry values, rotations, planar controls and
library loading. Other families still use the C ABI 25/FFM transport in the
same native library. This package is an in-progress migration, not complete
JNI parity. A mismatched JAR/library pair is rejected before navigation.

The qualified Windows build links the GNU/MinGW runtimes into the DLL.
The Linux build uses the host's glibc, libstdc++ and libgcc_s. Required symbol
versions depend on the native build. Inspect them with readelf --version-info
on the packaged .so before using it on a different Linux baseline.
The build documentation records the versions for the qualified toolchain.

The native library here omits debug symbols. The original native build retains
them for development. License and provenance documents are in licenses/.
