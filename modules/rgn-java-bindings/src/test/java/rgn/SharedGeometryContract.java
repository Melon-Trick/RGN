// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.GeometryException;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Rotation;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh;
import rgn.geometry.volume.VolumeGeometry;
import rgn.movement.State;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.context.NavigationSourceComposition.Ground;
import rgn.navigation.context.NavigationSourceComposition.GroundBuild;
import rgn.navigation.context.NavigationSourceComposition.GroundResource;
import rgn.navigation.context.NavigationSourceComposition.Volume;
import rgn.navigation.context.NavigationSourceComposition.VolumeBuild;
import rgn.navigation.context.NavigationSourceComposition.VolumeResource;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.volume.VolumeHost;
import rgn.support.Revision;
import rgn.support.Status;

/** Shared native geometries consumed by the actual mixed pipeline, including host receipts. */
public final class SharedGeometryContract {
    private static final long WORK = 10000000, WIRE = 65536;
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private record Residents(GroundMesh mesh, VolumeGeometry volume) implements AutoCloseable {
        public void close() {
            try {
                volume.close();
            } finally {
                mesh.close();
            }
        }
    }
    private static Residents residents(NavigationSourceComposition input) {
        var ground = (GroundBuild)input.ground().orElseThrow().geometry();
        var space = (VolumeBuild)input.volume().orElseThrow().geometry();
        var g = ground.limits();
        var v = space.limits();
        var built = GroundMesh.build(ground.revision(), ground.mesh(),
                                     new GroundMesh.Limits(WORK, 1 << 20, g.temporaryBytes(),
                                                           g.retainedBytes(), g.cells(), WIRE));
        require(built.report().status() == Status.READY, "resident ground");
        var mesh = built.mesh().orElseThrow();
        try {
            var volume =
                VolumeGeometry.build(space.revision(), space.domain(), space.classifier(),
                                     new VolumeGeometry.Limits(WORK, v.temporaryBytes(),
                                                               v.retainedBytes(), v.cells(), WIRE));
            require(volume.report().status() == Status.READY, "resident volume");
            return new Residents(mesh, volume.volume().orElseThrow());
        } catch (RuntimeException | Error failed) {
            mesh.close();
            throw failed;
        }
    }
    private static NavigationSourceComposition select(NavigationSourceComposition input,
                                                      Residents resident, int mask,
                                                      SourceCompositionContract.Host host) {
        var g = input.ground().orElseThrow();
        var v = input.volume().orElseThrow();
        var build = (VolumeBuild)v.geometry();
        var ground =
            new Ground((mask & 1) != 0 ? new GroundResource(resident.mesh()) : g.geometry(),
                       g.source(), host, g.samplingLimits(), g.movements());
        var volume =
            new Volume((mask & 2) != 0 ? new VolumeResource(resident.volume())
                                       : new VolumeBuild(build.revision(), build.domain(),
                                                         build.limits(), host),
                       v.variants(), v.source(), v.translation(), v.movements(), v.frame());
        return new NavigationSourceComposition(
            Optional.of(ground), Optional.of(volume), input.ports(), input.transfers(),
            input.initialDomain(), input.terminalDomain(), input.limits());
    }
    private static void assembly() {
        var original = SourceCompositionContract.setup(new SourceCompositionContract.Host());
        try (var resident = residents(original)) {
            var groundGeometry = resident.mesh().inspect(WIRE);
            var volumeGeometry = resident.volume().inspect(WIRE);
            long constructed = 0;
            for (int mask = 0; mask < 4; ++mask) {
                var host = new SourceCompositionContract.Host();
                try (var context =
                         NavigationContext.composition(select(original, resident, mask, host),
                                                       SourceCompositionContract.LIMITS)) {
                    var report = context.report();
                    long retained =
                        ((mask & 1) == 0 ? groundGeometry.statistics().retainedBytes() : 0) +
                        ((mask & 2) == 0 ? volumeGeometry.statistics().retainedBytes() : 0);
                    long control =
                        ((mask & 1) == 0 ? groundGeometry.statistics().controlBytes() : 0) +
                        ((mask & 2) == 0 ? volumeGeometry.statistics().controlBytes() : 0);
                    require(report.status() == Status.READY && report.captureWork() > 0 &&
                                report.geometryRetainedBytes() == retained &&
                                report.geometryControlBytes() == control,
                            "native capture mask=" + mask + " " + report);
                    if (mask == 0)
                        constructed = report.work();
                    if (mask == 3)
                        require(report.work() < constructed,
                                "resident input avoids geometry build work");
                    require(host.classifications == ((mask & 2) != 0 ? 0 : 1) &&
                                host.acquisitions == 0,
                            "only selected construction calls classifier");
                }
            }
            require(groundGeometry.revision().equals(WORLD) &&
                        volumeGeometry.revision().equals(new Revision(8, 1)),
                    "native revisions not replaced by context");
        }
    }
    private static void geometryRefused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Missing geometry refusal");
        } catch (GeometryException error) {
            require(error.status() == status, "geometry status " + error.status());
        }
    }
    private static void creationRefused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Missing capture refusal");
        } catch (NavigationContext.CreationException error) {
            require(error.report().status() == status, "capture status " + error.report());
        }
    }
    private static void ownership() throws Exception {
        var original = SourceCompositionContract.setup(new SourceCompositionContract.Host());
        for (int mask : new int[] {1, 2}) {
            try (var resident = residents(original)) {
                confinedCapture(original, resident, mask);
            }
        }
        try (var resident = residents(original)) {
            var host = new SourceCompositionContract.Host();
            var selected = select(original, resident, 3, host);
            // Ground is borrowed until the Volume construction callback returns.
            var old = original.volume().orElseThrow();
            var build = (VolumeBuild)old.geometry();
            var volume = new Volume(
                new VolumeBuild(build.revision(), build.domain(), build.limits(),
                                (bounds, available) -> {
                                    geometryRefused(Status.REENTRANT, resident.mesh()::close);
                                    return new VolumeHost.Classification(Status.READY,
                                                                         VolumeHost.Region.FREE, 1);
                                }),
                old.variants(), old.source(), old.translation(), old.movements(), old.frame());
            var borrowed = new NavigationSourceComposition(
                selected.ground(), Optional.of(volume), selected.ports(), selected.transfers(),
                selected.initialDomain(), selected.terminalDomain(), selected.limits());
            try (var context =
                     NavigationContext.composition(borrowed, SourceCompositionContract.LIMITS)) {
                resident.mesh().close();
                try (var request = SourceCompositionContract.request(
                         context, host, 42, false, Optional.empty(), null, null)) {
                    context.close();
                    try (var plan = request.open(REQUEST, WORK)) {
                        SourceCompositionContract.ready(plan);
                        SourceCompositionContract.drive(plan, 42);
                    }
                }
            }
        }
    }
    private static void confinedCapture(NavigationSourceComposition original, Residents resident,
                                        int mask) throws InterruptedException {
        var host = new SourceCompositionContract.Host();
        var selected = select(original, resident, mask, host);
        var wrong = new AtomicReference<Throwable>();
        var thread = new Thread(() -> {
            try (var ignored = NavigationContext.composition(selected,
                                                              SourceCompositionContract.LIMITS)) {
            } catch (Throwable failure) {
                wrong.set(failure);
            }
        });
        thread.start();
        thread.join();
        require(wrong.get() instanceof NavigationContext.CreationException error &&
                    error.report().status() == Status.WRONG_THREAD && error.report().work() == 0 &&
                    error.getCause() instanceof GeometryException cause &&
                    cause.status() == Status.WRONG_THREAD,
                "resource capture preserves the geometry refusal: " + wrong.get());
        if (mask == 1)
            resident.mesh().close();
        else
            resident.volume().close();
        try (var ignored = NavigationContext.composition(selected, SourceCompositionContract.LIMITS)) {
            throw new AssertionError("closed resource capture");
        } catch (IllegalStateException expected) {
            require(host.classifications == 0 && host.acquisitions == 0 && host.samples == 0,
                    "both refusals precede geometry and sampling calls");
        }
    }
    static void consume(NavigationContext context, SourceCompositionContract.Host host,
                        String key) {
        for (long body = 42; body < 44; ++body)
            for (boolean repair : new boolean[] {false, true}) {
                try (var request = SourceCompositionContract.request(context, host, body, repair,
                                                                     Optional.empty(), null, key)) {
                    if (repair) {
                        try (var session = request.openSession(
                                 new AgentPlanRequest.SessionRevisions(
                                     new Revision(23, 1), new Revision(24, 1), REQUEST),
                                 WORK)) {
                            var report = SourceCompositionContract.ready(session);
                            require(report.phases() > 2, "mixed repaired path");
                            require(session.admit(new Revision(45, 1), WORK).committed(),
                                    "explicit admission");
                            SourceCompositionContract.drive(session.execution(), body);
                        }
                    } else {
                        try (var plan = request.open(REQUEST, WORK)) {
                            require(SourceCompositionContract.ready(plan).phases() > 2,
                                    "mixed static path");
                            SourceCompositionContract.drive(plan, body);
                        }
                    }
                }
            }
        require(host.body42 > 0 && host.body43 > 0 && host.acquisitions == 4,
                "separate body policies");
    }
    private static void journeys() {
        for (boolean custom : new boolean[] {false, true}) {
            var factory = new DelegatingSearchFixture();
            try (var registry =
                     custom ? SearchRegistry
                                  .create(new SearchRegistry.Limits(1, 256, 10000, 8192, 65536, 4),
                                          new SearchRegistry.DelegationLimits(1, 1, 128))
                                  .registry()
                                  .orElseThrow()
                            : null) {
                if (custom)
                    require(registry.add("host.geometry", factory).status() == Status.READY,
                            "custom strategy");
                var original =
                    SourceCompositionContract.setup(new SourceCompositionContract.Host());
                for (int mask = 0; mask < 4; ++mask) {
                    try (var resident = residents(original)) {
                        var a = new SourceCompositionContract.Host();
                        var b = new SourceCompositionContract.Host();
                        var groundHost = new NavigationContextContract.Host();
                        var volumeHost = new NavigationContextContract.Host();
                        try (var first = NavigationContext.composition(
                                 select(original, resident, mask, a),
                                 SourceCompositionContract.LIMITS, registry, null);
                             var second = NavigationContext.composition(
                                 select(original, resident, mask, b),
                                 SourceCompositionContract.LIMITS, registry, null);
                             var simpleGround =
                                 mask == 3 ? NavigationContext.ground(
                                                 resident.mesh(),
                                                 original.ground().orElseThrow().source(),
                                                 groundHost, NavigationContextContract.LIMITS)
                                           : null;
                             var simpleVolume =
                                 mask == 3 ? NavigationContext.volume(
                                                 resident.volume(),
                                                 original.volume().orElseThrow().variants(),
                                                 original.volume().orElseThrow().source(),
                                                 NavigationContextContract.LIMITS)
                                           : null) {
                            long ca = a.classifications, cb = b.classifications;
                            require(first.report().geometryRetainedBytes() ==
                                            second.report().geometryRetainedBytes() &&
                                        first.report().geometryControlBytes() ==
                                            second.report().geometryControlBytes(),
                                    "equal native geometry accounting on both captures");
                            resident.close();
                            consume(first, a, custom ? "host.geometry" : null);
                            consume(second, b, custom ? "host.geometry" : null);
                            if (simpleGround != null) {
                                consumeSimple(simpleGround, groundHost, false);
                                consumeSimple(simpleVolume, volumeHost, true);
                            }
                            require(a.classifications == ca && b.classifications == cb,
                                    "no query rebuild");
                        }
                    }
                }
                if (custom)
                    require(factory.created > 0 && factory.created == factory.closed,
                            "custom native delegated states retired");
            }
        }
    }
    private static void consumeSimple(NavigationContext context,
                                      NavigationContextContract.Host host, boolean flying) {
        var initial = NavigationContextContract.initial(flying);
        var goal = flying ? NavigationContextContract.terminal(true)
                          : new State(new Vec3(5, .5, 1), ZERO, OptionalLong.of(1), 0);
        try (var profile = NavigationContextContract.profile(flying);
             var request = context.agent(42, new AgentPlanRequest.Limits(4096))
                               .usingProfile(profile)
                               .in(NavigationContextContract.world(flying, host))
                               .from(initial)
                               .goal(goal);
             var plan = request.open(REQUEST, WORK)) {
            NavigationContextContract.ready(plan);
            var execution = plan.admit(new Revision(45, 1));
            var driver = new ExecutionDriver(42, WORLD, initial);
            for (int tick = 0;
                 tick < 1000 && execution.report().phase() != MovementExecution.Phase.COMPLETED;
                 ++tick) {
                var command = execution.propose(driver.current, .125).command().orElseThrow();
                execution.acknowledge(
                    driver.apply(command, ExecutionDriver.references(execution, command)));
            }
            require(execution.report().phase() == MovementExecution.Phase.COMPLETED &&
                        driver.effects > 0 &&
                        Math.abs(driver.current.state().position().x() - goal.position().x()) <
                            1e-6,
                    "same resource consumed by simple context after mixed capture and closure");
        }
    }
    private static NavigationContext.Limits caps(long work, long wire, long input, long capture) {
        var base = SourceCompositionContract.LIMITS;
        return new NavigationContext.Limits(base.maximumChoices(), base.maximumDurations(),
                                            base.maximumVariants(), capture, work, input, wire);
    }
    private static void resources() {
        var original = SourceCompositionContract.setup(new SourceCompositionContract.Host());
        try (var resident = residents(original)) {
            var host = new SourceCompositionContract.Host();
            var selected = select(original, resident, 3, host);
            NavigationContext.Report report;
            try (var context =
                     NavigationContext.composition(selected, SourceCompositionContract.LIMITS)) {
                report = context.report();
            }
            try (var context = NavigationContext.composition(
                     selected, caps(report.work(), report.wireBytes(), 65536, 1 << 20))) {
                require(context.report().status() == Status.READY, "exact work and wire");
            }
            creationRefused(
                Status.WORK_LIMIT,
                ()
                    -> NavigationContext.composition(
                        selected, caps(report.work() - 1, report.wireBytes(), 65536, 1 << 20)));
            creationRefused(Status.MEMORY_LIMIT,
                            ()
                                -> NavigationContext.composition(
                                    selected, caps(WORK, report.wireBytes() - 1, 65536, 1 << 20)));
            creationRefused(
                Status.MEMORY_LIMIT,
                () -> NavigationContext.composition(selected, caps(WORK, WIRE, 0, 1 << 20)));
            creationRefused(
                Status.MEMORY_LIMIT,
                () -> NavigationContext.composition(selected, caps(WORK, WIRE, 65536, 0)));
            require(host.classifications == 0 && host.acquisitions == 0,
                    "capture refusals do not build or acquire policies");
            require(resident.mesh().inspect(WIRE).vertices() > 0 &&
                        resident.volume().inspect(WIRE).fullyKnown(),
                    "borrow released on every refusal");
            System.out.println("shared composition work=" + report.work() +
                               " wire=" + report.wireBytes());
        }
    }
    private static void frames() {
        var original = SourceCompositionContract.setup(new SourceCompositionContract.Host());
        try (var resident = residents(original)) {
            var host = new SourceCompositionContract.Host();
            var v = original.volume().orElseThrow();
            var frame = new PlacementRotation(new Rotation.Cardinal(Rotation.Axis.NEGATIVE_X,
                                                                    Rotation.Axis.POSITIVE_Y,
                                                                    Rotation.Axis.NEGATIVE_Z),
                                              0, 0);
            var translated =
                new Volume(new VolumeResource(resident.volume()), v.variants(), v.source(),
                           new Vec3(10, 2, -2), v.movements(), Optional.of(frame));
            var input = new NavigationSourceComposition(Optional.empty(), Optional.of(translated),
                                                        List.of(), List.of(), Domain.VOLUME,
                                                        Domain.VOLUME, original.limits());
            try (var context =
                     NavigationContext.composition(input, SourceCompositionContract.LIMITS);
                 var request = SourceCompositionContract.request(context, host, 42, false,
                                                                 Optional.empty(), null, null)) {
                resident.close();
                var start = new State(new Vec3(1, 1, 2), ZERO, OptionalLong.empty(), 0);
                var goal = new State(new Vec3(13, 1, 2), ZERO, OptionalLong.empty(), 0);
                request.from(Domain.VOLUME, start).goal(Domain.VOLUME, goal);
                try (var plan = request.open(REQUEST, WORK)) {
                    var report = SourceCompositionContract.ready(plan);
                    require(plan.phase(0).orElseThrow().initial().position().equals(
                                new Vec3(9, 3, -4)) &&
                                plan.phase(report.phases() - 1)
                                    .orElseThrow()
                                    .terminal()
                                    .position()
                                    .equals(new Vec3(-3, 3, -4)),
                            "resource placement is independent of build origin");
                    var execution = plan.admit(new Revision(45, 1));
                    var driver = new ExecutionDriver(
                        42, WORLD, new State(new Vec3(9, 3, -4), ZERO, OptionalLong.empty(), 0));
                    for (int tick = 0; tick < 1000 && execution.report().phase() !=
                                                          MovementExecution.Phase.COMPLETED;
                         ++tick) {
                        var command =
                            execution.propose(driver.current, .125).command().orElseThrow();
                        execution.acknowledge(
                            driver.apply(command, ExecutionDriver.references(execution, command)));
                    }
                    require(execution.report().phase() == MovementExecution.Phase.COMPLETED &&
                                driver.effects > 0 &&
                                Math.abs(driver.current.state().position().x() + 3) < 1e-6,
                            "oriented resource arrival observed from receipts");
                }
                require(host.classifications == 0, "resident placement never classifies");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "assembly" -> assembly();
        case "ownership" -> ownership();
        case "journeys" -> journeys();
        case "resources" -> resources();
        case "frames" -> frames();
        default -> throw new AssertionError("Unknown shared geometry category");
        }
        System.out.println("PASS shared geometry Java " + category);
    }
}
