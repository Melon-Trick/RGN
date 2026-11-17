// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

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
import rgn.internal.jni.geometry.volume.NativeVolume;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationContext.CreationException;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.Ground;
import rgn.navigation.context.NavigationSourceComposition.Volume;
import rgn.navigation.context.NavigationSourceComposition.VolumeBuild;
import rgn.navigation.context.NavigationSourceComposition.VolumeResource;
import rgn.navigation.volume.VolumeHost.Region;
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
    private static ExternalVolumeFixture provider() {
        return new ExternalVolumeFixture(WORLD, NavigationContextContract.VOLUME.domain(), true);
    }
    private static VolumeGeometry attached(ExternalVolumeFixture provider) {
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
        var unknown = new ExternalVolumeFixture(WORLD, NavigationContextContract.VOLUME.domain(), false);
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
        require(refused.report().status() == Status.CALLBACK_FAILURE && refused.volume().isEmpty() &&
                    refused.report().failure().orElseThrow() == marker,
                "metadata cause survives cleanup: " + refused.report());
        var metadata = provider();
        try (var volume = attached(metadata)) {
            metadata.metadataError = marker;
            for (int i = 0; i < 2; ++i) {
                var failure = volume.locate(new Vec3(1, 2, 1), QUERY).report();
                require(failure.status() == Status.CALLBACK_FAILURE &&
                            failure.failure().orElseThrow() == marker,
                        "same metadata cause captured on each query");
            }
            metadata.metadataError = null;
            var recovered = volume.locate(new Vec3(1, 2, 1), QUERY).report();
            require(recovered.status() == Status.READY && recovered.failure().isEmpty(),
                    "subsequent query recovers without a stale cause");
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
        var controls = NativeVolume.controls();
        long callbackBytes = controls.callbackLocateBytes();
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
        long visitBytes = controls.callbackVisitBytes() + provider.cells.size() * controls.cellBytes();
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
            provider.nullResult = true;
            var overdrawn = volume.locate(new Vec3(1, 2, 1), QUERY);
            require(overdrawn.report().status() == Status.WORK_LIMIT &&
                        overdrawn.report().failure().isEmpty() && overdrawn.cell().isEmpty(),
                    "work refusal precedes validation of the null cell result");
            var marker = new IllegalArgumentException("provider error after overdraw");
            provider.error = marker;
            var failed = volume.locate(new Vec3(1, 2, 1), QUERY);
            require(failed.report().status() == Status.CALLBACK_FAILURE &&
                        failed.report().failure().orElseThrow() == marker,
                    "actual host exception is preserved even after work overdraw");
            provider.error = null;
            provider.overdraw = false;
            provider.nullResult = false;
            provider.scratchBytes = 16;
            var query = volume.locate(new Vec3(1, 2, 1), QUERY);
            long scratch = query.report().peakTemporaryBytes();
            require(query.report().status() == Status.READY && scratch > 0,
                    "native callback scratch observed");
            provider.nullResult = true;
            var denied = volume.classify(provider.domain.localBounds(),
                                         new QueryLimits(WORK, scratch - 1, WIRE));
            require(denied.report().status() == Status.MEMORY_LIMIT &&
                        denied.report().failure().isEmpty() && denied.region().isEmpty(),
                    "scratch refusal precedes validation of the null region result");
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
    private record Retained(VolumeGeometry volume, WeakReference<ExternalVolumeFixture> provider) {}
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
                    } catch (CreationException refusal) {
                        require(refusal.report().status() == Status.REENTRANT,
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
                require(saved != null && saved.report().status() == Status.CALLBACK_FAILURE &&
                            saved.getCause() == marker,
                        "cause propagated into physical request: " + saved + " cause=" +
                            (saved == null ? null : saved.getCause()) + " reentries=" + reentries);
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
        var mixedProvider = new ExternalVolumeFixture(data.revision(), data.domain(), true);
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
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NavigationContext.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "values" -> values();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "consumers" -> consumers();
        default -> throw new AssertionError("unknown provider category");
        }
        System.out.println("PASS Volume provider Java " + category);
    }
}
