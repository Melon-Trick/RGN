// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.GeometryException;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh;
import rgn.geometry.ground.GroundMesh.Corner;
import rgn.geometry.ground.GroundMesh.ImportDetail;
import rgn.geometry.ground.GroundMesh.ImportIssue;
import rgn.geometry.ground.GroundMesh.ImportLimits;
import rgn.geometry.ground.GroundMesh.Polygon;
import rgn.geometry.ground.GroundMesh.Settings;
import rgn.geometry.ground.GroundMesh.Topology;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.Ground;
import rgn.navigation.context.NavigationSourceComposition.GroundBuild;
import rgn.navigation.context.NavigationSourceComposition.GroundResource;
import rgn.navigation.context.NavigationSourceComposition.Volume;
import rgn.navigation.context.NavigationSourceComposition.VolumeBuild;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.geometry.volume.VolumeGeometry;
import rgn.navigation.volume.VolumeHost;
import rgn.support.Revision;
import rgn.support.Status;

/** Data imports, not triangle rasterization. Physics uses the existing host receipt drivers. */
public final class GroundImportContract {
    private static final long WORK = 10000000, WIRE = 65536;
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final ImportLimits LIMITS =
        new ImportLimits(WORK, 65536, 65536, 1024, 1024, 1024, WIRE);
    private static void require(boolean condition, String text) {
        if (!condition)
            throw new AssertionError(text);
    }
    private static Settings settings() {
        return new Settings(.5, .25, 1, .2, .5, 1e-5, 45, 1.3F, 12, 0, 0, 6);
    }
    private static Topology topology() {
        return new Topology(WORLD, new Vec3(0, 0, 0), Up.POSITIVE_Y, settings(),
                            new ArrayList<>(List.of(new Vec3(-0., 0, 0), new Vec3(0, 0, 8),
                                                    new Vec3(8, 0, 8), new Vec3(8, 0, 0))),
                            new ArrayList<>(List.of(new Polygon(0, 4, new Vec3(4, 0, 4)))),
                            new ArrayList<>(List.of(new Corner(0, OptionalLong.empty()),
                                                    new Corner(1, OptionalLong.empty()),
                                                    new Corner(2, OptionalLong.empty()),
                                                    new Corner(3, OptionalLong.empty()))));
    }
    private static GroundMesh imported(Topology topology) {
        var result = GroundMesh.importTopology(topology, LIMITS);
        require(result.report().status() == Status.READY &&
                    result.report().detail() == ImportDetail.IMPORTED,
                "native import " + result.report());
        return result.mesh().orElseThrow();
    }
    private static Topology frame(Topology input, Vec3 origin, Up up) {
        return new Topology(input.revision(), origin, up, input.settings(), input.vertices(),
                            input.polygons(), input.corners());
    }
    private static void values() {
        for (var axis : Up.values()) {
            var input = frame(topology(), new Vec3(1e12, -1e12, 1e12), axis);
            try (var mesh = imported(input)) {
                var metadata = mesh.inspect(WIRE);
                var vertices = mesh.vertices(0, new GroundMesh.PageLimits(4, 4, WIRE)).values();
                require(metadata.origin().equals(input.origin()) && metadata.up() == axis &&
                            metadata.revision().equals(WORLD),
                        "frame retained");
                require(metadata.statistics().cellsX() == 0 &&
                            metadata.statistics().cellsZ() == 0 &&
                            !metadata.statistics().topologyReused(),
                        "no invented voxelization");
                for (int i = 0; i < vertices.size(); ++i) {
                    require(Double.doubleToRawLongBits(vertices.get(i).x()) ==
                                    Double.doubleToRawLongBits(input.vertices().get(i).x()) &&
                                Double.doubleToRawLongBits(vertices.get(i).y()) ==
                                    Double.doubleToRawLongBits(input.vertices().get(i).y()) &&
                                Double.doubleToRawLongBits(vertices.get(i).z()) ==
                                    Double.doubleToRawLongBits(input.vertices().get(i).z()),
                            "exact local doubles");
                }
                input.vertices().set(0, new Vec3(99, 99, 99));
                require(mesh.vertices(0, new GroundMesh.PageLimits(1, 1, WIRE))
                                .values()
                                .getFirst()
                                .x() == 0,
                        "one owned snapshot");
            }
        }
        var input = frame(topology(), new Vec3(1e16, 0, 0), Up.POSITIVE_Y);
        input.vertices().set(0, new Vec3(.25, 0, 0));
        var failed = GroundMesh.importTopology(input, LIMITS);
        require(failed.report().status() == Status.NUMERIC_RANGE &&
                    failed.report().detail() == ImportDetail.PRECISION_LOSS &&
                    failed.report().issue() == ImportIssue.VERTEX &&
                    failed.report().element().orElseThrow() == 0 && failed.mesh().isEmpty(),
                "public precision bound: " + failed.report());
    }
    private static void contracts() {
        for (int fault = 0; fault < 6; ++fault) {
            var input = topology();
            if (fault == 0)
                input.vertices().set(0, new Vec3(Double.NaN, 0, 0));
            if (fault == 1)
                input.corners().set(0, new Corner(99, OptionalLong.empty()));
            if (fault == 2)
                input.corners().set(0, new Corner(0, OptionalLong.of(99)));
            if (fault == 3)
                input.polygons().set(0, new Polygon(99, 4, new Vec3(4, 0, 4)));
            if (fault == 4)
                input.polygons().set(0, new Polygon(0, 2, new Vec3(4, 0, 4)));
            if (fault == 5)
                input.corners().set(1, new Corner(0, OptionalLong.empty()));
            var failed = GroundMesh.importTopology(input, LIMITS);
            require(failed.report().status() == Status.INVALID &&
                        failed.report().detail() == ImportDetail.INVALID_INPUT &&
                        failed.report().element().isPresent() && failed.mesh().isEmpty(),
                    "structural refusal " + fault + " " + failed.report());
        }
        var original = topology();
        var empty = new Topology(WORLD, original.origin(), original.up(), original.settings(),
                                 List.of(), List.of(), List.of());
        var refused = GroundMesh.importTopology(empty, LIMITS);
        require(refused.report().status() == Status.NO_PATH &&
                    refused.report().detail() == ImportDetail.EMPTY && refused.mesh().isEmpty(),
                "empty is not success");
        var shared = topology();
        shared.polygons().add(shared.polygons().getFirst());
        shared.corners().set(0, new Corner(0, OptionalLong.of(1)));
        try (var mesh = imported(shared)) {
            require(mesh.inspect(WIRE).polygons() == 2,
                    "shared spans and directed neighbors preserved");
        }
    }
    private static void resources() {
        var baseline = GroundMesh.importTopology(topology(), LIMITS);
        var report = baseline.report();
        baseline.mesh().orElseThrow().close();
        var exact = new ImportLimits(report.work(), report.conversionBytes(),
                                     report.peakRetainedBytes(), 4, 1, 4, report.wireBytes());
        var success = GroundMesh.importTopology(topology(), exact);
        require(success.report().status() == Status.READY, "exact grants");
        success.mesh().orElseThrow().close();
        for (int fault = 0; fault < 7; ++fault) {
            var limits = new ImportLimits(
                fault == 0 ? report.work() - 1 : WORK,
                fault == 1 ? report.conversionBytes() - 1 : 65536,
                fault == 2 ? report.peakRetainedBytes() - 1 : 65536, fault == 3 ? 3 : 4,
                fault == 4 ? 0 : 1, fault == 5 ? 3 : 4, fault == 6 ? report.wireBytes() - 1 : WIRE);
            var failed = GroundMesh.importTopology(topology(), limits);
            require(failed.report().status() ==
                            (fault == 0 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT) &&
                        failed.mesh().isEmpty(),
                    "bounded import " + fault + " " + failed.report());
        }
        System.out.println("ground import work=" + report.work() +
                           " input=" + report.conversionBytes() +
                           " retained=" + report.retainedBytes() + " wire=" + report.wireBytes());
    }
    private static void ownership() throws Exception {
        var mesh = imported(topology());
        var wrong = new AtomicReference<Throwable>();
        var thread = new Thread(() -> {
            try {
                mesh.inspect(WIRE);
            } catch (Throwable error) {
                wrong.set(error);
            }
        });
        thread.start();
        thread.join();
        require(wrong.get() instanceof GeometryException error &&
                    error.status() == Status.WRONG_THREAD,
                "owner thread");
        mesh.close();
        mesh.close();
        try {
            mesh.inspect(WIRE);
            throw new AssertionError("closed import read");
        } catch (IllegalStateException expected) {
        }
        var domain = NavigationContextContract.VOLUME.domain();
        var built = VolumeGeometry.build(WORLD, domain, (bounds, available) -> {
            var nested = GroundMesh.importTopology(topology(), LIMITS);
            require(nested.report().status() == Status.REENTRANT && nested.mesh().isEmpty(),
                    "native fence before import publication");
            return new VolumeHost.Classification(Status.READY, VolumeHost.Region.FREE, 1);
        }, new VolumeGeometry.Limits(WORK, 1 << 20, 1 << 20, 1024, WIRE));
        require(built.report().status() == Status.READY, "outer build survives reentrant refusal");
        built.volume().orElseThrow().close();
    }
    private static void simple(NavigationContext context, NavigationContextContract.Host host,
                               boolean repair) {
        try (var profile = NavigationContextContract.profile(false);
             var request = context.agent(42, new AgentPlanRequest.Limits(4096))
                               .usingProfile(profile)
                               .in(NavigationContextContract.world(false, host))
                               .from(NavigationContextContract.initial(false))
                               .goal(NavigationContextContract.terminal(false))) {
            if (repair) {
                request.planning(NavigationContextContract.world(false, host));
                try (var session =
                         request.openSession(new AgentPlanRequest.SessionRevisions(
                                                 new Revision(23, 1), new Revision(24, 1), REQUEST),
                                             WORK)) {
                    NavigationContextContract.ready(session);
                    require(session.admit(new Revision(45, 1), WORK).committed(),
                            "import session admitted");
                    NavigationContextContract.drive(
                        session.execution(),
                        new ExecutionDriver(42, WORLD, NavigationContextContract.initial(false)));
                }
            } else
                try (var plan = request.open(REQUEST, WORK)) {
                    NavigationContextContract.ready(plan);
                    NavigationContextContract.drive(
                        plan.admit(new Revision(45, 1)),
                        new ExecutionDriver(42, WORLD, NavigationContextContract.initial(false)));
                }
        }
    }
    private static Topology platforms(Settings settings) {
        var vertices = List.of(new Vec3(0, 0, -3), new Vec3(0, 0, 3), new Vec3(6, 0, 3),
                               new Vec3(6, 0, -3), new Vec3(12, 0, -3), new Vec3(12, 0, 3),
                               new Vec3(18, 0, 3), new Vec3(18, 0, -3));
        var corners = new ArrayList<Corner>();
        for (int i = 0; i < 8; ++i)
            corners.add(new Corner(i, OptionalLong.empty()));
        return new Topology(
            WORLD, new Vec3(0, 0, 0), Up.POSITIVE_Y, settings, vertices,
            List.of(new Polygon(0, 4, new Vec3(3, 0, 0)), new Polygon(4, 4, new Vec3(15, 0, 0))),
            corners);
    }
    private static NavigationSourceComposition mixed(NavigationSourceComposition original,
                                                     GroundMesh mesh,
                                                     SourceCompositionContract.Host host) {
        var g = original.ground().orElseThrow();
        var v = original.volume().orElseThrow();
        var data = (VolumeBuild)v.geometry();
        return new NavigationSourceComposition(
            Optional.of(new Ground(new GroundResource(mesh), g.source(), host, g.samplingLimits(),
                                   g.movements())),
            Optional.of(
                new Volume(new VolumeBuild(data.revision(), data.domain(), data.limits(), host),
                           v.variants(), v.source(), v.translation(), v.movements(), v.frame())),
            original.ports(), original.transfers(), original.initialDomain(),
            original.terminalDomain(), original.limits());
    }
    private static void consumeMixed(NavigationContext context,
                                     SourceCompositionContract.Host host) {
        for (long body = 42; body < 44; ++body)
            for (boolean repair : new boolean[] {false, true}) {
                try (var request = SourceCompositionContract.request(
                         context, host, body, repair, Optional.empty(), null, null)) {
                    if (repair)
                        try (var session = request.openSession(
                                 new AgentPlanRequest.SessionRevisions(
                                     new Revision(23, 1), new Revision(24, 1), REQUEST),
                                 WORK)) {
                            SourceCompositionContract.ready(session);
                            require(session.admit(new Revision(45, 1), WORK).committed(),
                                    "mixed import admitted");
                            SourceCompositionContract.drive(session.execution(), body);
                        }
                    else
                        try (var plan = request.open(REQUEST, WORK)) {
                            SourceCompositionContract.ready(plan);
                            SourceCompositionContract.drive(plan, body);
                        }
                }
            }
    }
    private static void consumers() {
        try (var mesh = imported(topology())) {
            var a = new NavigationContextContract.Host();
            var b = new NavigationContextContract.Host();
            try (var first =
                     NavigationContext.ground(mesh, NavigationContextContract.GROUND.source(), a,
                                              NavigationContextContract.LIMITS);
                 var second =
                     NavigationContext.ground(mesh, NavigationContextContract.GROUND.source(), b,
                                              NavigationContextContract.LIMITS)) {
                mesh.close();
                for (boolean repair : new boolean[] {false, true}) {
                    simple(first, a, repair);
                    simple(second, b, repair);
                }
                require(a.samples > 0 && b.samples > 0 && a.validations > 0 && b.validations > 0,
                        "real independent hosts");
            }
        }
        var original = SourceCompositionContract.setup(new SourceCompositionContract.Host());
        var originalSettings = ((GroundBuild)original.ground().orElseThrow().geometry()).mesh();
        var settings = new Settings(
            originalSettings.cellSize(), originalSettings.cellHeight(),
            originalSettings.bodyHeight(), originalSettings.bodyRadius(), originalSettings.climb(),
            originalSettings.inputError(), originalSettings.slopeDegrees(),
            originalSettings.contourErrorCells(), originalSettings.edgeLengthCells(),
            originalSettings.minimumRegionCells(), originalSettings.mergeRegionCells(),
            originalSettings.verticesPerPolygon());
        try (var mesh = imported(platforms(settings))) {
            var a = new SourceCompositionContract.Host();
            var b = new SourceCompositionContract.Host();
            try (var first = NavigationContext.composition(mixed(original, mesh, a),
                                                           SourceCompositionContract.LIMITS);
                 var second = NavigationContext.composition(mixed(original, mesh, b),
                                                            SourceCompositionContract.LIMITS)) {
                mesh.close();
                consumeMixed(first, a);
                consumeMixed(second, b);
                require(a.body42 > 0 && a.body43 > 0 && b.body42 > 0 && b.body43 > 0,
                        "body policies retained on imported mesh");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "values" -> values();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "consumers" -> consumers();
        default -> throw new AssertionError("Unknown import category");
        }
        System.out.println("PASS ground import Java " + category);
    }
}
