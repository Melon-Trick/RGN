// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.GeometryException;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh;
import rgn.geometry.volume.VolumeGeometry;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.volume.VolumeHost;
import rgn.support.Revision;
import rgn.support.Status;

/** Real resource builds and consumers. Reuses the host receipt integrator, never kernel math. */
public final class GeometryResourceContract {
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final long WORK = 10000000, WIRE = 65536;
    private static final GroundMesh.Limits GROUND_LIMITS =
        new GroundMesh.Limits(WORK, 4096, 1 << 22, 1 << 20, 1024, WIRE);
    private static final VolumeGeometry.Limits VOLUME_LIMITS =
        new VolumeGeometry.Limits(WORK, 1 << 20, 1 << 20, 1024, WIRE);
    private static final VolumeGeometry.QueryLimits QUERIES =
        new VolumeGeometry.QueryLimits(10000, 1 << 16, WIRE);
    private static final Bounds BOUNDS = NavigationContextContract.VOLUME.domain().localBounds();
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static GroundMesh.Build mesh(GroundMesh.Limits limits) {
        return GroundMesh.build(WORLD, NavigationContextContract.GROUND.mesh(), limits);
    }
    private static GroundMesh mesh() {
        var built = mesh(GROUND_LIMITS);
        require(built.report().status() == Status.READY &&
                    built.report().detail() == GroundMesh.Detail.BUILT,
                "real mesh built");
        return built.mesh().orElseThrow();
    }
    private static VolumeGeometry.Build volume(VolumeHost.Region region,
                                               VolumeGeometry.Limits limits) {
        return VolumeGeometry.build(
            WORLD, NavigationContextContract.VOLUME.domain(),
            (box, available) -> new VolumeHost.Classification(Status.READY, region, 1), limits);
    }
    private static VolumeGeometry volume() {
        var built = volume(VolumeHost.Region.FREE, VOLUME_LIMITS);
        require(built.report().status() == Status.READY, "real volume built");
        return built.volume().orElseThrow();
    }
    private static Vec3 shifted(Vec3 p, double offset) {
        return new Vec3(p.x() + offset, p.y(), p.z());
    }
    private static GroundRequest.Mesh shifted(GroundRequest.Mesh m, double offset) {
        var triangles = new ArrayList<Triangle>();
        for (var t : m.triangles())
            triangles.add(new Triangle(shifted(t.a(), offset), shifted(t.b(), offset),
                                       shifted(t.c(), offset)));
        return new GroundRequest.Mesh(
            triangles, shifted(m.origin(), offset), m.up(), m.localBounds(), m.cellSize(),
            m.cellHeight(), m.bodyHeight(), m.bodyRadius(), m.climb(), m.inputError(),
            m.slopeDegrees(), m.contourErrorCells(), m.edgeLengthCells(), m.minimumRegionCells(),
            m.mergeRegionCells(), m.verticesPerPolygon());
    }
    private static void topology() {
        var seed =
            GroundMesh.buildReusable(WORLD, NavigationContextContract.GROUND.mesh(), GROUND_LIMITS);
        require(seed.report().status() == Status.READY &&
                    !seed.report().statistics().topologyReused(),
                "initial reuse witness");
        try (var mesh = seed.mesh().orElseThrow()) {
            var info = mesh.inspect(WIRE);
            var input = NavigationContextContract.GROUND.mesh();
            require(info.revision().equals(WORLD) && info.origin().equals(input.origin()) &&
                        info.up() == input.up() &&
                        info.settings().bodyHeight() == input.bodyHeight() &&
                        info.settings().inputError() == input.inputError() && info.vertices() > 0 &&
                        info.polygons() > 0 && info.corners() > 0 &&
                        info.statistics().retainedBytes() > 0,
                    "native metadata");
            var caps = new GroundMesh.PageLimits(1024, 1024, WIRE);
            var vertices = mesh.vertices(0, caps);
            require(vertices.status() == Status.READY &&
                        vertices.values().size() == info.vertices(),
                    "local double vertices");
            for (var p : vertices.values())
                require(Double.isFinite(p.x()) && Double.isFinite(p.y()) && Double.isFinite(p.z()),
                        "finite local vertex");
            var polygons = mesh.polygons(0, caps);
            require(polygons.status() == Status.READY &&
                        polygons.values().size() == info.polygons(),
                    "polygons");
            for (var polygon : polygons.values())
                require(polygon.firstCorner() >= 0 && polygon.cornerCount() > 0 &&
                            polygon.firstCorner() + polygon.cornerCount() <= info.corners(),
                        "corner span");
            var corners = mesh.corners(0, caps);
            require(corners.status() == Status.READY && corners.values().size() == info.corners(),
                    "corners");
            for (var corner : corners.values())
                require(corner.vertex() < info.vertices() &&
                            (corner.neighbor().isEmpty() ||
                             corner.neighbor().getAsLong() < info.polygons()),
                        "native indices");
            var first = mesh.vertices(0, new GroundMesh.PageLimits(1, 1, WIRE));
            require(first.values().equals(vertices.values().subList(0, 1)), "bounded page");
            require(mesh.vertices(info.vertices(), caps).values().isEmpty(), "end page");
            var outside = mesh.vertices(info.vertices() + 1, caps);
            require(outside.status() == Status.INVALID && outside.values().isEmpty(),
                    "offset refused");

            var built = GroundMesh.buildReusing(new Revision(7, 2), shifted(input, 1e9), mesh,
                                                GROUND_LIMITS);
            require(built.report().status() == Status.READY &&
                        built.report().statistics().topologyReused(),
                    "explicit exact topology reuse");
            try (var moved = built.mesh().orElseThrow()) {
                require(moved.inspect(WIRE).origin().x() == 1e9 &&
                            moved.vertices(0, caps).values().equals(vertices.values()),
                        "double local topology at distant origin");
                mesh.close();
                require(moved.polygons(0, caps).values().equals(polygons.values()),
                        "resident closure independent");
            }
        }
    }
    private static void volumes() {
        for (var region : VolumeHost.Region.values()) {
            var calls = new AtomicInteger();
            var built = VolumeGeometry.build(
                WORLD, NavigationContextContract.VOLUME.domain(), (bounds, available) -> {
                    calls.incrementAndGet();
                    return new VolumeHost.Classification(Status.READY, region, 1);
                }, VOLUME_LIMITS);
            require(built.report().status() == Status.READY &&
                        built.report().statistics().classifications() == calls.get(),
                    "classification statistics");
            try (var volume = built.volume().orElseThrow()) {
                int before = calls.get();
                var info = volume.inspect(WIRE);
                require(info.revision().equals(WORLD) && info.localBounds().equals(BOUNDS) &&
                            info.maximumDepth() == 2 &&
                            info.fullyKnown() == (region != VolumeHost.Region.UNKNOWN &&
                                                  region != VolumeHost.Region.MIXED_UNKNOWN),
                        "known does not mean free");
                var found = volume.locate(new Vec3(1, 1, 1), QUERIES);
                var cell = found.cell().orElseThrow();
                var expected =
                    region == VolumeHost.Region.MIXED_UNKNOWN ? VolumeHost.Region.UNKNOWN : region;
                require(found.report().status() == Status.READY &&
                            found.report().detail() == VolumeGeometry.Detail.READY &&
                            cell.region() == expected && cell.leaf() &&
                            cell.reference().revision().equals(WORLD),
                        "native cell");
                require(volume.cell(cell.reference(), QUERIES).cell().orElseThrow().equals(cell),
                        "qualified lookup");
                var stale = volume.cell(
                    new VolumeGeometry.CellRef(new Revision(7, 2), cell.reference().value()),
                    QUERIES);
                require(stale.report().status() == Status.STALE && stale.report().work() == 0 &&
                            stale.report().detail() == VolumeGeometry.Detail.STALE &&
                            stale.cell().isEmpty(),
                        "stale cell rejected");
                require(volume.classify(BOUNDS, QUERIES).region().orElseThrow() == expected,
                        "native region classification");
                var saved = new AtomicReference<VolumeGeometry.Cell>();
                var count = new AtomicInteger();
                var report = volume.visit(BOUNDS, (value, available) -> {
                    saved.set(value);
                    count.incrementAndGet();
                    require(available > 0, "visitor grant");
                    return new VolumeGeometry.Visit(Status.READY, 1);
                }, QUERIES);
                require(report.status() == Status.READY && report.offeredCells() == count.get() &&
                            count.get() > 0 && saved.get().reference().revision().equals(WORLD),
                        "native visit/copied cell");
                var outside = volume.locate(new Vec3(9, 1, 1), QUERIES);
                require(outside.report().status() == Status.INVALID &&
                            outside.report().detail() == VolumeGeometry.Detail.OUTSIDE &&
                            outside.cell().isEmpty(),
                        "outside has no cell");
                require(calls.get() == before, "queries never reclassify");
            }
        }
    }
    private static void resources() {
        var successful = mesh(GROUND_LIMITS);
        var g = successful.report();
        successful.mesh().orElseThrow().close();
        var exact = new GroundMesh.Limits(g.work(), 4096, 1 << 22, 1 << 20, 1024, g.wireBytes());
        var repeated = mesh(exact);
        require(repeated.report().status() == Status.READY, "mesh exact work/wire");
        repeated.mesh().orElseThrow().close();
        var shortWork =
            mesh(new GroundMesh.Limits(g.work() - 1, 4096, 1 << 22, 1 << 20, 1024, g.wireBytes()));
        require(shortWork.report().status() == Status.WORK_LIMIT && shortWork.mesh().isEmpty(),
                "mesh work cap");
        var shortWire =
            mesh(new GroundMesh.Limits(WORK, 4096, 1 << 22, 1 << 20, 1024, g.wireBytes() - 1));
        require(shortWire.report().status() == Status.MEMORY_LIMIT && shortWire.mesh().isEmpty(),
                "mesh wire cap");
        var noConversion = mesh(new GroundMesh.Limits(WORK, 0, 1 << 22, 1 << 20, 1024, WIRE));
        require(noConversion.report().status() == Status.MEMORY_LIMIT &&
                    noConversion.mesh().isEmpty(),
                "native conversion cap");
        try (var mesh = mesh()) {
            require(mesh.vertices(0, new GroundMesh.PageLimits(1, 0, WIRE)).status() ==
                        Status.WORK_LIMIT,
                    "page work");
            var page = mesh.vertices(0, new GroundMesh.PageLimits(1, 1, WIRE));
            require(mesh.vertices(0, new GroundMesh.PageLimits(1, 1, page.wireBytes())).status() ==
                        Status.READY,
                    "page exact wire");
            var refused = mesh.vertices(0, new GroundMesh.PageLimits(1, 1, page.wireBytes() - 1));
            require(refused.status() == Status.MEMORY_LIMIT && refused.values().isEmpty(),
                    "page atomic wire refusal");
            geometryRefused(Status.MEMORY_LIMIT, () -> mesh.inspect(0));
        }
        var reasons =
            List.of(VolumeGeometry.Detail.WORK_LIMIT, VolumeGeometry.Detail.TEMPORARY_MEMORY_LIMIT,
                    VolumeGeometry.Detail.RETAINED_MEMORY_LIMIT, VolumeGeometry.Detail.CELL_LIMIT);
        for (int i = 0; i < 4; ++i) {
            var caps = new VolumeGeometry.Limits(i == 0 ? 0 : WORK, i == 1 ? 0 : 1 << 20,
                                                 i == 2 ? 0 : 1 << 20, i == 3 ? 0 : 1024, WIRE);
            var fail = volume(VolumeHost.Region.MIXED, caps);
            require(fail.report().status() == (i == 0 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT) &&
                        fail.report().detail() == reasons.get(i) && fail.volume().isEmpty(),
                    "typed native build refusal " + i);
        }
        var marker = new IllegalStateException("classifier marker");
        var broken = VolumeGeometry.build(WORLD, NavigationContextContract.VOLUME.domain(),
                                          (box, available) -> { throw marker; }, VOLUME_LIMITS);
        require(broken.report().status() == Status.CALLBACK_FAILURE &&
                    broken.report().failure().orElseThrow() == marker && broken.volume().isEmpty(),
                "classifier cause retained");
        try (var volume = volume()) {
            var found = volume.locate(new Vec3(1, 1, 1), QUERIES);
            var exactQuery = new VolumeGeometry.QueryLimits(
                found.report().work(), QUERIES.scratchBytes(), found.report().wireBytes());
            require(volume.locate(new Vec3(1, 1, 1), exactQuery).report().status() == Status.READY,
                    "query exact grants");
            require(volume.locate(new Vec3(1, 1, 1),
                                  new VolumeGeometry.QueryLimits(0, QUERIES.scratchBytes(), WIRE))
                            .report()
                            .status() == Status.WORK_LIMIT,
                    "query zero work");
            var shortQuery = volume.locate(
                new Vec3(1, 1, 1), new VolumeGeometry.QueryLimits(WORK, QUERIES.scratchBytes(),
                                                                  found.report().wireBytes() - 1));
            require(shortQuery.report().status() == Status.MEMORY_LIMIT &&
                        shortQuery.cell().isEmpty(),
                    "query wire cap");
            for (var status : List.of(Status.CANCELLED, Status.WORK_LIMIT, Status.INVALID,
                                      Status.PLANNING)) {
                var result = volume.visit(
                    BOUNDS, (cell, available) -> new VolumeGeometry.Visit(status, 1), QUERIES);
                require(result.status() ==
                                (status == Status.CANCELLED || status == Status.WORK_LIMIT
                                     ? status : Status.CALLBACK_FAILURE) &&
                            result.detail() == VolumeGeometry.Detail.STOPPED &&
                            result.callbackStatus() == status && result.failure().isEmpty(),
                        "callback outcome " + status + " " + result);
            }
            var overdraw =
                volume.visit(BOUNDS,
                             (cell, available)
                                 -> new VolumeGeometry.Visit(Status.READY, available + 1),
                             QUERIES);
            require(overdraw.status() == Status.WORK_LIMIT &&
                        overdraw.detail() == VolumeGeometry.Detail.WORK_LIMIT &&
                        overdraw.callbackStatus() == Status.WORK_LIMIT,
                    "cooperative overdraw");
            var thrown = volume.visit(BOUNDS, (cell, available) -> { throw marker; }, QUERIES);
            require(thrown.status() == Status.CALLBACK_FAILURE &&
                        thrown.failure().orElseThrow() == marker,
                    "visitor cause retained");
            geometryRefused(Status.MEMORY_LIMIT, () -> volume.inspect(0));
        }
        var mixed = volume(VolumeHost.Region.MIXED, VOLUME_LIMITS);
        try (var volume = mixed.volume().orElseThrow()) {
            var found = volume.locate(new Vec3(1, 1, 1), QUERIES).cell().orElseThrow();
            var noScratch = new VolumeGeometry.QueryLimits(QUERIES.work(), 0, WIRE);
            var cell = volume.cell(found.reference(), noScratch);
            require(cell.report().status() == Status.MEMORY_LIMIT && cell.cell().isEmpty() &&
                        cell.report().detail() == VolumeGeometry.Detail.TEMPORARY_MEMORY_LIMIT,
                    "native cell scratch refusal");
            var classification = volume.classify(BOUNDS, noScratch);
            require(classification.report().status() == Status.MEMORY_LIMIT &&
                        classification.region().isEmpty(),
                    "native classification scratch refusal");
            var visits = new AtomicInteger();
            var visit = volume.visit(BOUNDS, (value, available) -> {
                visits.incrementAndGet();
                return new VolumeGeometry.Visit(Status.READY, 1);
            }, noScratch);
            require(visit.status() == Status.MEMORY_LIMIT && visits.get() == 0,
                    "visit refuses before host effect");
        }
        System.out.println("resource grants mesh work=" + g.work() + " wire=" + g.wireBytes());
    }
    private static void geometryRefused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Expected geometry refusal " + status);
        } catch (GeometryException error) {
            require(error.status() == status, "geometry refusal " + error.status());
        }
    }
    private static void closed(Runnable action) {
        try {
            action.run();
            throw new AssertionError("Closed geometry accepted");
        } catch (IllegalStateException expected) {
            require(!(expected instanceof GeometryException), "closed handle state");
        }
    }
    private static void wrongThread(Runnable action) throws InterruptedException {
        var failure = new AtomicReference<Throwable>();
        var thread = new Thread(() -> {
            try {
                action.run();
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        thread.start();
        thread.join();
        require(failure.get() instanceof GeometryException error &&
                    error.status() == Status.WRONG_THREAD,
                "owner thread enforced");
    }
    private static void ownership() throws Exception {
        var mesh = mesh();
        wrongThread(() -> mesh.inspect(WIRE));
        wrongThread(mesh::close);
        mesh.close();
        mesh.close();
        closed(() -> mesh.vertices(0, new GroundMesh.PageLimits(1, 1, WIRE)));
        var volume = volume();
        wrongThread(() -> volume.inspect(WIRE));
        wrongThread(volume::close);
        var checks = new AtomicInteger();
        var query = volume.visit(BOUNDS, (cell, available) -> {
            geometryRefused(Status.REENTRANT, volume::close);
            geometryRefused(Status.REENTRANT, () -> volume.locate(new Vec3(1, 1, 1), QUERIES));
            checks.incrementAndGet();
            return new VolumeGeometry.Visit(Status.READY, 1);
        }, QUERIES);
        require(query.status() == Status.READY && checks.get() > 0,
                "same owner callback guards restore");
        volume.close();
        volume.close();
        closed(() -> volume.inspect(WIRE));
        var other = volume();
        try {
            var built = VolumeGeometry.build(
                WORLD, NavigationContextContract.VOLUME.domain(), (box, available) -> {
                    var report = other.locate(new Vec3(1, 1, 1), QUERIES).report();
                    require(report.status() == Status.REENTRANT,
                            "global native fence across geometry handles");
                    return new VolumeHost.Classification(Status.READY, VolumeHost.Region.FREE, 1);
                }, VOLUME_LIMITS);
            require(built.report().status() == Status.READY,
                    "fence refusal does not poison outer build");
            built.volume().orElseThrow().close();
            require(other.inspect(WIRE).fullyKnown(), "independent owner remains open");
        } finally {
            other.close();
        }
    }
    private static AgentPlanRequest request(NavigationContext context,
                                            NavigationContextContract.Host host, boolean flying,
                                            NavigationProfile profile) {
        return context.agent(42, new AgentPlanRequest.Limits(4096))
            .usingProfile(profile)
            .in(NavigationContextContract.world(flying, host))
            .from(NavigationContextContract.initial(flying))
            .goal(NavigationContextContract.terminal(flying));
    }
    static void consume(NavigationContext context, NavigationContextContract.Host host,
                        boolean flying, boolean repair, NavigationProfile profile) {
        try (var request = request(context, host, flying, profile)) {
            var physical =
                new ExecutionDriver(42, WORLD, NavigationContextContract.initial(flying));
            if (repair) {
                request.planning(NavigationContextContract.world(flying, host));
                try (var session =
                         request.openSession(new AgentPlanRequest.SessionRevisions(
                                                 new Revision(23, 1), new Revision(24, 1), REQUEST),
                                             WORK)) {
                    NavigationContextContract.ready(session);
                    require(session.admit(new Revision(45, 1), WORK).committed(),
                            "resource session admitted");
                    NavigationContextContract.drive(session.execution(), physical);
                }
            } else {
                try (var plan = request.open(REQUEST, WORK)) {
                    NavigationContextContract.ready(plan);
                    NavigationContextContract.drive(plan.admit(new Revision(45, 1)), physical);
                }
            }
        }
    }
    private static void consumers() {
        for (boolean custom : new boolean[] {false, true}) {
            var factory = new DelegatingSearchFixture();
            try (var registry =
                     custom ? SearchRegistry
                                  .create(new SearchRegistry.Limits(1, 256, 10000, 8192, 65536, 4),
                                          new SearchRegistry.DelegationLimits(1, 1, 128))
                                  .registry()
                                  .orElseThrow()
                            : null) {
                if (registry != null)
                    require(registry.add("host.geometry", factory).status() == Status.READY,
                            "custom registry");
                for (boolean flying : new boolean[] {false, true}) {
                    var host1 = new NavigationContextContract.Host();
                    var host2 = new NavigationContextContract.Host();
                    var mesh = flying ? null : mesh();
                    var volume = flying ? volume() : null;
                    try {
                        try (
                            var first =
                                flying ? NavigationContext.volume(
                                             volume, NavigationContextContract.VOLUME.variants(),
                                             NavigationContextContract.VOLUME.source(),
                                             NavigationContextContract.LIMITS, registry, null)
                                       : NavigationContext.ground(
                                             mesh, NavigationContextContract.GROUND.source(), host1,
                                             NavigationContextContract.LIMITS, registry, null);
                            var second =
                                flying ? NavigationContext.volume(
                                             volume, NavigationContextContract.VOLUME.variants(),
                                             NavigationContextContract.VOLUME.source(),
                                             NavigationContextContract.LIMITS, registry, null)
                                       : NavigationContext.ground(
                                             mesh, NavigationContextContract.GROUND.source(), host2,
                                             NavigationContextContract.LIMITS, registry, null);
                            var builder = NavigationContextContract.profileBuilder(
                                flying, custom ? NavigationContextContract.chainSettings(
                                                     WORK, 65536, 3, 65536)
                                               : null)) {
                            if (custom)
                                builder.routing()
                                    .search("host.geometry", new Search(1024, 2048, 1 << 22))
                                    .end();
                            builder.repair(new RepairSettings(
                                new Revision(202, 1), IncrementalStrategy.LPA_STAR, 1 << 20, 128));
                            try (var profile =
                                     custom ? builder.resolve(new Revision(201, 1))
                                            : builder.resolve(new Revision(200, 1),
                                                              new Revision(201, 1),
                                                              new NavigationProfile.SetupLimits(
                                                                  WORK, 8192, 1, 64, 8192, 8192))) {
                                if (flying)
                                    volume.close();
                                else
                                    mesh.close();
                                require(first.report().geometryRetainedBytes() ==
                                            second.report().geometryRetainedBytes(),
                                        "same accessible payload counters");
                                for (boolean repair : new boolean[] {false, true}) {
                                    consume(first, host1, flying, repair, profile);
                                    consume(second, host2, flying, repair, profile);
                                }
                                host1.validation = Status.COLLISION;
                                try (var request = request(first, host1, flying, profile);
                                     var plan = request.open(REQUEST, WORK)) {
                                    var result = plan.report();
                                    for (int i = 0; i < 10000 && result.status() == Status.PLANNING;
                                         ++i)
                                        result = plan.advance(64);
                                    require(result.status() == Status.NO_PATH,
                                            "physical validation still refuses");
                                }
                                require(
                                    host2.validations > 0 &&
                                        (flying ? host1.classifications + host2.classifications == 0
                                                : host1.samples > 0 && host2.samples > 0),
                                    "source/sampler isolation without rebuild");
                            }
                        }
                    } finally {
                        if (flying)
                            volume.close();
                        else
                            mesh.close();
                    }
                }
                if (custom)
                    require(factory.created > 0 && factory.created == factory.closed,
                            "custom factory used and retired");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "topology" -> topology();
        case "volume" -> volumes();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "consumers" -> consumers();
        default -> throw new AssertionError("Unknown geometry category");
        }
        System.out.println("PASS geometry Java " + category);
    }
}
