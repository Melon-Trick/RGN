// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.ref.WeakReference;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import java.util.concurrent.atomic.AtomicInteger;
import rgn.geometry.Bounds;
import rgn.geometry.GeometryException;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry;
import rgn.geometry.volume.VolumeGeometry.Cell;
import rgn.geometry.volume.VolumeGeometry.CellRef;
import rgn.geometry.volume.VolumeGeometry.Detail;
import rgn.geometry.volume.VolumeGeometry.ProviderLimits;
import rgn.geometry.volume.VolumeGeometry.QueryLimits;
import rgn.geometry.volume.VolumeProvider;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.ffm.RgnVolumeCell;
import rgn.internal.ffm.RgnVolumeHostResult;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.Ground;
import rgn.navigation.context.NavigationSourceComposition.Volume;
import rgn.navigation.context.NavigationSourceComposition.VolumeBuild;
import rgn.navigation.context.NavigationSourceComposition.VolumeResource;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual non-SVO provider, native queries and physical plans/sessions through the public facade. */
public final class VolumeProviderContract {
    private static final long WORK = 10000000, WIRE = 65536;
    private static final Revision WORLD = new Revision(7, 1);
    private static final ProviderLimits LIMITS = new ProviderLimits(65536, 65536, WIRE, WIRE);
    private static final QueryLimits QUERY = new QueryLimits(WORK, 65536, WIRE);
    private static void require(boolean condition, String text) {
        if (!condition)
            throw new AssertionError(text);
    }
    static final class Provider implements VolumeProvider {
        final Revision original;
        Revision current;
        final Domain domain;
        final List<Cell> cells;
        final boolean known;
        long calls, visits;
        QueryContext expired;
        MemorySegment scratch;
        long scratchBytes;
        boolean overdraw, absent, ignoreStop, invalidCell, wrongRegionBranch;
        RuntimeException error, metadataError;
        Runnable duringQuery, duringMetadata;
        Provider(Revision revision, Domain domain, boolean known) {
            original = revision;
            current = revision;
            this.domain = domain;
            this.known = known;
            double low = domain.localBounds().minimum().x(),
                   size = domain.localBounds().maximum().x() - low;
            double[] cuts = {low, low + size / 4, low + size * 5 / 8, low + size};
            long[] ids = {17, 203, 4097};
            var result = new ArrayList<Cell>();
            for (int i = 0; i < 3; ++i)
                result.add(
                    new Cell(new CellRef(revision, ids[i]),
                             new Bounds(new Vec3(cuts[i], domain.localBounds().minimum().y(),
                                                 domain.localBounds().minimum().z()),
                                        new Vec3(cuts[i + 1], domain.localBounds().maximum().y(),
                                                 domain.localBounds().maximum().z())),
                             known ? Region.FREE : Region.UNKNOWN, 1, true));
            cells = List.copyOf(result);
        }
        VolumeGeometry.Info metadata() {
            return new VolumeGeometry.Info(
                original, domain.origin(), domain.localBounds(), domain.maximumDepth(), known,
                new VolumeGeometry.Statistics(0, 0, 3, 0, 3, known ? 3 : 0, 0, 0, known ? 0 : 3, 0,
                                              0, 0, 0, 0, 1),
                VolumeGeometry.StorageKind.EXTERNAL, 12345);
        }
        @Override
        public Revision revision() {
            if (duringMetadata != null)
                duringMetadata.run();
            if (metadataError != null)
                throw metadataError;
            return current;
        }
        void begin(QueryContext context) {
            ++calls;
            expired = context;
            context.consume(1);
            if (overdraw)
                context.consume(Long.MAX_VALUE);
            if (scratchBytes > 0) {
                try {
                    scratch = context.allocate(scratchBytes, 8);
                } catch (RuntimeException ignored) {
                }
            }
            if (error != null)
                throw error;
            if (duringQuery != null)
                duringQuery.run();
        }
        CellResult answer(Cell value, long visited) {
            if (absent)
                return new CellResult(Detail.READY, Optional.empty(), visited);
            if (invalidCell)
                value = new Cell(
                    new CellRef(new Revision(original.identity(), 99), value.reference().value()),
                    value.bounds(), value.region(), value.depth(), value.leaf());
            return new CellResult(Detail.READY, Optional.of(value), visited);
        }
        @Override
        public CellResult locate(Vec3 local, QueryContext context) {
            begin(context);
            for (int i = 0; i < cells.size(); ++i) {
                var cell = cells.get(i);
                if (local.x() >= cell.bounds().minimum().x() &&
                    local.x() <= cell.bounds().maximum().x())
                    return answer(cell, i + 1);
            }
            return new CellResult(Detail.OUTSIDE, Optional.empty(), 3);
        }
        @Override
        public CellResult cell(long id, QueryContext context) {
            begin(context);
            for (var cell : cells)
                if (cell.reference().value() == id)
                    return answer(cell, 1);
            return new CellResult(Detail.INVALID_INPUT, Optional.empty(), 3);
        }
        @Override
        public RegionResult classify(Bounds bounds, QueryContext context) {
            begin(context);
            if (wrongRegionBranch)
                return new RegionResult(Detail.MISSING_DATA, Optional.of(Region.FREE), 3);
            return new RegionResult(
                Detail.READY,
                absent ? Optional.empty() : Optional.of(known ? Region.FREE : Region.UNKNOWN), 3);
        }
        @Override
        public VisitResult visit(Bounds bounds, Sink sink, QueryContext context) {
            begin(context);
            ++visits;
            long checked = 0;
            for (var cell : cells) {
                if (cell.bounds().minimum().x() > bounds.maximum().x() ||
                    cell.bounds().maximum().x() < bounds.minimum().x())
                    continue;
                ++checked;
                try {
                    if (!sink.offer(cell) && !ignoreStop)
                        return new VisitResult(Detail.STOPPED, checked);
                } catch (RuntimeException failed) {
                    if (!ignoreStop)
                        throw failed;
                }
            }
            return new VisitResult(Detail.READY, checked);
        }
    }
    private static Provider provider() {
        return new Provider(WORLD, NavigationContextContract.VOLUME.domain(), true);
    }
    private static VolumeGeometry attached(Provider provider) {
        var built = VolumeGeometry.attach(provider.metadata(), provider, LIMITS);
        require(built.report().status() == Status.READY, "attach " + built.report());
        return built.volume().orElseThrow();
    }
    private static void refused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("expected " + status);
        } catch (GeometryException error) {
            require(error.status() == status, "refusal " + error.status());
        }
    }
    private static void expired(Runnable action) {
        try {
            action.run();
            throw new AssertionError("expired callback remained usable");
        } catch (IllegalStateException expected) {
        }
    }
    private static void values() {
        var provider = provider();
        try (var volume = attached(provider)) {
            var info = volume.inspect(WIRE);
            require(info.storageKind() == VolumeGeometry.StorageKind.EXTERNAL &&
                        info.declaredExternalBytes() == 12345 &&
                        info.statistics().retainedBytes() == 0 && info.statistics().cells() == 3,
                    "separate declared/native storage");
            for (var expected : provider.cells) {
                var b = expected.bounds();
                var point = new Vec3((b.minimum().x() + b.maximum().x()) / 2, 2, 1);
                var result = volume.locate(point, QUERY);
                require(result.report().status() == Status.READY &&
                            result.cell().orElseThrow().equals(expected),
                        "exact host cell");
                require(
                    volume.cell(expected.reference(), QUERY).cell().orElseThrow().equals(expected),
                    "noncontiguous cell ID");
            }
            var cells = new ArrayList<Cell>();
            var report = volume.visit(provider.domain.localBounds(), (cell, available) -> {
                cells.add(cell);
                return new VolumeGeometry.Visit(Status.READY, 1);
            }, QUERY);
            require(report.status() == Status.READY && cells.equals(provider.cells) &&
                        report.offeredCells() == 3,
                    "complete host visit");
            require(volume.classify(provider.domain.localBounds(), QUERY).region().orElseThrow() ==
                        Region.FREE,
                    "host classify");
            var oldCalls = provider.calls;
            require(volume.cell(new CellRef(new Revision(7, 99), 17), QUERY).report().status() ==
                            Status.STALE &&
                        provider.calls == oldCalls,
                    "revision before callback");
        }
        var unknown = new Provider(WORLD, NavigationContextContract.VOLUME.domain(), false);
        try (var volume = attached(unknown)) {
            require(
                !volume.inspect(WIRE).fullyKnown() &&
                    volume.classify(unknown.domain.localBounds(), QUERY).region().orElseThrow() ==
                        Region.UNKNOWN,
                "unknown is never free");
        }
    }
    private static void contracts() {
        var provider = provider();
        var marker = new IllegalStateException("provider marker");
        try (var volume = attached(provider)) {
            provider.error = marker;
            var failed = volume.locate(new Vec3(1, 2, 1), QUERY);
            require(failed.report().status() == Status.CALLBACK_FAILURE &&
                        failed.report().failure().orElseThrow() == marker &&
                        failed.cell().isEmpty(),
                    "isolated provider cause");
            provider.error = null;
            require(volume.locate(new Vec3(1, 2, 1), QUERY).report().failure().isEmpty(),
                    "fresh query resets transient cause");
            for (boolean missing : new boolean[] {false, true}) {
                provider.absent = missing;
                provider.invalidCell = !missing;
                require(volume.locate(new Vec3(1, 2, 1), QUERY).report().status() == Status.INVALID,
                        "native structural refusal");
            }
            provider.absent = true;
            provider.invalidCell = false;
            var absentRegion = volume.classify(provider.domain.localBounds(), QUERY);
            require(absentRegion.report().status() == Status.INVALID &&
                        absentRegion.region().isEmpty(),
                    "missing region cannot become implicit free");
            provider.absent = false;
            provider.wrongRegionBranch = true;
            var inactiveRegion = volume.classify(provider.domain.localBounds(), QUERY);
            require(inactiveRegion.report().status() == Status.INVALID &&
                        inactiveRegion.region().isEmpty(),
                    "inactive region remains a malformed branch");
            provider.wrongRegionBranch = false;
            provider.ignoreStop = true;
            var stopped = volume.visit(
                provider.domain.localBounds(),
                (cell, available) -> new VolumeGeometry.Visit(Status.CANCELLED, 0), QUERY);
            require(stopped.status() == Status.CANCELLED && stopped.detail() == Detail.STOPPED &&
                        stopped.offeredCells() == 1,
                    "ignored stop latched");
            provider.current = new Revision(7, 2);
            require(volume.locate(new Vec3(1, 2, 1), QUERY).report().status() == Status.STALE,
                    "provider revision invalidates attachment");
        }
        var broken = provider();
        broken.metadataError = marker;
        var refused = VolumeGeometry.attach(broken.metadata(), broken, LIMITS);
        require(refused.report().status() == Status.INVALID && refused.volume().isEmpty() &&
                    refused.report().failure().orElseThrow() == marker,
                "metadata cause survives cleanup");
        var metadata = provider();
        try (var volume = attached(metadata)) {
            metadata.metadataError = marker;
            for (int i = 0; i < 2; ++i) {
                var failure = volume.locate(new Vec3(1, 2, 1), QUERY).report();
                require(failure.status() == Status.INVALID &&
                            failure.failure().orElseThrow() == marker,
                        "latched metadata cause survives query reset");
            }
        }
    }
    private static void resources() {
        var provider = provider();
        var built = VolumeGeometry.attach(provider.metadata(), provider, LIMITS);
        var report = built.report();
        built.volume().orElseThrow().close();
        long control = report.statistics().controlBytes() + report.transportControlBytes();
        require(report.requiredControlBytes() == control, "native preflight requirement preserved");
        var noControl = VolumeGeometry.attach(provider.metadata(), provider,
                                              new ProviderLimits(0, 65536, WIRE, WIRE));
        require(noControl.report().status() == Status.MEMORY_LIMIT &&
                    noControl.volume().isEmpty() &&
                    noControl.report().requiredControlBytes() == control &&
                    noControl.report().statistics().controlBytes() == 0 &&
                    noControl.report().transportControlBytes() == 0,
                "required bytes on refusal are not published allocations");
        var exact = new ProviderLimits(control, 65536, report.wireBytes(), WIRE);
        var success = VolumeGeometry.attach(provider.metadata(), provider, exact);
        require(success.report().status() == Status.READY, "exact control/wire");
        success.volume().orElseThrow().close();
        for (var cap : List.of(new ProviderLimits(control - 1, 65536, WIRE, WIRE),
                               new ProviderLimits(control, 65536, report.wireBytes() - 1, WIRE))) {
            var refusal = VolumeGeometry.attach(provider.metadata(), provider, cap);
            require(refusal.report().status() == Status.MEMORY_LIMIT && refusal.volume().isEmpty(),
                    "creation quota refusal");
        }
        long callbackBytes = ValueLayout.JAVA_LONG.byteSize() + ValueLayout.ADDRESS.byteSize() +
                             RgnVolumeHostResult.sizeof() + RgnVec3.sizeof();
        for (int delta = 0; delta < 2; ++delta) {
            var result = VolumeGeometry.attach(
                provider.metadata(), provider,
                new ProviderLimits(control, 65536, WIRE, callbackBytes - delta));
            try (var volume = result.volume().orElseThrow()) {
                var query = volume.locate(new Vec3(1, 2, 1), QUERY);
                require(query.report().status() ==
                            (delta == 0 ? Status.READY : Status.MEMORY_LIMIT),
                        "exact callback wire");
            }
        }
        long visitBytes = ValueLayout.JAVA_LONG.byteSize() + ValueLayout.ADDRESS.byteSize() +
                          RgnVolumeHostResult.sizeof() + RgnBounds.sizeof() +
                          3 * RgnVolumeCell.sizeof();
        provider.ignoreStop = true;
        for (int delta = 0; delta < 2; ++delta) {
            var result =
                VolumeGeometry.attach(provider.metadata(), provider,
                                      new ProviderLimits(control, 65536, WIRE, visitBytes - delta));
            try (var volume = result.volume().orElseThrow()) {
                var query = volume.visit(
                    provider.domain.localBounds(),
                    (cell, available) -> new VolumeGeometry.Visit(Status.READY, 0), QUERY);
                require(query.status() == (delta == 0 ? Status.READY : Status.MEMORY_LIMIT) &&
                            query.offeredCells() == (delta == 0 ? 3 : 2),
                        "visited callback bytes bound reused slots");
            }
        }
        provider.ignoreStop = false;
        try (var volume = attached(provider)) {
            for (long credits : new long[] {0, 1})
                require(volume.locate(new Vec3(1, 2, 1), new QueryLimits(credits, 65536, WIRE))
                                .report()
                                .status() == Status.WORK_LIMIT,
                        "cumulative work refusal");
            provider.overdraw = true;
            require(volume.locate(new Vec3(1, 2, 1), QUERY).report().status() == Status.WORK_LIMIT,
                    "ignored work overdraw");
            provider.overdraw = false;
            provider.scratchBytes = 16;
            var query = volume.locate(new Vec3(1, 2, 1), QUERY);
            long scratch = query.report().peakTemporaryBytes();
            require(query.report().status() == Status.READY && scratch > 0,
                    "native callback scratch observed");
            require(volume.classify(provider.domain.localBounds(),
                                    new QueryLimits(WORK, scratch - 1, WIRE))
                            .report()
                            .status() == Status.MEMORY_LIMIT,
                    "ignored scratch refusal latched");
            expired(() -> provider.scratch.get(ValueLayout.JAVA_BYTE, 0));
        }
        System.out.println("provider Java control=" + control + " creationWire=" +
                           report.wireBytes() + " callbackWire=" + callbackBytes);
    }
    private static NavigationContext simple(VolumeGeometry volume) {
        var input = NavigationContextContract.VOLUME;
        return NavigationContext.volume(volume, input.variants(), input.source(),
                                        NavigationContextContract.LIMITS);
    }
    private static void ownership() throws Exception {
        var provider = provider();
        var volume = attached(provider);
        try (var first = simple(volume); var second = simple(volume)) {
            refused(Status.AUTHORITY_UNRESOLVED, volume::close);
            require(volume.locate(new Vec3(1, 2, 1), QUERY).report().status() == Status.READY,
                    "refused close keeps callbacks usable");
            expired(() -> provider.expired.remainingWork());
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    volume.inspect(WIRE);
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof GeometryException error &&
                        error.status() == Status.WRONG_THREAD,
                    "confined owner");
            provider.duringQuery = () -> refused(Status.REENTRANT, volume::close);
            require(volume.locate(new Vec3(1, 2, 1), QUERY).report().status() == Status.READY,
                    "reentrant close cannot retire stubs");
            provider.duringQuery = null;
        }
        volume.close();
        volume.close();
        expired(() -> volume.inspect(WIRE));
        var retained = retainedProvider();
        try (var ownedVolume = retained.volume(); var context = simple(ownedVolume);
             var profile = NavigationContextContract.profile(true)) {
            System.gc();
            GeometryResourceContract.consume(context, new NavigationContextContract.Host(), true,
                                             false, profile);
            var callback = retained.provider().get();
            require(callback != null && callback.calls > 0, "captured provider handled the plan");
        }
    }
    private record Retained(VolumeGeometry volume, WeakReference<Provider> provider) {}
    private static Retained retainedProvider() {
        var callback = provider();
        return new Retained(attached(callback), new WeakReference<>(callback));
    }
    private static NavigationSourceComposition mixed(NavigationSourceComposition original,
                                                     VolumeGeometry geometry,
                                                     SourceCompositionContract.Host host) {
        var g = original.ground().orElseThrow();
        var v = original.volume().orElseThrow();
        return new NavigationSourceComposition(
            Optional.of(
                new Ground(g.geometry(), g.source(), host, g.samplingLimits(), g.movements())),
            Optional.of(new Volume(new VolumeResource(geometry), v.variants(), v.source(),
                                   v.translation(), v.movements(), v.frame())),
            original.ports(), original.transfers(), original.initialDomain(),
            original.terminalDomain(), original.limits());
    }
    private static void consumers() {
        var provider = provider();
        try (var volume = attached(provider)) {
            var a = new NavigationContextContract.Host();
            var b = new NavigationContextContract.Host();
            var input = NavigationContextContract.VOLUME;
            try (var first = NavigationContext.volume(volume, input.variants(), input.source(),
                                                      NavigationContextContract.LIMITS);
                 var second = NavigationContext.volume(volume, input.variants(), input.source(),
                                                       NavigationContextContract.LIMITS);
                 var profile = NavigationContextContract.profile(true)) {
                refused(Status.AUTHORITY_UNRESOLVED, volume::close);
                for (boolean repair : new boolean[] {false, true}) {
                    GeometryResourceContract.consume(first, a, true, repair, profile);
                    GeometryResourceContract.consume(second, b, true, repair, profile);
                }
                require(a.validations > 0 && b.validations > 0 && a.classifications == 0 &&
                            b.classifications == 0,
                        "real simple physics without rebuild");
                var marker = new IllegalStateException("first request provider failure");
                var reentries = new AtomicInteger();
                provider.duringMetadata = () -> {
                    try (var ignored = second.agent(42, new AgentPlanRequest.Limits(4096))) {
                        throw new AssertionError("metadata allowed cross-request reentry");
                    } catch (SearchException refusal) {
                        require(refusal.status() == Status.REENTRANT,
                                "reentry refused before diagnostic reset");
                        reentries.incrementAndGet();
                    }
                };
                provider.error = marker;
                PlanningException saved = null;
                try {
                    GeometryResourceContract.consume(first, a, true, false, profile);
                } catch (PlanningException error) {
                    saved = error;
                }
                require(saved != null && saved.getCause() == marker,
                        "cause propagated into physical request");
                require(reentries.get() > 0, "metadata cross-request reentry exercised");
                provider.duringMetadata = null;
                provider.error = null;
                GeometryResourceContract.consume(second, b, true, false, profile);
                require(saved.getCause() == marker, "sibling reset preserves first request cause");
            }
            require(provider.calls > 0 && provider.visits > 0,
                    "physical search queried external cells");
        }
        var original = SourceCompositionContract.setup(new SourceCompositionContract.Host());
        var data = (VolumeBuild)original.volume().orElseThrow().geometry();
        var mixedProvider = new Provider(data.revision(), data.domain(), true);
        try (var volume = attached(mixedProvider)) {
            var a = new SourceCompositionContract.Host();
            var b = new SourceCompositionContract.Host();
            try (var first = NavigationContext.composition(mixed(original, volume, a),
                                                           SourceCompositionContract.LIMITS);
                 var second = NavigationContext.composition(mixed(original, volume, b),
                                                            SourceCompositionContract.LIMITS)) {
                refused(Status.AUTHORITY_UNRESOLVED, volume::close);
                SharedGeometryContract.consume(first, a, null);
                SharedGeometryContract.consume(second, b, null);
                require(a.body42 > 0 && a.body43 > 0 && b.body42 > 0 && b.body43 > 0 &&
                            a.classifications == 0 && b.classifications == 0,
                        "body-specific mixed physics without SVO");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        switch (args[1]) {
        case "values" -> values();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "consumers" -> consumers();
        default -> throw new AssertionError("unknown provider category");
        }
        System.out.println("PASS Volume provider Java " + args[1]);
    }
}
