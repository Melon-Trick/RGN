// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.UnaryOperator;
import rgn.geometry.Bounds;
import rgn.geometry.GeometryException;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry;
import rgn.geometry.volume.VolumeGeometry.Cell;
import rgn.geometry.volume.VolumeGeometry.CellRef;
import rgn.geometry.volume.VolumeGeometry.Detail;
import rgn.geometry.volume.VolumeGeometry.Info;
import rgn.geometry.volume.VolumeProvider;
import rgn.internal.jni.geometry.volume.NativeVolume;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.context.NativeComposition;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.State;
import rgn.navigation.context.NavigationContext.VolumeSource;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.context.NavigationSourceComposition.Limits;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Real non-SVO Volume implementation consumed by native queries and native physical plans. */
public final class JniExternalVolumeContract {
    private static final long BYTES = 1 << 20, WORK = 1000000;
    private static final Revision REVISION = new Revision(7, 2);
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0);
    private static final Bounds BOX = new Bounds(new Vec3(-4, -4, -4), new Vec3(4, 4, 4));
    private static final NativeVolume.ExternalLimits ATTACH =
        new NativeVolume.ExternalLimits(BYTES, BYTES, BYTES);
    private static final NativeVolume.QueryLimits QUERY = new NativeVolume.QueryLimits(WORK, BYTES);
    private static final NativeContext.Limits CAPTURE =
        new NativeContext.Limits(16, 16, 16, BYTES, BYTES, WORK, BYTES);
    private static void require(boolean value, String text) {
        if (!value)
            throw new AssertionError(text);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static class Host implements VolumeProvider {
        final ExternalVolumeFixture data;
        long revisions;
        QueryContext expired;
        Sink expiredSink;
        Error fatal;
        boolean wrongId, unknown, polluted;
        UnaryOperator<Cell> offeredCell;
        Host() { this(true, ZERO); }
        Host(boolean known, Vec3 origin) {
            data = new ExternalVolumeFixture(
                REVISION, new VolumeRequest.Domain(origin, BOX, 3), known);
        }
        Info metadata() { return data.metadata(); }
        @Override
        public Revision revision() {
            revisions++;
            return data.revision();
        }
        private void begin(QueryContext context) {
            expired = context;
            if (fatal != null)
                throw fatal;
        }
        @Override
        public CellResult locate(Vec3 local, QueryContext context) {
            begin(context);
            var result = data.locate(local, context);
            if (polluted)
                return polluted();
            if (unknown && result.cell().isPresent()) {
                var cell = result.cell().orElseThrow();
                return new CellResult(
                    Detail.READY,
                    Optional.of(new Cell(cell.reference(), cell.bounds(), Region.UNKNOWN,
                                         cell.depth(), cell.leaf())),
                    result.visitedCells());
            }
            return result;
        }
        @SuppressWarnings({"rawtypes", "unchecked"})
        private CellResult polluted() {
            return new CellResult(Detail.READY, (Optional)Optional.of("not a Cell"), 1);
        }
        @Override
        public CellResult cell(long id, QueryContext context) {
            begin(context);
            return data.cell(wrongId ? 17 : id, context);
        }
        @Override
        public RegionResult classify(Bounds local, QueryContext context) {
            begin(context);
            return data.classify(local, context);
        }
        @Override
        public VisitResult visit(Bounds local, Sink sink, QueryContext context) {
            begin(context);
            expiredSink = sink;
            if (offeredCell != null)
                return data.visit(local, cell -> sink.offer(offeredCell.apply(cell)), context);
            return data.visit(local, sink, context);
        }
    }
    private static NativeVolume attached(Host host) {
        var result = NativeVolume.attach(host.metadata(), host, ATTACH);
        require(result.report().status() == Status.READY, "attach " + result.report());
        return result.volume().orElseThrow();
    }
    private static Info metadata(Host host, Revision revision, Vec3 origin, Bounds bounds,
                                 int depth, VolumeGeometry.Statistics stats,
                                 VolumeGeometry.StorageKind kind, long bytes) {
        return new Info(revision, origin, bounds, depth, true, stats, kind, bytes);
    }
    private static void geometry() {
        var host = new Host(true, new Vec3(1e12, -1e12, 1e12));
        try (var volume = attached(host)) {
            var info = volume.inspect();
            require(info.storageKind() == VolumeGeometry.StorageKind.EXTERNAL &&
                        info.declaredExternalBytes() == 12345 &&
                        info.origin().equals(host.metadata().origin()) &&
                        info.statistics().cells() == 3 && info.statistics().retainedBytes() == 0 &&
                        info.statistics().controlBytes() == NativeVolume.externalControlBytes(),
                    "external declarations separated from actual control");
            var located = volume.locate(new Vec3(-2, 0, 0), QUERY);
            require(located.report().status() == Status.READY &&
                        located.cell().orElseThrow().reference().value() == 17,
                    "local coordinate and non-ordinal host ID");
            var cell = volume.cell(new CellRef(REVISION, 4097), QUERY);
            require(cell.report().status() == Status.READY &&
                        cell.cell().orElseThrow().reference().value() == 4097,
                    "exact host cell lookup");
            require(volume.classify(BOX, QUERY).region().orElseThrow() == Region.FREE,
                    "whole closed region classification");
            var leaves = new ArrayList<Cell>();
            var visited = volume.visit(BOX, (value, available) -> {
                leaves.add(value);
                return new VolumeGeometry.Visit(Status.READY, 0);
            }, QUERY);
            require(visited.status() == Status.READY && visited.offeredCells() == 3 &&
                        leaves.equals(host.data.cells),
                    "complete direct visit");
            long boundary =
                volume
                    .visit(new Bounds(new Vec3(-2, 0, 0), new Vec3(-2, 1, 1)),
                           (value, available) -> new VolumeGeometry.Visit(Status.READY, 0), QUERY)
                    .offeredCells();
            require(boundary == 2, "both closed leaves touching a boundary");
        }
        try (var unknown = attached(new Host(false, ZERO))) {
            require(!unknown.inspect().fullyKnown() &&
                        unknown.classify(BOX, QUERY).region().orElseThrow() == Region.UNKNOWN,
                    "unavailable data never becomes free");
        }
    }
    private static void contracts() {
        var host = new Host();
        var source = host.metadata();
        var stats = source.statistics();
        var invalidStats =
            new VolumeGeometry.Statistics(1, 0, 3, 0, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 1);
        for (var bad : List.of(
                 metadata(host, new Revision(0, 1), ZERO, BOX, 3, stats, source.storageKind(), 0),
                 metadata(host, REVISION, new Vec3(Double.NaN, 0, 0), BOX, 3, stats,
                          source.storageKind(), 0),
                 metadata(host, REVISION, ZERO, new Bounds(ZERO, ZERO), 3, stats,
                          source.storageKind(), 0),
                 metadata(host, REVISION, ZERO, BOX, 0, stats, source.storageKind(), 0),
                 metadata(host, REVISION, ZERO, BOX, 3, invalidStats, source.storageKind(), 0),
                 metadata(host, REVISION, ZERO, BOX, 3, stats, VolumeGeometry.StorageKind.NATIVE,
                          0),
                 metadata(host, REVISION, ZERO, BOX, 3, stats, source.storageKind(), -1))) {
            var result = NativeVolume.attach(bad, host, ATTACH);
            require(result.report().status() == Status.INVALID && result.volume().isEmpty(),
                    "invalid metadata refused " + result.report());
        }
        require(host.revisions == 0, "invalid descriptors before host callback");
        try (var volume = attached(host)) {
            long before = host.data.calls;
            require(volume.locate(new Vec3(8, 0, 0), QUERY).report().detail() == Detail.OUTSIDE &&
                        host.data.calls == before,
                    "outside preflight");
            require(volume.cell(new CellRef(new Revision(9, 1), 17), QUERY).report().status() ==
                            Status.STALE &&
                        volume.cell(new CellRef(REVISION, 1L << 32), QUERY).report().status() ==
                            Status.INVALID,
                    "provenance and uint32 range");
            host.wrongId = true;
            require(volume.cell(new CellRef(REVISION, 203), QUERY).report().status() ==
                        Status.INVALID,
                    "lookup result must use requested ID");
            host.wrongId = false;
            host.data.absent = true;
            require(volume.locate(ZERO, QUERY).report().status() == Status.INVALID &&
                        volume.classify(BOX, QUERY).report().status() == Status.INVALID,
                    "READY requires data");
            host.data.absent = false;
            host.data.invalidCell = true;
            require(volume.locate(ZERO, QUERY).report().status() == Status.INVALID,
                    "returned cell revision");
            host.data.invalidCell = false;
            host.unknown = true;
            require(volume.locate(ZERO, QUERY).report().status() == Status.INVALID,
                    "known metadata excludes unknown cell");
            host.unknown = false;
            host.data.wrongRegionBranch = true;
            require(volume.classify(BOX, QUERY).report().status() == Status.INVALID,
                    "failure cannot publish a region");
            host.data.wrongRegionBranch = false;
            host.polluted = true;
            var malformed = volume.locate(ZERO, QUERY);
            require(malformed.report().status() == Status.CALLBACK_FAILURE &&
                        malformed.report().failure().orElseThrow() instanceof ClassCastException,
                    "erased optional type is checked safely");
            var rejectedOffers = List.<UnaryOperator<Cell>>of(
                cell -> new Cell(new CellRef(new Revision(7, 99), cell.reference().value()),
                                 cell.bounds(), cell.region(), cell.depth(), cell.leaf()),
                cell -> new Cell(cell.reference(), cell.bounds(), cell.region(),
                                 source.maximumDepth() + 1, cell.leaf()),
                cell -> new Cell(cell.reference(), new Bounds(new Vec3(5, 5, 5), new Vec3(6, 6, 6)),
                                 cell.region(), cell.depth(), cell.leaf()));
            for (var rejected : rejectedOffers) {
                host.offeredCell = rejected;
                var visit = volume.visit(BOX, (cell, remaining) -> {
                    throw new AssertionError("Malformed provider cell reached the visitor");
                }, QUERY);
                require(visit.status() == Status.INVALID && visit.offeredCells() == 0 &&
                            visit.failure().isEmpty(),
                        "invalid provider offer refused before publication: " + visit);
            }
        }
    }
    private static void ownership() throws Exception {
        var host = new Host();
        host.data.scratchBytes = 32;
        var source = attached(host);
        var shared = source.share(BYTES).volume().orElseThrow();
        source.close();
        try (shared) {
            require(shared.locate(ZERO, QUERY).report().status() == Status.READY,
                    "actual native owner after source facade closed");
            expect(IllegalStateException.class, () -> host.expired.remainingWork());
            expect(IllegalStateException.class,
                   () -> host.data.scratch.get(ValueLayout.JAVA_LONG, 0));
            shared.visit(BOX,
                         (cell, available) -> new VolumeGeometry.Visit(Status.READY, 0), QUERY);
            expect(IllegalStateException.class,
                   () -> host.expiredSink.offer(host.data.cells.getFirst()));
            var thrown = new AtomicReference<Throwable>();
            Thread thread = new Thread(() -> {
                try {
                    shared.inspect();
                } catch (Throwable error) {
                    thrown.set(error);
                }
            });
            thread.start();
            thread.join();
            require(thrown.get() instanceof WrongThreadException, "owner thread confinement");
        }
        var failure = new AtomicReference<Throwable>();
        Thread virtual = Thread.ofVirtual().start(() -> {
            try (var volume = attached(new Host())) {
                Thread.sleep(1);
                require(volume.locate(ZERO, QUERY).report().status() == Status.READY,
                        "virtual Thread identity after suspension");
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        virtual.join();
        require(failure.get() == null, "virtual owner " + failure.get());
    }
    private static void resources() {
        var host = new Host();
        long peer;
        var baselineOwner = NativeVolume.attach(host.metadata(), host, ATTACH);
        peer = baselineOwner.report().handleBytes();
        baselineOwner.volume().orElseThrow().close();
        try (var volume = NativeVolume
                              .attach(host.metadata(), host,
                                      new NativeVolume.ExternalLimits(
                                          NativeVolume.externalControlBytes(), 0, peer))
                              .volume()
                              .orElseThrow()) {
            require(volume.locate(ZERO, new NativeVolume.QueryLimits(2, 0)).report().status() ==
                        Status.READY,
                    "exact operation plus host credit, zero scratch");
            require(volume.locate(ZERO, new NativeVolume.QueryLimits(1, 0)).report().status() ==
                        Status.WORK_LIMIT,
                    "reduced work stays refused");
        }
        long before = host.revisions;
        for (var limits : List.of(new NativeVolume.ExternalLimits(
                                      NativeVolume.externalControlBytes() - 1, BYTES, peer),
                                  new NativeVolume.ExternalLimits(BYTES, BYTES, peer - 1)))
            require(NativeVolume.attach(host.metadata(), host, limits).report().status() ==
                        Status.MEMORY_LIMIT,
                    "control preflight");
        require(host.revisions == before, "no callback under control refusal");
        host.data.scratchBytes = 32;
        try (var volume = attached(host)) {
            var baseline = volume.locate(ZERO, QUERY);
            long peak = baseline.report().peakTemporaryBytes();
            require(peak > 32 && baseline.report().status() == Status.READY,
                    "actual scratch incl metadata");
            require(
                volume.locate(ZERO, new NativeVolume.QueryLimits(WORK, peak)).report().status() ==
                    Status.READY,
                "exact measured scratch");
            var refused = volume.locate(ZERO, new NativeVolume.QueryLimits(WORK, peak - 1));
            require(refused.report().status() == Status.MEMORY_LIMIT &&
                        refused.report().failure().isEmpty(),
                    "locate respects caller scratch as well as provider cap");
        }
        try (var volume = NativeVolume
                              .attach(host.metadata(), host,
                                      new NativeVolume.ExternalLimits(BYTES, 0, BYTES))
                              .volume()
                              .orElseThrow()) {
            require(volume.locate(ZERO, QUERY).report().status() == Status.MEMORY_LIMIT,
                    "provider scratch cap");
        }
    }
    static NativeContext context(NativeVolume volume, boolean composed) {
        try (var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow()) {
            var variants = List.of(new Variant(VELOCITY, 8));
            var source = new VolumeSource(BYTES, BYTES, 1000);
            var build = composed
                            ? NativeContext.composition(
                                  new NativeComposition.Input(
                                      Optional.empty(),
                                      Optional.of(new NativeComposition.Volume(
                                          volume, variants, source, ZERO, Optional.empty(),
                                          List.of("host.motion"))),
                                      List.of(), List.of(), Domain.VOLUME, Domain.VOLUME,
                                      new Limits(16, 16, 16, 4096, BYTES, BYTES)),
                                  registries, CAPTURE)
                            : NativeContext.volume(volume, variants, source, registries, CAPTURE);
            require(build.report().status() == Status.READY, "context " + build.report());
            return build.context().orElseThrow();
        }
    }
    private static State state(double x) {
        return new State(new Vec3(x, 0, 0), VELOCITY, OptionalLong.empty(), 8);
    }
    private static void consumers() {
        for (boolean composed : List.of(false, true)) {
            var host = new Host();
            var volume = attached(host);
            try (var context = context(volume, composed);
                 var profile = JniContextContract.profile("rgn.astar");
                 var request = context.agent(Long.MIN_VALUE + 42, BYTES).request().orElseThrow()) {
                volume.close();
                request.usingProfile(profile);
                request.in(new JniContextContract.World());
                request.from(NativeAgentRequest.Domain.VOLUME, state(0))
                    .goal(NativeAgentRequest.Domain.VOLUME, state(2));
                var built =
                    request.open(new Revision(17, 1), new NativePlan.Limits(WORK, BYTES, BYTES));
                require(built.report().status() == Status.READY, "physical open " + built.report());
                try (var plan = built.plan().orElseThrow()) {
                    for (int i = 0; i < 100 && plan.report().snapshot().orElseThrow().phase() ==
                                                   NativePlan.Phase.PLANNING;
                         ++i)
                        plan.advance(16);
                    require(plan.report().snapshot().orElseThrow().phase() ==
                                    NativePlan.Phase.READY &&
                                plan.sequence().orElseThrow().terminal().equals(state(2)) &&
                                host.data.calls > 0,
                            "actual native source/physical sequence after source close");
                }
            } finally {
                volume.close();
            }
        }
        var mixed = new Host();
        try (var volume = attached(mixed)) {
            JniCompositionContract.verifyExternalVolume(volume);
            require(mixed.data.calls > 0, "mixed plan uses actual external provider");
        }
        var host = new Host();
        try (var volume = attached(host)) {
            var error = new IllegalArgumentException("original provider cause");
            host.data.error = error;
            require(volume.locate(ZERO, QUERY).report().failure().orElseThrow() == error &&
                        volume.classify(BOX, QUERY).report().failure().orElseThrow() == error,
                    "cell/region reports own first cause after complete publication");
            host.data.error = null;
            host.fatal = new OutOfMemoryError("actual host OOME");
            require(volume.locate(ZERO, QUERY).report().failure().orElseThrow() == host.fatal,
                    "host OOME preserved");
            host.fatal = null;
            host.data.current = new Revision(7, 3);
            require(volume.locate(ZERO, QUERY).report().status() == Status.STALE &&
                        volume.share(BYTES).report().status() == Status.STALE,
                    "stale owner");
            try {
                volume.inspect();
                throw new AssertionError("stale inspect");
            } catch (GeometryException refusal) {
                require(refusal.status() == Status.STALE, "typed inspect refusal");
            }
            host.data.current = REVISION;
            host.data.ignoreStop = true;
            int[] offered = {0};
            var stopped = volume.visit(BOX, (cell, available) -> {
                offered[0]++;
                return new VolumeGeometry.Visit(Status.CANCELLED, 0);
            }, QUERY);
            require(stopped.status() == Status.CANCELLED && offered[0] == 1 &&
                        stopped.offeredCells() == 1,
                    "sink stop latched despite host ignoring it");
            host.data.duringQuery = volume::inspect;
            require(volume.locate(ZERO, QUERY).report().failure().orElseThrow() instanceof
                        IllegalStateException,
                    "owner reentry rejected");
            host.data.duringQuery = () -> host.data.current = new Revision(7, 4);
            require(volume.locate(ZERO, QUERY).report().status() == Status.STALE,
                    "revision change during callback refuses publication");
            host.data.current = REVISION;
            host.data.duringQuery = null;
            host.data.ignoreStop = false;
            var nested = volume.visit(BOX, (cell, available) -> {
                host.expiredSink.offer(cell);
                return new VolumeGeometry.Visit(Status.READY, 0);
            }, QUERY);
            require(nested.status() == Status.CALLBACK_FAILURE &&
                        nested.failure().orElseThrow() instanceof IllegalStateException,
                    "nested provider offer is rejected");
            host.data.duringQuery = null;
            require(volume.locate(ZERO, QUERY).report().status() == Status.READY,
                    "owner usable after refusal");
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "geometry" -> geometry();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException("Unknown external Volume category");
        }
        System.out.println("JNI external Volume " + category + ": passed");
    }
}
