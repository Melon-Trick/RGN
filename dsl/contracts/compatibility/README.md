# Compatibility

Keep the native kernel and the low-level binding independently usable. C++ consumers link the façade to the existing kernel. The kernel has no dependency on the façade. Java publishes the additional source root inside the existing binding artifact. Preserve the binary names GroundNavigation, GroundProfile, MixedNavigation and VolumeNavigation in package rgn.dsl. Each class must have one definition. Move existing files only after old binaries and newly compiled clients have passed their resource and behavior checks.

Use one execution owner per body and retain unresolved commitments across interruption. Borrow observations only for the current call. A retained input needs a copy or a lease. Closing a child cannot release another journey's resources. Keep Java release idempotent on the owner thread, reject reentrancy, and preserve native callback failures. Version public capabilities and fail an incompatible request before the first command.

Build references include the [CMake package export guide](https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html), the [Gradle Java source sets](https://docs.gradle.org/current/userguide/java_plugin.html#sec:java_source_sets) and [Java binary compatibility rules](https://docs.oracle.com/javase/specs/jls/se25/html/jls-13.html).
