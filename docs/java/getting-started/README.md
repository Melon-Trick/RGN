# Getting started with Java

## Add the Gradle dependency

Use JDK 25 and make sure the JVM architecture matches the native image. RGN is available from the MelonTrick Maven repository or from Maven Local when you have published your own build.

```kotlin
plugins { application }

java {
    toolchain.languageVersion.set(JavaLanguageVersion.of(25))
}

repositories {
    maven { url = uri("https://dev.vriege.fr/maven/") }
}

dependencies {
    implementation("dev.vriege.rgn:rgn-java-bindings:1.0.0")
}

application {
    mainClass.set("GroundPlan")
    applicationDefaultJvmArgs = listOf("--enable-native-access=ALL-UNNAMED")
}
```

To consume a local build, put `mavenLocal()` first in `repositories` and check which artifact Gradle resolved. The runtime selects an image for the operating system and JVM architecture. `RgnRuntime.bundledAvailable()` checks the current combination. Embedded images are under `META-INF/rgn/native/<platform>/`. The build supports selecting Windows, Linux and macOS packages for x64 and ARM64. MelonTrick publication requires at least Windows x64, Windows ARM64 and Linux x64.

With a classpath launch, use `--enable-native-access=ALL-UNNAMED`. For a modular launch, grant native access to the module performing the load. Use `-Xcheck:jni` for local diagnostics. [Java launcher options](https://docs.oracle.com/en/java/javase/25/docs/specs/man/java.html).

## Load the native library

```java
import java.nio.file.Path;
import rgn.navigation.ground.GroundPlanner;
import rgn.runtime.RgnRuntime;

var image = RgnRuntime.loadBundled(Path.of("build", "rgn-native"));
var planner = GroundPlanner.load(image);
```

Run this at application startup. Use an application-owned, writable directory for extracted images. Restart the JVM to load a replacement JAR or library. Stop JVMs sharing the same DLL before replacing it on Windows. For an externally installed image, give its path to a `load(Path)` factory. Use matching Java and JNI versions.

## Open your first plan

The example creates a two-triangle floor, a declared movement and a body-specific host. It opens a plan through `agent → usingProfile → in → from → goal → open`. Copy this program to `src/main/java/GroundPlan.java`.

```java
// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
import java.nio.file.Path;
import java.util.List;
import java.util.OptionalLong;
import rgn.dsl.GroundNavigation;
import rgn.dsl.GroundProfile;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.State;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.search.SearchStrategy;
import rgn.runtime.RgnRuntime;
import rgn.support.Revision;
import rgn.support.Status;

public final class GroundPlan {
    private static final long BODY = 42;
    private static final long FLOOR = 1;
    private static final Vec3 REST = new Vec3(0, 0, 0);
    private static final double ANCHOR_Y = .5;
    private static final double BODY_RADIUS = .125;

    private GroundPlan() {}

    public static void main(String[] args) throws Exception {
        var image = args.length == 0 ? RgnRuntime.loadBundled(Path.of("build", "rgn-example-native"))
                                    : Path.of(args[0]);
        var navigation = new GroundNavigation(GroundPlanner.load(image));
        var surface = new CubicMovement(new Revision(3, 1), 12, 32, 8, 2,
            8, 2, 1, 0, 0, MovementMetric.SPATIAL, Contact.CONTINUOUS_SUPPORT,
            EndpointSupport.REQUIRED);
        var routing = new GroundRequest.Settings(SearchStrategy.A_STAR, 1, 1,
            1e-6, 1e-6, 1e-6, .125);
        var limits = new GroundRequest.Limits(4_000_000, 1024, 1 << 24, 1 << 22, 1 << 20,
            1024, 1 << 22, 1024, 2048, 1 << 22, 1 << 20, 1 << 18, 64,
            1 << 20, 1 << 20, 1 << 18, 4);
        var profile = GroundProfile.profile()
            .movements(List.of(surface))
            .routing(routing)
            .limits(limits)
            .build();

        var a = new Vec3(0, 0, -3);
        var b = new Vec3(0, 0, 3);
        var c = new Vec3(8, 0, 3);
        var d = new Vec3(8, 0, -3);
        var floor = new GroundRequest.Mesh(List.of(new Triangle(a, b, c), new Triangle(a, c, d)),
            REST, GroundRequest.Up.POSITIVE_Y,
            new Bounds(new Vec3(-1, -1, -4), new Vec3(9, 4, 4)),
            .25, .125, 1, BODY_RADIUS, .25, 1e-5, 45, 1.3F, 12, 0, 0, 6);
        var world = new GroundNavigation.World(new Revision(1, 1), floor, new Vec3(0, -10, 0));

        try (var plan = navigation.agent(BODY)
                 .usingProfile(profile)
                 .in(world)
                 .from(onFloor(1, 0))
                 .goal(onFloor(7, 0))
                 .open(new Revision(2, 1), new FlatHost())) {
            var report = plan.report();
            while (report.status() == Status.PLANNING) {
                report = plan.advance(8);
            }
            if (report.status() != Status.READY) {
                throw new IllegalStateException(report.toString());
            }
            System.out.printf("%d phase(s), cost=%.1f, duration=%.1f%n",
                report.phases(), report.cost(), report.duration());
        }
    }

    private static State onFloor(double x, double z) {
        return new State(new Vec3(x, ANCHOR_Y, z), REST, OptionalLong.of(FLOOR), 0);
    }

    private static final class FlatHost implements GroundHost {
        @Override
        public Sample sample(int polygon, Vec3 point, long work) {
            return work == 0 ? new Sample(Status.WORK_LIMIT, null, 0)
                             : new Sample(Status.READY, onFloor(point.x(), point.z()), 1);
        }

        @Override
        public Validation validate(long body, MovementPhase phase, Bounds sweep, long work) {
            if (work == 0) {
                return new Validation(Status.WORK_LIMIT, 0);
            }
            // Flat rectangular floor without obstacles. Bounds encloses the
            // reference curve; expand it by the demo body's horizontal radius.
            var low = sweep.minimum();
            var high = sweep.maximum();
            boolean supported = body == BODY && phase.contact() == Contact.CONTINUOUS_SUPPORT
                && phase.initial().support().orElse(0) == FLOOR
                && phase.terminal().support().orElse(0) == FLOOR
                && low.y() == ANCHOR_Y && high.y() == ANCHOR_Y
                && low.x() - BODY_RADIUS >= 0 && high.x() + BODY_RADIUS <= 8
                && low.z() - BODY_RADIUS >= -3 && high.z() + BODY_RADIUS <= 3;
            return new Validation(supported ? Status.READY : Status.COLLISION, 1);
        }
    }
}
```

Run `gradle run` in your project. With a JAR already published to Maven Local, you can also launch the source file directly.

```sh
java --enable-native-access=ALL-UNNAMED -cp "$HOME/.m2/repository/dev/vriege/rgn/rgn-java-bindings/1.0.0/rgn-java-bindings-1.0.0.jar" src/main/java/GroundPlan.java
```

In PowerShell, use `$env:USERPROFILE` in place of `$HOME`. The example returns one Ground movement phase with cost 2 and duration 2. Its host validates a flat synthetic corridor. Implement your own [geometry, body and contacts](../world/README.md) before applying commands in a real world.

| Next step | Guide |
| --- | --- |
| Describe custom bodies and movements | [World and movements](../world/README.md) |
| Reuse geometry and settings across requests | [Profiles and planning](../navigation/README.md) |
| Start moving the body | [Observed execution](../control/README.md#observed-execution) |
| Diagnose startup and query errors | [Java reference](../reference/README.md) |

## Publish a local build

From matching sources, run `:rgn-java-bindings:packageBinding` on each selected platform. Gather the folders `build/gradle/products/rgn-java-bindings/package/<platform>`, then assemble them with the complete list of bundled platforms.

```sh
./gradlew :rgn-java-bindings:testBundledBinding :rgn-java-bindings:publishToMavenLocal -Prgn.bindingPlatforms=windows-x64,linux-x64
```

In PowerShell, run `.\gradlew.bat` and quote the `-Prgn.bindingPlatforms=…` argument. Assembly checks package readiness, native images, licenses and matching inputs. Publishing replaces the artifact at the same development coordinates.
