# BeyondTheStars Java SDK

The Java package is a typed Java 22+ facade over native ABI 1.2. It uses the
standard Foreign Function and Memory API and negotiates the versioned native
dispatch table through `bts_native_get_api`; it has no JNI glue and exposes no
native pointer.

## Package

- Java package and JPMS module: `fr.vriege.beyondthestar`
- Gradle group: `fr.vriege.beyondthestar`
- Artifact name: `navigation`
- Current development version: `0.2.0-SNAPSHOT`

The SDK covers the complete ABI 1.2 surface: volumes, synchronous paths,
worlds, immutable snapshots, bounded asynchronous scheduling, cancellation,
trajectory fitting/sampling and movement-command generation.

## Run the real integration test

On Windows, from the repository root:

```powershell
.\bindings\java\run_tests.ps1
```

The runner locates or builds `BeyondTheStars::CAPI`, compiles every Java source
with Java 22 compatibility and `-Xlint:all -Werror`, then executes a
dependency-free smoke test against the real DLL. An explicit binary can be
selected with:

```powershell
.\bindings\java\run_tests.ps1 `
  -NativeLibrary C:\absolute\path\to\beyond_the_stars_c.dll `
  -SkipNativeBuild
```

Linux/WSL uses:

```sh
bash bindings/java/run_tests.sh
```

The test constructs and queries a volume, fits/samples a trajectory, produces
a movement command, captures a world snapshot, executes a budgeted async query,
checks scheduler counters and validates idempotent close/use-after-close
behavior.

## Use the SDK

Applications must enable native access. For the named module:

```text
--enable-native-access=fr.vriege.beyondthestar
```

For classpath usage:

```text
--enable-native-access=ALL-UNNAMED
```

Select a library explicitly in production:

```java
BeyondTheStars sdk = BeyondTheStars.load(
    Path.of("/opt/beyond-the-stars/lib/libbeyond_the_stars_c.so"));
```

For development, `BeyondTheStars.loadDefault()` reads the
`beyondthestars.native.library` system property, then the
`BEYOND_THE_STARS_NATIVE_LIBRARY` environment variable, then conventional
repository build paths.

All native owners implement `AutoCloseable`:

```java
Bounds3 bounds = new Bounds3(Vec3.ZERO, new Vec3(32, 32, 8));
try (NavigationVolume volume = sdk.createVolume(
         VolumeConfig.defaults(bounds, 0.5F));
     NavigationPath path = volume.findPath(
         PathQuery.between(new Vec3(1, 1, 1), new Vec3(24, 20, 3)))) {
    System.out.println(path.info());
}
```

The generated Javadoc is the normative Java integration guide. It documents
units, coordinate policy, lifecycle dependencies, thread-safety, error
handling, synchronous/asynchronous cases, trajectories, movement integration
and performance guidance.

## Build and Javadoc

The Gradle Kotlin build is dependency-free and publishes sources/Javadoc jars.
With Gradle installed:

```sh
gradle -p bindings/java clean build javadoc
```

Generated reference documentation is written below
`bindings/java/build/docs/javadoc`. The repository runner does not require
Gradle and is the canonical native integration check.
