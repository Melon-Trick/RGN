// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import rgn.support.QueryContext;

import rgn.movement.MovementModel;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;

import java.nio.file.Path;
import java.util.List;
import java.util.ArrayList;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.geometry.Bounds;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.GravityTransfer;
import rgn.movement.GravityTransfer.Interval;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementMetric;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.catalogue.MovementCatalogue.CatalogueException;
import rgn.movement.catalogue.MovementCatalogue.Declared;
import rgn.movement.MovementDescription;
import rgn.movement.catalogue.MovementCatalogue.Entry;
import rgn.movement.catalogue.MovementCatalogue.Generation;
import rgn.movement.catalogue.MovementCatalogue.Hosted;
import rgn.movement.catalogue.MovementCatalogue.InspectionLimits;
import rgn.movement.catalogue.MovementCatalogue.Limits;
import rgn.movement.catalogue.MovementCatalogue.Patch;
import rgn.movement.catalogue.MovementCatalogue.Selection;
import rgn.movement.catalogue.MovementCatalogue.SelectionLimits;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.AgentPlanRequest.SessionRevisions;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** Public catalogue ownership and real physical consumers of the native resolved selection. */
public final class MovementCatalogueContract {
    private static final long work = 10000000;
    private static final Revision version = new Revision(201, 1);
    private static final SessionRevisions revisions =
        new SessionRevisions(new Revision(23, 1), new Revision(24, 1), new Revision(22, 1));
    private static final Limits limits = new Limits(8, 256, 32, 65536, 65536, work, 65536);
    private static final InspectionLimits inspection = new InspectionLimits(256, 32, 65536);
    private static final SelectionLimits selectionLimits = new SelectionLimits(8, 256, 32, 65536);
    private MovementCatalogueContract() {}
    private static void require(boolean value, String reason) {
        if (!value)
            throw new AssertionError(reason);
    }
    private static void refuses(Status expected, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Expected " + expected);
        } catch (CatalogueException error) {
            require(error.status() == expected, "catalogue refusal " + error.status());
        } catch (PlanningException error) {
            require(error.report().status() == expected, "planning refusal " + error.report());
        }
    }
    private static MovementDescription description(boolean flying) {
        return new MovementDescription(
            100, 100, 100, 10, 1, 0, 0, MovementMetric.SPATIAL,
            flying ? Contact.ENDPOINT_SUPPORT : Contact.CONTINUOUS_SUPPORT,
            flying ? EndpointSupport.FORBIDDEN : EndpointSupport.REQUIRED, OptionalDouble.of(100),
            false, Optional.empty());
    }
    private static Entry entry(String key, long model, long revision) {
        return new Entry(key, new Declared(new Revision(model, revision), description(false)),
                         new Generation(100, List.of(1.0, 2.0)));
    }
    private static MovementCatalogue catalogue(List<Entry> entries) {
        var result = MovementCatalogue.create(version, entries, limits);
        require(result.report().status() == Status.READY && result.catalogue().isPresent(),
                "native create " + result.report());
        return result.catalogue().orElseThrow();
    }
    private static NavigationProfile.Builder builder() {
        return ProfileCompositionContract.builder(ProfileCompositionContract.settings());
    }
    private static NavigationProfile profile(Selection selected) {
        try (var builder = builder()) {
            return builder.movements(selected).resolve(version);
        }
    }
    private static final MovementModel.CaptureLimits captureLimits =
        new MovementModel.CaptureLimits(65536, 256, 65536);
    private static Entry external(String key, MovementModel model) {
        return new Entry(key, new Hosted(model.info().model(), model),
                         new Generation(100, List.of(1.0, 2.0)));
    }
    static Object retained(Object owner, String name) {
        try {
            var field = owner.getClass().getDeclaredField(name);
            field.setAccessible(true);
            return field.get(owner);
        } catch (ReflectiveOperationException error) {
            throw new AssertionError(error);
        }
    }
    private static MovementModel trace() {
        var zero = new Vec3(0, 0, 0);
        var initial = new State(zero, zero, OptionalLong.empty(), 0);
        var end = new State(new Vec3(1, 0, 0), zero, OptionalLong.empty(), 0);
        var trace = new SampledMovement(
            new Revision(6, 1), initial,
            List.of(new SampledMovementStep(end, new Bounds(zero, end.position()))),
            Contact.ENDPOINT_SUPPORT, 2, 0, 65536);
        var created = MovementModel.sampled(new Revision(7, 1), 42, trace,
                                            new MovementModel.Limits(65536, 65536, work, 65536));
        require(created.status() == Status.READY, "native trace for reinsertion");
        return created.model().orElseThrow();
    }
    private static void commonComposition() {
        try (var original = catalogue(List.of(entry("declared", 3, 1)));
             var declared = original.model("declared", captureLimits).model().orElseThrow();
             var sampled = trace(); var host = unsupported();
             var initialHost = catalogue(List.of(external("host", host)));
             var capturedHost = initialHost.model("host", captureLimits).model().orElseThrow();
             var composed =
                 catalogue(List.of(external("declared", declared), external("trace", sampled),
                                   external("host", capturedHost)))) {
            original.close();
            initialHost.close();
            declared.close();
            sampled.close();
            capturedHost.close();
            refuses(Status.AUTHORITY_UNRESOLVED, host::close);
            for (var key : List.of("declared", "trace", "host")) {
                try (var captured = composed.model(key, captureLimits).model().orElseThrow()) {
                    require(captured.info().model().equals(
                                composed.find(key, inspection).entry().orElseThrow().model()),
                            "reinserted model revision " + key);
                }
            }
            try (var selected = composed.select(selectionLimits, "host"); var builder = builder()) {
                builder.movements(selected).repair(new NavigationProfile.RepairSettings(
                    new Revision(203, 1), IncrementalStrategy.D_STAR_LITE, 65536, 16));
                try (var profile = builder.resolve(version)) {
                    composed.close();
                    selected.close();
                    builder.close();
                    refuses(Status.AUTHORITY_UNRESOLVED, host::close);
                    var query = new NavigationRequest(new Revision(300, 1),
                                                      Optional.of(new Revision(301, 1)),
                                                      Optional.empty(), OptionalLong.empty());
                    try (var child = profile.forRequest(
                             query, new NavigationRequest.Limits(work, 65536, 8, 256, 32, 65536))) {
                        profile.close();
                        refuses(Status.AUTHORITY_UNRESOLVED, host::close);
                        require(child.movementConfiguration().selected() == 1,
                                "derived profile retains its selected model");
                    }
                }
            }
            host.close();
        }
    }
    private static void commonContracts() {
        try (var original = catalogue(List.of(entry("main", 3, 1)));
             var captured = original.model("main", captureLimits).model().orElseThrow();
             var source = catalogue(List.of(external("main", captured)))) {
            var absent = original.model("unknown", captureLimits);
            require(absent.status() == Status.ABSENT && absent.model().isEmpty() &&
                        absent.info().handleBytes() == 0,
                    "capture of an unknown key publishes no model");
            var objective = new MovementRequest.Objective(new Revision(3, 2), 2, 5, 7);
            var patch = new Patch(
                new MovementRequest.Patch("main", Optional.of(objective), Optional.empty()),
                Optional.empty());
            try (var selected = source.select(List.of("main"), List.of(patch), selectionLimits)) {
                refuses(Status.UNSUPPORTED, () -> {
                    try (var ignored = profile(selected)) {
                    }
                });
            }
            try (var builder = builder()) {
                builder.movements(
                    List.of(new NavigationProfile.HostedMove("main", captured, 100, 1)),
                    List.of("main"));
                try (var profile = builder.resolve(version)) {
                    captured.close();
                    require(profile.movementConfiguration().selected() == 1,
                            "direct common HostedMove resolution");
                }
            }
        }
    }
    private static void commonResources() {
        long shareBytes = NativeCatalogue.controls().shareBytes();
        try (var model = unsupported(); var source = catalogue(List.of(external("host", model)))) {
            var measured = source.inspect(65536).statistics().orElseThrow();
            var capture = source.model("host", captureLimits);
            var facts = capture.info();
            capture.model().orElseThrow().close();
            require(capture.status() == Status.READY && facts.work() == 0 &&
                        facts.model().equals(model.info().model()),
                    "capture reads the model without new planning work");
            long handle = facts.handleBytes(), wire = facts.wireBytes();
            try (var exact = source.model("host", new MovementModel.CaptureLimits(handle, 4, wire))
                                 .model()
                                 .orElseThrow()) {
                require(exact.info().equals(facts), "exact handle, key and wire caps");
            }
            var shortHandle =
                source.model("host", new MovementModel.CaptureLimits(handle - 1, 4, wire));
            require(shortHandle.status() == Status.MEMORY_LIMIT && shortHandle.model().isEmpty() &&
                        shortHandle.info().handleBytes() == handle,
                    "capture reports the required handle without publishing it");
            for (var cap : List.of(new MovementModel.CaptureLimits(handle, 3, wire),
                                   new MovementModel.CaptureLimits(handle, 4, wire - 1))) {
                var refused = source.model("host", cap);
                require(refused.status() == Status.MEMORY_LIMIT && refused.model().isEmpty(),
                        "one less key or wire byte refuses publication");
            }
            for (int i = 0; i < 3; ++i) {
                refuses(Status.MEMORY_LIMIT, () -> source.share(shareBytes - 1));
                try (var share = source.share(shareBytes)) {
                    require(share.find("host", inspection)
                                .entry()
                                .orElseThrow()
                                .model()
                                .equals(model.info().model()),
                            "exact-cap share preserves the hosted model");
                }
            }
            require(source.inspect(65536).statistics().orElseThrow().equals(measured),
                    "Java root snapshots do not charge or grow native work/storage");
        }
    }
    private static void commonOwnership() {
        long shareBytes = NativeCatalogue.controls().shareBytes();
        try (var host = unsupported(); var source = catalogue(List.of(external("host", host)));
             var first = source.model("host", captureLimits).model().orElseThrow();
             var last = source.model("host", captureLimits).model().orElseThrow()) {
            source.close();
            first.close();
            refuses(Status.AUTHORITY_UNRESOLVED, host::close);
            require(last.info().model().equals(host.info().model()),
                    "the surviving capture keeps the selected model");
            last.close();
            host.close();
        }
        try (
            var host = unsupported(); var initial = catalogue(List.of(external("host", host)));
            var capture = initial.model("host", captureLimits).model().orElseThrow();
            var source = catalogue(List.of(external("a", capture), external("b", capture)));
            var share = source.share(shareBytes);
            var replacement =
                source
                    .derive(
                        new Revision(201, 2), List.of(),
                        List.of(new Entry("a", new Declared(new Revision(9, 2), description(false)),
                                          new Generation(100, List.of(1.0))),
                                new Entry("b", new Declared(new Revision(9, 3), description(false)),
                                          new Generation(100, List.of(1.0)))),
                        limits)
                    .catalogue()
                    .orElseThrow()) {
            initial.close();
            capture.close();
            var original = source.inspect(65536).statistics().orElseThrow();
            source.close();
            refuses(Status.AUTHORITY_UNRESOLVED, host::close);
            var shared = share.inspect(65536).statistics().orElseThrow();
            require(shared.work() == 0 && shared.residentBytes() == original.residentBytes() &&
                        share.find("b", inspection)
                            .entry()
                            .orElseThrow()
                            .model()
                            .equals(host.info().model()),
                    "share keeps the original model and directory without work");
            share.close();
            host.close();
            try (var selected = replacement.select(selectionLimits, "a"); var builder = builder()) {
                builder.movements(selected);
                try (var root = builder.resolve(new Revision(201, 2))) {
                    require(root.movementConfiguration().selected() == 1 &&
                                replacement.find("a", inspection)
                                    .entry()
                                    .orElseThrow()
                                    .model()
                                    .equals(new Revision(9, 2)),
                            "replacement remains usable after the old host closes");
                }
            }
        }
    }
    private static void composition() {
        MovementCatalogue.EntryInfo copied;
        try (var base = catalogue(List.of(entry("main", 3, 1)))) {
            var before = base.find("main", inspection);
            require(
                before.status() == Status.READY &&
                    before.entry().orElseThrow().generation().durations().equals(List.of(1.0, 2.0)),
                "multi-duration public snapshot");
            copied = before.entry().orElseThrow();
            try (var next = base.derive(new Revision(201, 2), List.of(entry("extra", 4, 1)),
                                        List.of(), limits)
                                .catalogue()
                                .orElseThrow()) {
                require(next.inspect(65536).statistics().orElseThrow().sharedEntries() == 1,
                        "native version sharing");
                try (var selected = base.select(selectionLimits, "main");
                     var root = profile(selected)) {
                    require(root.movementConfiguration().selected() == 1 &&
                                root.movementConfiguration().sharedEntries() == 1,
                            "root native selection");
                    require(next.inspect(65536).statistics().orElseThrow().entries() == 2 &&
                                root.movementConfiguration().selected() == 1,
                            "available additions never activate old profiles");
                }
                try (var replaced = next.derive(new Revision(201, 3), List.of(),
                                                List.of(entry("main", 3, 2)), limits)
                                        .catalogue()
                                        .orElseThrow()) {
                    require(replaced.find("main", inspection)
                                .entry()
                                .orElseThrow()
                                .model()
                                .equals(new Revision(3, 2)),
                            "replacement revision");
                    base.close();
                    require(replaced.entry(1, inspection).status() == Status.READY,
                            "derived directory independent of base");
                }
            }
        }
        require(copied.generation().durations().equals(List.of(1.0, 2.0)),
                "copied snapshot outlives native owners");
        var transfer = new GravityTransfer(new Interval(0, 10), new Interval(-10, 0),
                                           new Interval(0, 10), new Interval(-10, 0));
        var rich = new MovementDescription(100, 100, 100, 10, 2, 3, 4, MovementMetric.GRAVITY_PLANE,
                                           Contact.TAKEOFF_AND_LANDING, EndpointSupport.REQUIRED,
                                           OptionalDouble.empty(), true, Optional.of(transfer));
        MovementCatalogue.EntryInfo snapshot;
        try (var source =
                 catalogue(List.of(new Entry("rich", new Declared(new Revision(8, 1), rich),
                                             new Generation(20, List.of(2.0)))))) {
            snapshot = source.find("rich", inspection).entry().orElseThrow();
        }
        require(snapshot.description().orElseThrow().equals(rich),
                "complete physical metadata copied, including local transfer pointer");
        try (var source = catalogue(List.of(entry("main", 3, 1)));
             var none = source.select(selectionLimits); var disabled = profile(none)) {
            require(disabled.movementConfiguration().selected() == 0, "empty selection means none");
        }
    }
    private static void contracts() {
        var duplicate = MovementCatalogue.create(
            version, List.of(entry("main", 3, 1), entry("main", 3, 1)), limits);
        require(duplicate.catalogue().isEmpty() &&
                    duplicate.report().issue() == MovementRequest.Issue.DUPLICATE_KEY,
                "native duplicate refusal");
        try (var source = catalogue(List.of(entry("main", 3, 1)))) {
            require(source.find("walk", inspection).status() == Status.ABSENT,
                    "no inferred behavior names");
            require(source.derive(new Revision(201, 2), List.of(), List.of(entry("missing", 4, 1)),
                                  limits)
                            .report()
                            .issue() == MovementRequest.Issue.UNKNOWN_KEY,
                    "unknown replacement");
            require(source.derive(version, List.of(entry("extra", 4, 1)), List.of(), limits)
                            .report()
                            .issue() == MovementRequest.Issue.REVISION_CONFLICT,
                    "catalogue version collision");
            try (var selected = source.select(selectionLimits, "missing")) {
                refuses(Status.INVALID, () -> {
                    try (var ignored = profile(selected)) {
                    }
                });
            }
            var objective = new MovementRequest.Objective(new Revision(3, 2), 2, 5, 7);
            var patch = new Patch(
                new MovementRequest.Patch("main", Optional.of(objective), Optional.empty()),
                Optional.empty());
            try (var selected = source.select(List.of("main"), List.of(patch), selectionLimits);
                 var root = profile(selected)) {
                require(root.movementConfiguration().changedEntries() == 1,
                        "trusted objective patch in native resolver");
                var query = new NavigationRequest(new Revision(300, 1), Optional.empty(),
                                                  Optional.empty(), OptionalLong.empty());
                var caps = new NavigationRequest.Limits(work, 65536, 8, 256, 32, 65536);
                var changed = new MovementRequest(Optional.of(List.of("unavailable")), List.of());
                refuses(Status.REFUSED, () -> {
                    try (var ignored = root.forRequest(
                             query, changed,
                             new MovementRequest.Limits(caps, 65536, 65536, 65536))) {
                    }
                });
            }
            var definition = new Declared(new Revision(3, 3), description(true));
            patch = new Patch(new MovementRequest.Patch("main", Optional.empty(), Optional.empty()),
                              Optional.of(definition));
            try (var selected = source.select(List.of("main"), List.of(patch), selectionLimits);
                 var root = profile(selected)) {
                require(root.movementConfiguration().changedEntries() == 1,
                        "trusted definition patch distinct from request permissions");
            }
            try (var selected = source.select(selectionLimits, "main"); var builder = builder()) {
                builder.movements(selected);
                refuses(Status.STALE, () -> {
                    try (var ignored = builder.resolve(new Revision(201, 9))) {
                    }
                });
            }
        }
    }
    private static void resources() {
        var controls = NativeCatalogue.controls();
        var entries = List.of(entry("main", 3, 1));
        var measured = MovementCatalogue.create(version, entries, limits);
        var report = measured.report();
        measured.catalogue().orElseThrow().close();
        var stats = report.statistics().orElseThrow();
        var exact = new Limits(1, 4, 2, stats.peakBytes(), stats.conversionPeakBytes(),
                               stats.work(), report.wireBytes());
        try (var source =
                 MovementCatalogue.create(version, entries, exact).catalogue().orElseThrow()) {
            var read = source.entry(0, inspection);
            var readExact = new InspectionLimits(4, 2, read.wireBytes());
            require(source.entry(0, readExact).status() == Status.READY,
                    "exact copied snapshot quota");
            require(source.entry(0, new InspectionLimits(4, 2, read.wireBytes() - 1)).status() ==
                        Status.MEMORY_LIMIT,
                    "one less copied payload no result");
            require(source.entry(0, new InspectionLimits(4, 1, 65536)).entry().isEmpty(),
                    "duration preflight before Java references");
            var facts = source.inspect(controls.reportBytes());
            require(facts.status() == Status.READY && facts.wireBytes() == controls.reportBytes() &&
                        source.inspect(controls.reportBytes() - 1).status() == Status.MEMORY_LIMIT,
                    "fixed inspect wire bound");
            refuses(Status.MEMORY_LIMIT,
                    () -> source.select(new SelectionLimits(1, 4, 2, 1), "main"));
            long selectionWire = controls.selectionBytes() + controls.selectionKeyBytes() + 4;
            try (var selected = source.select(new SelectionLimits(1, 4, 2, selectionWire), "main");
                 var root = profile(selected)) {
                require(selected.keys().equals(List.of("main")) &&
                            root.movementConfiguration().selected() == 1,
                        "exact wire and two durations admit one selected entry");
            }
            refuses(Status.MEMORY_LIMIT,
                    () -> source.select(new SelectionLimits(1, 4, 2, selectionWire - 1), "main"));
            try (var selected = source.select(new SelectionLimits(1, 4, 1, 65536), "main")) {
                refuses(Status.MEMORY_LIMIT, () -> {
                    try (var ignored = profile(selected)) {
                    }
                });
            }
            require(source.find("main", new InspectionLimits(3, 2, 65536)).status() ==
                        Status.MEMORY_LIMIT,
                    "lookup key capacity is not key syntax");
            require(
                source.entry(0, new InspectionLimits(4, 2, controls.readBytes())).entry().isEmpty(),
                "no partial copy");
        }
        for (int index = 0; index < 7; ++index) {
            var shortLimit = new Limits(index == 0 ? 0 : 1, index == 1 ? 3 : 4, index == 2 ? 1 : 2,
                                        stats.peakBytes() - (index == 3 ? 1 : 0),
                                        stats.conversionPeakBytes() - (index == 4 ? 1 : 0),
                                        stats.work() - (index == 5 ? 1 : 0),
                                        report.wireBytes() - (index == 6 ? 1 : 0));
            var refused = MovementCatalogue.create(version, entries, shortLimit);
            require(refused.catalogue().isEmpty() &&
                        refused.report().status() ==
                            (index == 5 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT),
                    "one less native/wire quota " + index);
        }
    }
    static HostMovementModel unsupported() { return unsupported(new Revision(9, 1)); }
    private static HostMovementModel unsupported(Revision model) {
        return HostMovementModel.create(
            model, false, 65536, new HostMovementModel.Callbacks() {
                public HostMovementModel.Result<HostMovementModel.Program> predict(
                    MovementModel.Request request, Vec3 gravity, QueryContext available) {
                    return new HostMovementModel.Result<>(Status.UNSUPPORTED, null);
                }
                public HostMovementModel.Result<MovementModel.Sample> sample(
                    MovementModel.Candidate candidate, double elapsed, QueryContext available) {
                    return new HostMovementModel.Result<>(Status.UNSUPPORTED, null);
                }
                public HostMovementModel.Result<Bounds> bounds(MovementModel.Candidate candidate,
                                                               double begin, double end,
                                                               QueryContext available) {
                    return new HostMovementModel.Result<>(Status.UNSUPPORTED, null);
                }
            });
    }
    private static void ownership() throws Exception {
        try (var chosen = unsupported(); var unused = unsupported(new Revision(10, 1));
             var source =
                 catalogue(List.of(external("chosen", chosen), external("unused", unused)));
             var selected = source.select(selectionLimits, "chosen"); var setup = builder()) {
            setup.movements(selected)
                .commonRepair(new NavigationProfile.RepairSelection("rgn.lpastar", 1 << 20, 128,
                                                                    new Revision(207, 1)))
                .repair(new NavigationProfile.RepairSelection("rgn.dstarlite", 1 << 20, 128,
                                                              new Revision(208, 1)));
            selected.close();
            source.close();
            refuses(Status.AUTHORITY_UNRESOLVED, unused::close);
            try (var root = setup.resolve(version);
                 var child = root.forRequest(MovementRequestContract.navigation(true),
                                             new MovementRequest(Optional.empty(), List.of()),
                                             MovementRequestContract.LIMITS)) {
                unused.close();
                var resolved = child.movementRequestReport().orElseThrow();
                require(resolved.configuration().orElseThrow().selected() == 1 &&
                            resolved.repair().orElseThrow().selected() == 1,
                        "the selected hosted model belongs to both snapshots");
                root.close();
                refuses(Status.AUTHORITY_UNRESOLVED, chosen::close);
            }
            chosen.close();
        }
        for (int mode = 0; mode < 3; ++mode) {
            try (var model = unsupported()) {
                var hosted = new Entry("hosted", new Hosted(new Revision(9, 1), model),
                                       new Generation(100, List.of(2.0)));
                try (var source = catalogue(List.of(hosted));
                     var selected = source.select(selectionLimits, "hosted");
                     var builder = builder()) {
                    builder.movements(selected);
                    source.close();
                    selected.close();
                    if (mode == 0)
                        builder.close();
                    if (mode == 1)
                        builder.movements(
                            List.of(new NavigationProfile.NamedMove(
                                "surface", ProfileRequestContract.FIXTURE.moves().getFirst(),
                                OptionalDouble.empty())),
                            List.of("surface"));
                    if (mode == 2)
                        refuses(Status.STALE, () -> {
                            try (var ignored = builder.resolve(new Revision(201, 8))) {
                            }
                        });
                    model.close();
                }
            }
        }
        try (var source = catalogue(List.of(entry("main", 3, 1)));
             var share = source.share(NativeCatalogue.controls().shareBytes())) {
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    share.close();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof CatalogueException error &&
                        error.status() == Status.WRONG_THREAD,
                    "wrong-thread close preserves live handle");
            var snapshot = source.find("main", inspection).entry().orElseThrow();
            source.close();
            System.gc();
            require(share.find("main", inspection).status() == Status.READY,
                    "independent share after close/GC");
            require(snapshot.generation().durations().equals(List.of(1.0, 2.0)),
                    "copied values remain immutable after native retirement");
        }
    }
    private static List<Entry> physicalEntries(IncrementalContextContract.Mode mode,
                                               HostMovementModel hosted) {
        if (mode != IncrementalContextContract.Mode.MIXED)
            return List.of(
                new Entry("host.custom",
                          new Declared(new Revision(3, 1),
                                       description(mode == IncrementalContextContract.Mode.VOLUME)),
                          new Generation(100, List.of(2.0))));
        var entries = new ArrayList<Entry>();
        var keys = List.of("surface", "space", "transfer");
        for (int index = 0; index < 3; ++index) {
            if (index == 2 && hosted != null) {
                entries.add(new Entry(keys.get(index), new Hosted(new Revision(4, 2), hosted),
                                      new Generation(0, List.of(2.0))));
                continue;
            }
            var description = new MovementDescription(
                40, 100, 20, 2, 1, 0, 0, MovementMetric.SPATIAL,
                index == 0 ? Contact.CONTINUOUS_SUPPORT : Contact.ENDPOINT_SUPPORT,
                index == 0   ? EndpointSupport.REQUIRED
                : index == 1 ? EndpointSupport.FORBIDDEN
                             : EndpointSupport.ANY,
                OptionalDouble.of(100), false, Optional.empty());
            entries.add(new Entry(keys.get(index),
                                  new Declared(new Revision(index == 0   ? 3
                                                            : index == 1 ? 5
                                                                         : 4,
                                                            1),
                                               description),
                                  new Generation(index == 0   ? 3
                                                 : index == 1 ? 12
                                                              : 0,
                                                 List.of(2.0))));
        }
        return List.copyOf(entries);
    }
    private static NavigationProfile physicalProfile(IncrementalContextContract.Mode mode,
                                                     Selection selected) {
        if (mode == IncrementalContextContract.Mode.MIXED)
            return SourceCompositionContract.profile(42, Optional.empty(), null,
                                                     builder -> builder.movements(selected), null);
        try (var builder = NavigationContextContract.profileBuilder(
                 mode == IncrementalContextContract.Mode.VOLUME,
                 NavigationContextContract.chainSettings(work, 65536, 3, 65536))) {
            builder.movements(selected).repair(new NavigationProfile.RepairSettings(
                new Revision(202, 1), IncrementalStrategy.D_STAR_LITE, 1 << 20, 128));
            return builder.resolve(version);
        }
    }
    private static void repairMixedSelection(NavigationProfile profile) {
        try (var fixture = new IncrementalContextContract.Fixture(
                 IncrementalContextContract.Mode.MIXED, null, null);
             var request = fixture.context.agent(42, new AgentPlanRequest.Limits(4096))) {
            request.usingProfile(profile)
                .in(fixture.world(fixture.current()))
                .planning(fixture.world(new SourceCompositionContract.Host()))
                .from(fixture.initial())
                .goal(fixture.terminal());
            try (var session = request.openSession(revisions, work)) {
                SourceCompositionContract.repairJourney(session, fixture.mixed);
            }
        }
    }
    private static void drive(IncrementalContextContract.Mode mode, HostMovementModel hosted) {
        var keys = mode == IncrementalContextContract.Mode.MIXED
                       ? List.of("surface", "space", "transfer")
                       : List.of("host.custom");
        var captured = new ArrayList<MovementModel>();
        MovementCatalogue sourceModels;
        try (var original = catalogue(physicalEntries(mode, hosted))) {
            var entries = new ArrayList<Entry>();
            for (var key : keys) {
                var model = original.model(key, captureLimits).model().orElseThrow();
                captured.add(model);
                var generation = original.find(key, inspection).entry().orElseThrow().generation();
                entries.add(new Entry(key, new Hosted(model.info().model(), model), generation));
            }
            sourceModels = catalogue(entries);
        } finally {
            for (var model : captured)
                model.close();
        }
        try (var source = sourceModels;
             var fixture = new IncrementalContextContract.Fixture(mode, null, null)) {
            for (boolean repairing : new boolean[] {false, true}) {
                try (var selected = source.select(keys, List.of(), selectionLimits);
                     var profile = physicalProfile(mode, selected);
                     var request = fixture.context.agent(42, new AgentPlanRequest.Limits(4096))) {
                    selected.close();
                    if (repairing)
                        source.close();
                    if (repairing && mode == IncrementalContextContract.Mode.MIXED &&
                        hosted == null)
                        repairMixedSelection(profile);
                    request.usingProfile(profile)
                        .in(fixture.world(fixture.current()))
                        .from(fixture.initial())
                        .goal(fixture.terminal());
                    profile.close();
                    if (repairing) {
                        request.planning(fixture.world(fixture.current()));
                        try (var session = request.openSession(revisions, work)) {
                            request.close();
                            fixture.context.close();
                            if (hosted != null)
                                refuses(Status.AUTHORITY_UNRESOLVED, hosted::close);
                            NavigationContextContract.ready(session);
                            require(session.admit(new Revision(45, 2), work).committed(),
                                    "catalogue session admission " + mode);
                            fixture.drive(session.execution());
                        }
                    } else {
                        try (var plan = request.open(new Revision(22, 1), work)) {
                            request.close();
                            NavigationContextContract.ready(plan);
                            fixture.drive(plan.admit(new Revision(45, 1)));
                        }
                    }
                }
            }
        }
    }
    private static void publication() {
        for (var mode : IncrementalContextContract.Mode.values())
            drive(mode, null);
        var callbacks =
            new SourceCompositionContract.TransferModel(SourceCompositionContract.HostFailure.NONE);
        try (var model = HostMovementModel.create(new Revision(4, 2), false, 4096, callbacks);
             var watcher = catalogue(List.of(entry("watch", 4, 2)))) {
            callbacks.duringPrediction = () -> {
                refuses(Status.REENTRANT, model::close);
                refuses(Status.REENTRANT, watcher::close);
                refuses(Status.REENTRANT,
                        () -> watcher.share(NativeCatalogue.controls().shareBytes()));
            };
            System.gc();
            drive(IncrementalContextContract.Mode.MIXED, model);
            require(callbacks.predictions > 0 && callbacks.samples > 0 &&
                        callbacks.enclosures > 0 && watcher.inspect(65536).status() == Status.READY,
                    "host callbacks and owners survive refused close/share and GC");
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NavigationContext.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> {
            composition();
            commonComposition();
        }
        case "contracts" -> {
            contracts();
            commonContracts();
        }
        case "resources" -> {
            resources();
            commonResources();
        }
        case "ownership" -> {
            ownership();
            commonOwnership();
        }
        case "publication" -> publication();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("PASS public movement catalogue " + category);
    }
}
