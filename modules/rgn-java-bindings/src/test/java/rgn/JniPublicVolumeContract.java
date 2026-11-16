// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.GeometryException;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry;
import rgn.geometry.volume.VolumeProvider;
import rgn.support.QueryContext;
import rgn.geometry.volume.VolumeGeometry.Visit;
import rgn.internal.jni.geometry.volume.BoundVolume;
import rgn.internal.jni.geometry.volume.NativeVolume;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.runtime.NativeLibrary;
import rgn.navigation.volume.VolumeHost.Classification;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

/** Public volume values/queries/captures, with the actual compiled JNI product. */
public final class JniPublicVolumeContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision REVISION = new Revision(7, 2);
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0);
    private static final Bounds BOX = new Bounds(new Vec3(-4, -4, -4), new Vec3(4, 4, 4));
    private static final Domain DOMAIN = new Domain(ZERO, BOX, 3);
    private static final VolumeGeometry.Limits BUILD =
        new VolumeGeometry.Limits(WORK, BYTES, BYTES, 10000, BYTES);
    private static final VolumeGeometry.QueryLimits QUERY =
        new VolumeGeometry.QueryLimits(WORK, BYTES, BYTES);
    private static final VolumeGeometry.ProviderLimits ATTACH =
        new VolumeGeometry.ProviderLimits(BYTES, BYTES, BYTES, BYTES);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable value) {
            if (type.isInstance(value))
                return;
            throw value;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static void refused(Status status, Runnable action) {
        try {
            action.run();
        } catch (GeometryException value) {
            require(value.status() == status, "typed refusal " + value.status());
            return;
        }
        throw new AssertionError("Expected " + status);
    }
    private static ExternalVolumeFixture provider() {
        return new ExternalVolumeFixture(REVISION, DOMAIN, true);
    }
    private static VolumeGeometry attached(ExternalVolumeFixture provider,
                                           VolumeGeometry.ProviderLimits limits) {
        var value = BoundVolume.attach(provider.metadata(), provider, limits);
        require(value.report().status() == Status.READY, "actual attach " + value.report());
        return value.volume().orElseThrow();
    }
    private static VolumeGeometry volume() {
        return BoundVolume
            .build(REVISION, DOMAIN,
                   (bounds, work) -> new Classification(Status.READY, Region.FREE, 1), BUILD)
            .volume()
            .orElseThrow();
    }
    private static void geometry() {
        try (var built = volume(); var external = attached(provider(), ATTACH)) {
            for (var value : new VolumeGeometry[] {built, external}) {
                var info = value.inspect(BYTES);
                require(info.revision().equals(REVISION) && info.fullyKnown(),
                        "actual immutable metadata");
                var located = value.locate(ZERO, QUERY);
                require(located.report().status() == Status.READY &&
                            located.cell().orElseThrow().region() == Region.FREE,
                        "native locate");
                var cell = located.cell().orElseThrow();
                require(value.cell(cell.reference(), QUERY).cell().orElseThrow().equals(cell),
                        "native cell identity");
                require(value.classify(BOX, QUERY).region().orElseThrow() == Region.FREE,
                        "native classification");
                var count = new AtomicInteger();
                var visit = value.visit(BOX, (c, work) -> {
                    count.incrementAndGet();
                    return new Visit(Status.READY, 1);
                }, QUERY);
                require(visit.status() == Status.READY && count.get() > 0, "real visit");
            }
            require(built.inspect(BYTES).storageKind() == VolumeGeometry.StorageKind.NATIVE,
                    "native storage");
            require(external.inspect(BYTES).storageKind() == VolumeGeometry.StorageKind.EXTERNAL &&
                        external.inspect(BYTES).declaredExternalBytes() == 12345,
                    "declared external payload, no SVO");
        }
    }
    private static void contracts() {
        var host = provider();
        try (var value = attached(host, ATTACH)) {
            var failure = new IllegalArgumentException("host failure");
            host.error = failure;
            var failed = value.locate(ZERO, QUERY);
            require(failed.report().status() == Status.CALLBACK_FAILURE &&
                        failed.report().failure().orElseThrow() == failure &&
                        failed.cell().isEmpty(),
                    "first host cause retained");
            host.error = null;
            host.invalidCell = true;
            require(value.locate(ZERO, QUERY).report().status() != Status.READY,
                    "invalid producer cell refused");
            host.invalidCell = false;
            host.current = new Revision(7, 3);
            require(value.locate(ZERO, QUERY).report().status() == Status.STALE,
                    "revision change cannot publish old cell");
            host.current = REVISION;
            var cell = value.locate(ZERO, QUERY).cell().orElseThrow();
            require(
                value
                    .cell(new VolumeGeometry.CellRef(new Revision(7, 99), cell.reference().value()),
                          QUERY)
                    .cell()
                    .isEmpty(),
                "foreign revision never aliased");
            expect(NullPointerException.class,
                   () -> value.cell(new VolumeGeometry.CellRef(null, 0), QUERY));
            var before = host.calls;
            require(value.visit(BOX, (c, w) -> new Visit(Status.CANCELLED, 0), QUERY).status() ==
                        Status.CANCELLED,
                    "visitor stop");
            require(host.calls > before, "actual visitor operation");
        }
    }
    private static final class SavedProvider implements VolumeProvider {
        final ExternalVolumeFixture host;
        Sink sink;
        SavedProvider(ExternalVolumeFixture host) { this.host = host; }
        @Override
        public Revision revision() {
            return host.revision();
        }
        @Override
        public CellResult locate(Vec3 point, QueryContext context) {
            return host.locate(point, context);
        }
        @Override
        public CellResult cell(long id, QueryContext context) {
            return host.cell(id, context);
        }
        @Override
        public RegionResult classify(Bounds box, QueryContext context) {
            return host.classify(box, context);
        }
        @Override
        public VisitResult visit(Bounds box, Sink sink, QueryContext context) {
            this.sink = sink;
            return host.visit(box, sink, context);
        }
    }
    private static void resources() {
        var controls = NativeVolume.controls();
        var calls = new AtomicInteger();
        var noWire = BoundVolume.build(REVISION, DOMAIN, (b, w) -> {
            calls.incrementAndGet();
            return new Classification(Status.READY, Region.FREE, 1);
        }, new VolumeGeometry.Limits(WORK, BYTES, BYTES, 10000, 0));
        require(noWire.report().status() == Status.MEMORY_LIMIT && calls.get() == 0 &&
                    noWire.volume().isEmpty(),
                "build cap before callbacks");
        long total = controls.peerBytes() + controls.externalBytes();
        var host = provider();
        var noControl =
            BoundVolume.attach(host.metadata(), host,
                               new VolumeGeometry.ProviderLimits(total - 1, BYTES, BYTES, BYTES));
        require(noControl.report().status() == Status.MEMORY_LIMIT &&
                    noControl.report().requiredControlBytes() == total &&
                    noControl.report().transportControlBytes() == 0 &&
                    noControl.report().statistics().controlBytes() == 0,
                "required versus published controls");
        var exact = new VolumeGeometry.ProviderLimits(total, BYTES, controls.attachBytes(),
                                                      controls.callbackLocateBytes());
        var attached = BoundVolume.attach(host.metadata(), host, exact);
        require(attached.report().wireBytes() == controls.attachBytes() &&
                    attached.report().requiredControlBytes() == total,
                "native attach footprint");
        try (var value = attached.volume().orElseThrow()) {
            long before = host.calls;
            require(value.locate(ZERO, new VolumeGeometry.QueryLimits(WORK, BYTES,
                                                                      controls.locateBytes() - 1))
                                .report()
                                .status() == Status.MEMORY_LIMIT &&
                        host.calls == before,
                    "public query cap before provider");
            require(value.locate(ZERO, new VolumeGeometry.QueryLimits(WORK, BYTES,
                                                                      controls.locateBytes()))
                            .report()
                            .status() == Status.READY,
                    "exact locate footprint and callback footprint");
            refused(Status.MEMORY_LIMIT, () -> value.inspect(controls.infoBytes() - 1));
            require(value.inspect(controls.infoBytes()).storageKind() ==
                        VolumeGeometry.StorageKind.EXTERNAL,
                    "exact info footprint");
            require(value.locate(ZERO, new VolumeGeometry.QueryLimits(0, BYTES, BYTES))
                            .report()
                            .status() == Status.WORK_LIMIT,
                    "work not renewed");
        }
        var small = provider();
        try (var value =
                 attached(small, new VolumeGeometry.ProviderLimits(
                                     total, BYTES, BYTES, controls.callbackLocateBytes() - 1))) {
            require(value.locate(ZERO, QUERY).report().status() == Status.MEMORY_LIMIT &&
                        small.calls == 0,
                    "callback cap before functional host");
        }
        var zero = provider();
        try (var value =
                 attached(zero, new VolumeGeometry.ProviderLimits(total, BYTES, BYTES, 0))) {
            require(value.locate(ZERO, QUERY).report().status() == Status.MEMORY_LIMIT,
                    "zero callback locate");
            require(value.cell(zero.cells.getFirst().reference(), QUERY).report().status() ==
                        Status.MEMORY_LIMIT,
                    "zero callback cell");
            require(value.classify(BOX, QUERY).report().status() == Status.MEMORY_LIMIT,
                    "zero callback classify");
            var seen = new AtomicInteger();
            require(value.visit(BOX,
                                (c, w)
                                    -> {
                                    seen.incrementAndGet();
                                    return new Visit(Status.READY, 0);
                                },
                                QUERY)
                                .status() == Status.MEMORY_LIMIT &&
                        seen.get() == 0 && zero.calls == 0,
                    "zero callback visit, no functional host/visitor calls");
        }
        long visitBytes = controls.callbackVisitBytes() + 3 * controls.cellBytes();
        for (int delta = 0; delta < 2; delta++) {
            var source = provider();
            source.ignoreStop = true;
            var seen = new AtomicInteger();
            var saved = new SavedProvider(source);
            try (var value = BoundVolume
                                 .attach(source.metadata(), saved,
                                         new VolumeGeometry.ProviderLimits(total, BYTES, BYTES,
                                                                           visitBytes - delta))
                                 .volume()
                                 .orElseThrow()) {
                var result = value.visit(BOX, (c, w) -> {
                    seen.incrementAndGet();
                    return new Visit(Status.READY, 0);
                }, QUERY);
                require(result.status() == (delta == 0 ? Status.READY : Status.MEMORY_LIMIT) &&
                            seen.get() == (delta == 0 ? 3 : 2),
                        "cumulative visit cap latched when false ignored");
                require(source.calls == 1, "no retry on callback refusal");
                expect(IllegalStateException.class,
                       () -> saved.sink.offer(source.cells.getFirst()));
            }
        }
    }
    private static void ownership() throws Exception {
        var host = provider();
        var value = attached(host, ATTACH);
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try {
                    value.inspect(0);
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() instanceof GeometryException refused &&
                    refused.status() == Status.WRONG_THREAD,
                "typed wrong thread");
        try (var alias = ((BoundVolume)value).nativeValue().share(BYTES).volume().orElseThrow()) {
            host.metadataError = new IllegalStateException("close must not ask metadata");
            refused(Status.AUTHORITY_UNRESOLVED, value::close);
            host.metadataError = null;
            require(value.locate(ZERO, QUERY).report().status() == Status.READY,
                    "refused close kept callbacks alive");
        }
        try (var other = volume()) {
            host.duringQuery = () -> {
                require(other.locate(ZERO, QUERY).report().status() == Status.REENTRANT,
                        "global owner fence");
                refused(Status.REENTRANT, value::close);
            };
            require(value.locate(ZERO, QUERY).report().status() == Status.READY,
                    "refused reentrance leaves outer query valid");
            host.duringQuery = null;
        }
        expect(IllegalStateException.class, () -> host.expired.remainingWork());
        host.metadataError = new IllegalStateException("retirement must not call host");
        value.close();
        value.close();
        expect(IllegalStateException.class, () -> value.inspect(BYTES));
    }
    private static State state(double x) {
        return new State(new Vec3(x, 0, 0), VELOCITY, OptionalLong.empty(), 8);
    }
    private static void consumers() {
        for (boolean composed : new boolean[] {false, true}) {
            var host = provider();
            var value = attached(host, ATTACH);
            try (value; var context = JniExternalVolumeContract.context(
                            ((BoundVolume)value).nativeValue(), composed);
                 var profile = JniContextContract.profile("rgn.astar");
                 var request = context.agent(BODY, BYTES).request().orElseThrow()) {
                refused(Status.AUTHORITY_UNRESOLVED, value::close);
                request.usingProfile(profile)
                    .in(new JniContextContract.World())
                    .from(NativeAgentRequest.Domain.VOLUME, state(0))
                    .goal(NativeAgentRequest.Domain.VOLUME, state(2));
                var built =
                    request.open(new Revision(17, 1), new NativePlan.Limits(WORK, BYTES, BYTES));
                require(built.plan().isPresent(), "physical plan " + built.report());
                try (var plan = built.plan().orElseThrow()) {
                    context.close();
                    request.close();
                    refused(Status.AUTHORITY_UNRESOLVED, value::close);
                    require(plan.advance(1000).status() == Status.READY &&
                                plan.sequence().orElseThrow().phases() > 0 && host.calls > 0,
                            "same external provider in physical direct/composed context");
                }
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "geometry" -> geometry();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException("Unknown public Volume category");
        }
        System.out.println("JNI public Volume " + category + ": passed");
    }
}
