// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry.Cell;
import rgn.geometry.volume.VolumeGeometry.CellRef;
import rgn.geometry.volume.VolumeGeometry.Detail;
import rgn.geometry.volume.VolumeGeometry.Visit;
import rgn.internal.jni.geometry.volume.NativeVolume;
import rgn.internal.jni.geometry.volume.NativeVolume.Limits;
import rgn.internal.jni.geometry.volume.NativeVolume.QueryLimits;
import rgn.internal.runtime.NativeLibrary;
import rgn.navigation.volume.VolumeHost.Classification;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual owned tree and native queries; no C handles or test-only native factories. */
public final class JniVolumeContract {
    private static final long BYTES = 1 << 20, WORK = 1000000;
    private static final Revision REVISION = new Revision(Long.MIN_VALUE + 7, 9);
    private static final Bounds BOX = box(-2, -2, -2, 2, 2, 2);
    private static final Domain DOMAIN = new Domain(new Vec3(1e12, -1e12, 1e12), BOX, 3);
    private static final Limits LIMITS = new Limits(WORK, BYTES, BYTES, 10000, BYTES);
    private static final QueryLimits QUERY = new QueryLimits(WORK, BYTES);
    private static final Classifier GEOMETRY = (bounds, available) -> {
        var low = bounds.minimum();
        var high = bounds.maximum();
        Region region;
        if (high.x() < -1.5 || low.x() > -0.5 || high.y() < -1 || low.y() > 1 || high.z() < -1 ||
            low.z() > 1)
            region = Region.FREE;
        else if (low.x() >= -1.5 && high.x() <= -0.5 && low.y() >= -1 && high.y() <= 1 &&
                 low.z() >= -1 && high.z() <= 1)
            region = Region.BLOCKED;
        else
            region = Region.MIXED;
        return new Classification(Status.READY, region, 1);
    };
    private static Bounds box(double x0, double y0, double z0, double x1, double y1, double z1) {
        return new Bounds(new Vec3(x0, y0, z0), new Vec3(x1, y1, z1));
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static NativeVolume build() {
        var result = NativeVolume.build(REVISION, DOMAIN, GEOMETRY, LIMITS);
        require(result.report().status() == Status.READY, "tree build " + result.report());
        return result.volume().orElseThrow();
    }
    private static void geometry() {
        try (var volume = build()) {
            var info = volume.inspect();
            require(info.revision().equals(REVISION) && info.origin().equals(DOMAIN.origin()) &&
                        info.localBounds().equals(BOX) && info.maximumDepth() == 3 &&
                        info.fullyKnown(),
                    "metadata/local frame");
            require(info.statistics().classifications() > 100 && info.statistics().branches() > 0 &&
                        info.statistics().blockedLeaves() > 0 &&
                        info.statistics().mixedLeaves() > 0,
                    "actual subdivided geometry");
            var free = volume.locate(new Vec3(1, 1, 1), QUERY);
            var blocked = volume.locate(new Vec3(-1.25, 0.25, 0.25), QUERY);
            require(free.cell().orElseThrow().region() == Region.FREE &&
                        blocked.cell().orElseThrow().region() == Region.BLOCKED,
                    "point lookup");
            var cell = volume.cell(blocked.cell().orElseThrow().reference(), QUERY);
            require(cell.cell().equals(blocked.cell()) && cell.report().status() == Status.READY,
                    "stable cell reproduction");
            require(volume.classify(box(0.25, 0.25, 0.25, 1.75, 1.75, 1.75), QUERY)
                            .region()
                            .orElseThrow() == Region.FREE,
                    "free closed query");
            require(volume.classify(BOX, QUERY).region().orElseThrow() == Region.MIXED,
                    "mixed stays conservative");
            List<Cell> leaves = new ArrayList<>();
            var report = volume.visit(BOX, (leaf, available) -> {
                leaves.add(leaf);
                return new Visit(Status.READY, 1);
            }, QUERY);
            require(report.status() == Status.READY && report.offeredCells() == leaves.size() &&
                        leaves.size() == info.statistics().leaves(),
                    "complete enumeration");
            for (var leaf : leaves)
                require(leaf.leaf() &&
                            volume.cell(leaf.reference(), QUERY).cell().orElseThrow().equals(leaf),
                        "all visited stable IDs");
            var touching = volume.visit(box(0, 0, 0, 0, 0, 0),
                                        (leaf, available) -> new Visit(Status.READY, 0), QUERY);
            require(touching.status() == Status.READY && touching.offeredCells() > 1,
                    "touching closed cells are included");
        }
        for (var region : Region.values()) {
            Classifier fixed = (bounds, available) -> new Classification(Status.READY, region, 0);
            try (
                var volume =
                    NativeVolume.build(REVISION, new Domain(DOMAIN.origin(), BOX, 0), fixed, LIMITS)
                        .volume()
                        .orElseThrow()) {
                var expected = region == Region.MIXED_UNKNOWN ? Region.UNKNOWN : region;
                require(volume.classify(BOX, QUERY).region().orElseThrow() == expected,
                        "unresolved region " + region);
                require(volume.inspect().fullyKnown() ==
                            (region != Region.UNKNOWN && region != Region.MIXED_UNKNOWN),
                        "knowledge is distinct from clearance");
            }
        }
        try (var volume =
                 NativeVolume
                     .build(REVISION, DOMAIN,
                            (bounds, available)
                                -> new Classification(
                                    Status.READY,
                                    bounds.minimum().x() >= 0 ? Region.FREE : Region.MIXED_UNKNOWN,
                                    0),
                            LIMITS)
                     .volume()
                     .orElseThrow()) {
            require(!volume.inspect().fullyKnown() &&
                        volume.locate(new Vec3(1, 1, 1), QUERY).cell().orElseThrow().region() ==
                            Region.FREE &&
                        volume.locate(new Vec3(-1, 1, 1), QUERY).cell().orElseThrow().region() ==
                            Region.UNKNOWN,
                    "partial knowledge refines without inventing clearance");
        }
    }
    private static void contracts() {
        require(
            NativeVolume.build(new Revision(0, 1), DOMAIN, GEOMETRY, LIMITS).report().status() ==
                Status.INVALID,
            "invalid source revision");
        require(NativeVolume
                        .build(REVISION, new Domain(DOMAIN.origin(), box(2, 0, 0, -2, 0, 0), 3),
                               GEOMETRY, LIMITS)
                        .report()
                        .status() == Status.INVALID,
                "unordered bounds");
        require(
            NativeVolume
                .build(REVISION, new Domain(new Vec3(Double.NaN, 0, 0), BOX, 3), GEOMETRY, LIMITS)
                .volume()
                .isEmpty(),
            "nonfinite origin");
        expect(IllegalArgumentException.class, () -> new Limits(-1, 0, 0, 0, 0));
        expect(NullPointerException.class,
               () -> NativeVolume.build(REVISION, DOMAIN, null, LIMITS));
        try (var volume = build()) {
            var stale = volume.cell(new CellRef(new Revision(REVISION.identity(), 10), 0),
                                    new QueryLimits(0, 0));
            require(stale.report().status() == Status.STALE && stale.report().work() == 0 &&
                        stale.cell().isEmpty(),
                    "revision refusal precedes work");
            for (long id : new long[] {-1, 0x100000000L, 0xffffffffL})
                require(volume.cell(new CellRef(REVISION, id), QUERY).report().status() ==
                            Status.INVALID,
                        "invalid uint32/absent ID " + id);
            require(volume.locate(DOMAIN.origin(), QUERY).report().detail() == Detail.OUTSIDE,
                    "no implicit local/world conversion");
            require(volume.locate(new Vec3(Double.NaN, 0, 0), QUERY).report().status() ==
                        Status.INVALID,
                    "invalid point");
            require(volume.classify(box(-3, -1, -1, 1, 1, 1), QUERY).report().detail() ==
                        Detail.OUTSIDE,
                    "query is never clipped");
            require(volume.classify(box(2, 0, 0, -2, 0, 0), QUERY).report().status() ==
                        Status.INVALID,
                    "invalid query bounds");
            require(volume.locate(new Vec3(2, 2, 2), QUERY).report().status() == Status.READY,
                    "closed domain boundary");
        }
    }
    private static void ownership() throws Exception {
        var original = build();
        var copiedInfo = original.inspect();
        var shared = original.share(BYTES);
        require(shared.report().work() == 0 &&
                    shared.report().statistics().equals(copiedInfo.statistics()),
                "share preserves build facts without repeating work");
        original.close();
        original.close();
        expect(IllegalStateException.class, original::inspect);
        try (var captured = shared.volume().orElseThrow()) {
            require(captured.inspect().equals(copiedInfo),
                    "actual native snapshot survives facade closure");
            AtomicReference<Throwable> error = new AtomicReference<>();
            var thread = Thread.ofPlatform().start(() -> {
                try {
                    captured.inspect();
                } catch (Throwable failure) {
                    error.set(failure);
                }
            });
            thread.join();
            require(error.get() instanceof WrongThreadException, "wrong thread");
            require(captured.locate(new Vec3(1, 1, 1), QUERY).report().status() == Status.READY,
                    "source remains usable after wrong thread");
        }
        AtomicReference<Throwable> error = new AtomicReference<>();
        var virtual = Thread.ofVirtual().start(() -> {
            try (var volume = build()) {
                Thread.sleep(1);
                require(volume.visit(BOX, (cell, available) -> new Visit(Status.READY, 0), QUERY)
                                .status() == Status.READY,
                        "virtual owner after suspension");
            } catch (Throwable failure) {
                error.set(failure);
            }
        });
        virtual.join();
        require(error.get() == null, "virtual thread " + error.get());
    }
    private static void resources() {
        var baseline = NativeVolume.build(REVISION, DOMAIN, GEOMETRY, LIMITS);
        var facts = baseline.report().statistics();
        var handle = baseline.report().handleBytes();
        try (var volume = baseline.volume().orElseThrow()) {
            var exact = new Limits(baseline.report().work(), facts.peakTemporaryBytes(),
                                   facts.peakRetainedBytes(), facts.cells(), handle);
            try (var admitted =
                     NativeVolume.build(REVISION, DOMAIN, GEOMETRY, exact).volume().orElseThrow()) {
                require(admitted.inspect().statistics().equals(facts),
                        "exact measured build limits");
            }
            List<Limits> reduced =
                List.of(new Limits(exact.work() - 1, BYTES, BYTES, 10000, handle),
                        new Limits(WORK, exact.temporaryBytes() - 1, BYTES, 10000, handle),
                        new Limits(WORK, BYTES, exact.retainedBytes() - 1, 10000, handle),
                        new Limits(WORK, BYTES, BYTES, exact.cells() - 1, handle),
                        new Limits(WORK, BYTES, BYTES, 10000, handle - 1));
            for (var limit : reduced) {
                var refused = NativeVolume.build(REVISION, DOMAIN, GEOMETRY, limit);
                require(refused.volume().isEmpty() && refused.report().status() != Status.READY,
                        "reduced native resource " + limit);
            }
            AtomicInteger callbacks = new AtomicInteger();
            var preflight = NativeVolume.build(REVISION, DOMAIN, (bounds, available) -> {
                callbacks.incrementAndGet();
                throw new AssertionError("quota preflight");
            }, new Limits(WORK, BYTES, BYTES, 10000, 0));
            require(preflight.report().status() == Status.MEMORY_LIMIT &&
                        preflight.report().work() == 0 && callbacks.get() == 0,
                    "peer cap before callback/work");
            require(volume.share(handle - 1).volume().isEmpty(), "share peer cap");
            var located = volume.locate(new Vec3(-1.25, 0.25, 0.25), QUERY);
            require(volume
                        .locate(new Vec3(-1.25, 0.25, 0.25),
                                new QueryLimits(located.report().work(), 0))
                        .cell()
                        .equals(located.cell()),
                    "locate uses no dynamic scratch");
            var reference = located.cell().orElseThrow().reference();
            var cell = volume.cell(reference, QUERY);
            require(volume
                        .cell(reference, new QueryLimits(cell.report().work(),
                                                         cell.report().peakTemporaryBytes()))
                        .cell()
                        .equals(cell.cell()),
                    "cell exact limits");
            require(volume.cell(reference, new QueryLimits(cell.report().work() - 1, BYTES))
                            .report()
                            .status() == Status.WORK_LIMIT,
                    "cell work refusal");
            require(volume.cell(reference,
                                new QueryLimits(WORK, cell.report().peakTemporaryBytes() - 1))
                            .report()
                            .status() == Status.MEMORY_LIMIT,
                    "cell scratch refusal");
            var visited =
                volume.visit(BOX, (cellValue, available) -> new Visit(Status.READY, 0), QUERY);
            var query = new QueryLimits(visited.work(), visited.peakTemporaryBytes());
            require(volume.visit(BOX, (cellValue, available) -> new Visit(Status.READY, 0), query)
                            .status() == Status.READY,
                    "visit exact limits");
            require(volume.visit(BOX,
                                 (cellValue, available)
                                     -> new Visit(Status.READY, 0),
                                 new QueryLimits(visited.work() - 1, BYTES))
                            .status() == Status.WORK_LIMIT,
                    "visit work limit");
            require(volume.classify(BOX, new QueryLimits(0, BYTES)).report().status() ==
                        Status.WORK_LIMIT,
                    "classify work limit");
        }
    }
    private static void callbacks() {
        var cause = new IllegalArgumentException("original host failure");
        var failed =
            NativeVolume.build(REVISION, DOMAIN, (bounds, available) -> { throw cause; }, LIMITS);
        require(failed.report().status() == Status.CALLBACK_FAILURE && failed.volume().isEmpty() &&
                    failed.report().failure().orElseThrow() == cause,
                "original classifier cause");
        var stale = NativeVolume.build(
            REVISION, DOMAIN,
            (bounds, available) -> new Classification(Status.STALE, null, 0), LIMITS);
        require(stale.report().status() == Status.STALE && stale.report().failure().isEmpty(),
                "explicit native classifier refusal");
        for (long debit : new long[] {-1, WORK + 1}) {
            var refused =
                NativeVolume.build(REVISION, DOMAIN,
                                   (bounds, available)
                                       -> new Classification(Status.READY, Region.FREE, debit),
                                   LIMITS);
            require(refused.volume().isEmpty() &&
                        refused.report().status() ==
                            (debit < 0 ? Status.CALLBACK_FAILURE : Status.WORK_LIMIT),
                    "classifier work debit");
        }
        var exhausted = NativeVolume.build(
            REVISION, DOMAIN,
            (bounds, available) -> new Classification(Status.READY, null, available + 1), LIMITS);
        require(exhausted.report().status() == Status.WORK_LIMIT &&
                    exhausted.report().failure().isEmpty(),
                "work refusal precedes unused malformed region");
        var nullResult = NativeVolume.build(REVISION, DOMAIN, (bounds, available) -> null, LIMITS);
        require(nullResult.report().status() == Status.CALLBACK_FAILURE &&
                    nullResult.report().failure().orElseThrow() instanceof NullPointerException,
                "null callback result is preserved");
        try (var volume = build()) {
            AtomicInteger offers = new AtomicInteger();
            var cancelled = volume.visit(BOX, (cell, available) -> {
                offers.incrementAndGet();
                require(cell.bounds().center() != null, "pure geometry inside callback");
                return new Visit(Status.CANCELLED, 0);
            }, QUERY);
            require(cancelled.status() == Status.CANCELLED && offers.get() == 1 &&
                        cancelled.callbackStatus() == Status.CANCELLED,
                    "immediate cancellation");
            var thrown = volume.visit(BOX, (cell, available) -> { throw cause; }, QUERY);
            require(thrown.status() == Status.CALLBACK_FAILURE &&
                        thrown.failure().orElseThrow() == cause,
                    "original visitor cause");
            var missingVisit = volume.visit(BOX, (cell, available) -> null, QUERY);
            require(missingVisit.status() == Status.CALLBACK_FAILURE &&
                        missingVisit.failure().orElseThrow() instanceof NullPointerException,
                    "null visitor result is preserved");
            var reentry = volume.visit(BOX, (cell, available) -> {
                volume.close();
                return new Visit(Status.READY, 0);
            }, QUERY);
            require(reentry.status() == Status.CALLBACK_FAILURE &&
                        reentry.failure().orElseThrow() instanceof IllegalStateException,
                    "reentrant owner close rejected");
            var independent = NativeVolume.build(REVISION, DOMAIN, (bounds, available) -> {
                volume.inspect();
                return new Classification(Status.READY, Region.FREE, 0);
            }, LIMITS);
            require(independent.report().status() == Status.CALLBACK_FAILURE &&
                        independent.report().failure().orElseThrow() instanceof
                            IllegalStateException,
                    "cross-owner reentry rejected");
            require(volume.visit(BOX,
                                 (cell, available) -> new Visit(Status.READY, available + 1), QUERY)
                            .status() == Status.WORK_LIMIT,
                    "no implicit callback grant growth");
            require(volume.visit(BOX, (cell, available) -> new Visit(Status.READY, -1), QUERY)
                            .status() == Status.CALLBACK_FAILURE,
                    "negative callback debit");
            var refusal = volume.visit(BOX, (cell, available) -> new Visit(Status.STALE, 0), QUERY);
            require(refusal.status() == Status.CALLBACK_FAILURE &&
                        refusal.callbackStatus() == Status.STALE,
                    "visitor refusal keeps its diagnostic");
            require(volume.locate(new Vec3(1, 1, 1), QUERY).report().status() == Status.READY,
                    "owner reusable after callback failures");
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "geometry" -> geometry();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "callbacks" -> callbacks();
        default -> throw new IllegalArgumentException("Unknown volume category");
        }
        System.out.println("JNI volume " + args[1] + ": passed");
    }
}
