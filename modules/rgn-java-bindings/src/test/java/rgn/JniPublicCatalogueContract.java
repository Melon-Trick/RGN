// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import com.sun.management.ThreadMXBean;
import java.lang.management.ManagementFactory;
import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.movement.BoundModel;
import rgn.internal.jni.navigation.profile.BoundProfile;
import rgn.navigation.profile.NavigationProfile.ModelCaptureLimits;
import rgn.internal.jni.movement.catalogue.BoundCatalogue;
import rgn.internal.jni.movement.catalogue.BoundSelection;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.catalogue.MovementCatalogue.Reach;
import rgn.movement.catalogue.MovementCatalogue.CatalogueException;
import rgn.movement.catalogue.MovementCatalogue.Declared;
import rgn.movement.catalogue.MovementCatalogue.Entry;
import rgn.movement.catalogue.MovementCatalogue.Generation;
import rgn.movement.catalogue.MovementCatalogue.Hosted;
import rgn.movement.catalogue.MovementCatalogue.InspectionLimits;
import rgn.movement.catalogue.MovementCatalogue.Limits;
import rgn.movement.catalogue.MovementCatalogue.Patch;
import rgn.movement.catalogue.MovementCatalogue.SelectionLimits;
import rgn.movement.preparation.PreparedMovement.SamplingLimits;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.JniModelOwnersContract.description;
import static rgn.JniModelOwnersContract.prepare;

/** Public contracts on actual JNI owners; default factories switch with their remaining consumers. */
public final class JniPublicCatalogueContract {
    private static final long BYTES = 65536, WORK = 100000;
    private static final Revision VERSION = new Revision(90, 1), MODEL = new Revision(91, 1);
    private static final Limits LIMITS = new Limits(8, 4096, 32, BYTES, BYTES, WORK, BYTES);
    private static final InspectionLimits READ = new InspectionLimits(4096, 32, BYTES);
    private static final SelectionLimits SELECT = new SelectionLimits(8, 4096, 32, BYTES);
    private static final NativeSelection.Limits CAPTURE =
        new NativeSelection.Limits(16, 8192, 64, BYTES, BYTES, WORK, BYTES);
    private static Entry entry(String key, Revision model) {
        return new Entry(key, new Declared(model, description(false)),
                         new Generation(100, List.of(1.0, 2.0)));
    }
    private static BoundCatalogue catalogue() {
        return (BoundCatalogue)BoundCatalogue.create(VERSION, List.of(entry("base", MODEL)), LIMITS)
            .catalogue()
            .orElseThrow();
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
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
    private static void refused(Status status, Runnable action) {
        try {
            action.run();
        } catch (CatalogueException error) {
            require(error.status() == status, "catalogue status " + error.status());
            return;
        }
        throw new AssertionError("Expected " + status);
    }
    private static void reach() {
        var durations = List.of(1.0, 2.0);
        var original = description(false);
        for (var metric : MovementMetric.values()) {
            var spec = new MovementDescription(20, 100, 2.3, 10, 2, 1, 3, metric, original.contact(),
                original.endpoints(), original.maximumControlAcceleration(), false, Optional.empty());
            var entry = new Entry("base", new Declared(MODEL, spec), Generation.automatic(durations));
            try (var source = MovementCatalogue.create(VERSION, List.of(entry), LIMITS)
                                  .catalogue().orElseThrow()) {
                var value = source.find("base", READ).entry().orElseThrow().generation();
                require(value.reach() == Reach.FROM_MODEL && value.durations().equals(durations) &&
                            value.maximumDistance() == (metric == MovementMetric.SPATIAL ? 2.3 :
                                                                                         Double.MAX_VALUE),
                        "Native model distance under " + metric);
                var policy = MovementRequest.Generation.automatic(durations);
                var patch = new Patch(new MovementRequest.Patch("base", Optional.empty(),
                        Optional.of(policy)), Optional.empty());
                try (var selection = (BoundSelection)source.select(List.of("base"), List.of(patch), SELECT);
                     var captured = selection.capture(CAPTURE).selection().orElseThrow()) {
                    var values = captured.read(4096, 32).values().orElseThrow();
                    require(values.patches().getFirst().values().generation().orElseThrow().equals(policy),
                            "Policy survives native capture before resolution");
                }
            }
        }
        try (var host = BoundModel.hosted(MODEL, false, BYTES, new JniModelOwnersContract.Host(),
                                          HostMovementModel.Capabilities.NONE)) {
            var entry = new Entry("base", new Hosted(MODEL, host), Generation.automatic(durations));
            var rejected = MovementCatalogue.create(VERSION, List.of(entry), LIMITS);
            require(rejected.catalogue().isEmpty() && rejected.report().status() == Status.UNSUPPORTED,
                    "No inferred reach for an opaque host model " + rejected.report());
        }
    }

    private static void composition() {
        reach();
        var unicode = "\u00e9\ud83d\ude80\u0000";
        try (var source =
                 (BoundCatalogue)BoundCatalogue
                     .create(VERSION,
                             List.of(entry(unicode, MODEL), entry("base", new Revision(92, 1))),
                             LIMITS)
                     .catalogue()
                     .orElseThrow()) {
            var controls = NativeCatalogue.controls();
            require(source.inspect(controls.reportBytes()).wireBytes() == controls.reportBytes(),
                    "inspection uses its operation frame");
            require(source.find(unicode, READ).entry().orElseThrow().key().equals(unicode),
                    "public Unicode value contract");
            try (var child = source
                                 .derive(new Revision(90, 2), List.of(),
                                         List.of(entry(unicode, new Revision(91, 2))), LIMITS)
                                 .catalogue()
                                 .orElseThrow();
                 var share = source.share(controls.shareBytes())) {
                require(child.find(unicode, READ).entry().orElseThrow().model().revision() == 2 &&
                            share.find(unicode, READ).entry().orElseThrow().model().revision() == 1,
                        "immutable versions and actual native share");
            }
            var keys = new ArrayList<>(List.of("base", unicode));
            var patches = new ArrayList<Patch>();
            try (var selection = source.select(keys, patches, SELECT)) {
                keys.clear();
                patches.add(
                    new Patch(new MovementRequest.Patch("base", Optional.empty(), Optional.empty()),
                              Optional.empty()));
                require(selection.keys().equals(List.of("base", unicode)) &&
                            selection.patches().isEmpty() && selection.limits().equals(SELECT),
                        "bounded immutable setup copies");
                expect(UnsupportedOperationException.class, () -> selection.keys().clear());
            }
            try (var unknown =
                     (BoundSelection)source.select(List.of("unknown"), List.of(), SELECT)) {
                require(unknown.keys().equals(List.of("unknown")),
                        "setup does not pretend to resolve membership");
                var captured = unknown.capture(CAPTURE);
                require(captured.report().status() == Status.READY, "raw native setup capture");
                try (var nativeValue = captured.selection().orElseThrow()) {
                    var profile = JniProfileContract.profileFromSelection(nativeValue, WORK);
                    require(profile.report().status() != Status.READY &&
                                profile.profile().isEmpty(),
                            "unknown membership refused by actual profile resolver");
                }
            }
        }
    }
    @SuppressWarnings({"rawtypes", "unchecked"})
    private static <T> List<T> wrong(Object value) {
        return (List)List.of(value);
    }
    private static void contracts() {
        try (var source = catalogue()) {
            refused(Status.INVALID, () -> source.select(List.of("bad\ud800"), List.of(), SELECT));
            refused(Status.INVALID, () -> source.select(List.of(""), List.of(), SELECT));
            expect(ClassCastException.class, () -> source.select(wrong(17), List.of(), SELECT));
            var changed = new AbstractList<String>() {
                int count = 1;
                @Override
                public int size() {
                    return count;
                }
                @Override
                public String get(int index) {
                    count = 2;
                    return "base";
                }
            };
            refused(Status.INVALID, () -> source.select(changed, List.of(), SELECT));
            var cause = new IllegalStateException("producer cause");
            var broken = new AbstractList<Entry>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public Entry get(int index) {
                    throw cause;
                }
            };
            try {
                source.derive(new Revision(90, 2), broken, List.of(), LIMITS);
                throw new AssertionError("Expected producer cause");
            } catch (IllegalStateException error) {
                require(error == cause, "original native conversion cause preserved");
            }
            var duplicate =
                source.derive(new Revision(90, 2), List.of(entry("base", new Revision(92, 1))),
                              List.of(), LIMITS);
            require(duplicate.report().status() != Status.READY && duplicate.catalogue().isEmpty(),
                    "no phantom owner for refused native version");
            require(source.find("base", READ).status() == Status.READY,
                    "source intact after refusal");
        }
    }
    private static void ownership() throws Exception {
        var source = catalogue();
        var selected = (BoundSelection)source.select(List.of("base"), List.of(), SELECT);
        source.close();
        source.close();
        try (selected) {
            require(selected.keys().equals(List.of("base")),
                    "selection owns independent directory");
            var threadFailure = new AtomicReference<Throwable>();
            Thread.ofPlatform()
                .start(() -> {
                    try {
                        selected.keys();
                    } catch (Throwable error) {
                        threadFailure.set(error);
                    }
                })
                .join();
            require(threadFailure.get() instanceof CatalogueException error &&
                        error.status() == Status.WRONG_THREAD,
                    "public selection thread status");
            try (var snapshot = selected.capture(CAPTURE).selection().orElseThrow()) {
                selected.close();
                require(
                    snapshot.read(4096, 32).values().orElseThrow().keys().equals(List.of("base")),
                    "native capture survives public setup close");
            }
            expect(IllegalStateException.class, selected::keys);
        }
        expect(IllegalStateException.class, () -> source.inspect(0));
        try (var base = catalogue()) {
            var rows = new AbstractList<Entry>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public Entry get(int index) {
                    require(base.inspect(BYTES).status() == Status.REENTRANT,
                            "shared Call barrier");
                    refused(Status.REENTRANT, base::close);
                    return entry("other", new Revision(92, 1));
                }
            };
            try (var child = base.derive(new Revision(90, 2), rows, List.of(), LIMITS)
                                 .catalogue()
                                 .orElseThrow()) {
                require(child.inspect(BYTES).statistics().orElseThrow().entries() == 2,
                        "reentrant refusals don't retire source");
            }
            var threadFailure = new AtomicReference<Throwable>();
            Thread.ofPlatform()
                .start(() -> {
                    try {
                        base.close();
                    } catch (Throwable error) {
                        threadFailure.set(error);
                    }
                })
                .join();
            require(threadFailure.get() instanceof CatalogueException error &&
                        error.status() == Status.WRONG_THREAD,
                    "public catalogue close confinement");
        }
    }
    private static Limits wire(long maximum) {
        return new Limits(8, 4096, 32, BYTES, BYTES, WORK, maximum);
    }
    private static void resources() {
        var controls = NativeCatalogue.controls();
        var input = List.of(entry("base", MODEL));
        var zero = BoundCatalogue.create(VERSION, input, wire(0));
        require(zero.report().status() == Status.MEMORY_LIMIT && zero.catalogue().isEmpty() &&
                    zero.report().wireBytes() == 0,
                "zero build projection before payload");
        var measured = BoundCatalogue.create(VERSION, input, LIMITS);
        try (var source = measured.catalogue().orElseThrow()) {
            long bytes = measured.report().wireBytes();
            require(bytes == controls.buildBytes() +
                                 measured.report().statistics().orElseThrow().conversionPeakBytes(),
                    "actual frame plus bounded native conversion peak");
            try (var exact =
                     BoundCatalogue.create(VERSION, input, wire(bytes)).catalogue().orElseThrow()) {
                require(exact.inspect(BYTES).status() == Status.READY, "exact build cap");
            }
            var shortBuild = BoundCatalogue.create(VERSION, input, wire(bytes - 1));
            require(shortBuild.report().status() == Status.MEMORY_LIMIT &&
                        shortBuild.catalogue().isEmpty() &&
                        shortBuild.report().wireBytes() <= bytes - 1,
                    "one short refuses atomically");
            require(source.inspect(controls.reportBytes() - 1).status() == Status.MEMORY_LIMIT &&
                        source.inspect(0).wireBytes() == 0,
                    "inspection caps");
            refused(Status.MEMORY_LIMIT, () -> source.share(controls.shareBytes() - 1));
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> source.select(List.of("base"), List.of(),
                                         new SelectionLimits(8, 4096, 32, 0)));
            var huge = new AbstractList<String>() {
                @Override
                public int size() {
                    return Integer.MAX_VALUE;
                }
                @Override
                public String get(int index) {
                    throw new AssertionError("unbounded capture");
                }
            };
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> source.select(huge, List.of(),
                                         new SelectionLimits(Integer.MAX_VALUE, 4096, 32, BYTES)));
            long keyOnlyBytes = controls.selectionBytes() + controls.selectionKeyBytes() + 4;
            try (var setup = source.select(new SelectionLimits(1, 4, 0, keyOnlyBytes), "base")) {
                require(setup.keys().equals(List.of("base")), "exact selection-only wire budget");
            }
            refused(Status.MEMORY_LIMIT,
                    () -> source.select(new SelectionLimits(1, 4, 0, keyOnlyBytes - 1), "base"));
            try (var setup = source.select(new SelectionLimits(1, 4, 2, keyOnlyBytes), "base");
                 var builder = ProfileCompositionContract.builder(
                     NativeProfile.builder(ProfileCompositionContract.settings()));
                 var profile = builder.movements(setup).resolve(VERSION)) {
                require(profile.movementConfiguration().selected() == 1,
                        "profile resolves the selected entry at its exact duration cap");
            }
            try (var setup = source.select(new SelectionLimits(1, 4, 1, keyOnlyBytes), "base");
                 var builder = ProfileCompositionContract.builder(
                     NativeProfile.builder(ProfileCompositionContract.settings()))) {
                try (var unexpected = builder.movements(setup).resolve(VERSION)) {
                    throw new AssertionError("profile ignored the selection duration cap");
                } catch (PlanningException failure) {
                    require(failure.report().status() == Status.MEMORY_LIMIT,
                            "a selection one duration short refuses resolution");
                }
            }
            var patches = List.of(
                new Patch(new MovementRequest.Patch(
                              "base", Optional.empty(),
                              Optional.of(new MovementRequest.Generation(100, List.of(1.0, 2.0)))),
                          Optional.empty()),
                new Patch(new MovementRequest.Patch(
                              "next", Optional.empty(),
                              Optional.of(new MovementRequest.Generation(100, List.of(1.0, 2.0)))),
                          Optional.empty()));
            long selectionBytes = controls.selectionBytes() + 2 * controls.selectionKeyBytes() +
                                  2 * controls.selectionPatchBytes() + 16 +
                                  4 * controls.durationBytes();
            var selectionLimits = new SelectionLimits(2, 4, 2, selectionBytes);
            try (var setup = (BoundSelection)source.select(List.of("base", "next"), patches,
                                                           selectionLimits)) {
                require(setup.keys().size() == 2 && setup.patches().size() == 2,
                        "setup caps per list/key/generation, not native aggregate caps");
                var capture =
                    setup.capture(new NativeSelection.Limits(2, 16, 4, BYTES, BYTES, WORK, BYTES));
                require(capture.report().status() == Status.MEMORY_LIMIT &&
                            capture.selection().isEmpty(),
                        "explicit snapshot aggregate item quota is never silently enlarged");
            }
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> source.select(List.of("base", "next"), patches,
                                         new SelectionLimits(2, 4, 2, selectionBytes - 1)));
            var noWork = BoundCatalogue.create(VERSION, input,
                                               new Limits(8, 4096, 32, BYTES, BYTES, 0, BYTES));
            require(noWork.report().status() == Status.WORK_LIMIT &&
                        noWork.report().statistics().orElseThrow().conversionPeakBytes() == 0,
                    "no row allocation or grant renewal before work admission");
        }
    }
    private static void consumers() {
        var modelRevision = new Revision(Long.MIN_VALUE + 3, 9);
        try (var host =
                 BoundModel.hosted(modelRevision, false, BYTES, new JniModelOwnersContract.Host(),
                                   HostMovementModel.Capabilities.NONE)) {
            var source = BoundCatalogue
                             .create(VERSION,
                                     List.of(new Entry("base", new Hosted(modelRevision, host),
                                                       new Generation(100, List.of(2.0)))),
                                     LIMITS)
                             .catalogue()
                             .orElseThrow();
            var setup = (BoundSelection)source.select(List.of("base"), List.of(), SELECT);
            source.close();
            expect(PlanningException.class, host::close);
            var capture = setup.capture(CAPTURE);
            require(capture.report().status() == Status.READY, "actual setup snapshot");
            var snapshot = capture.selection().orElseThrow();
            setup.close();
            long remaining = WORK - capture.report().statistics().work();
            var noWork = JniProfileContract.profileFromSelection(snapshot, 0);
            require(noWork.report().status() == Status.WORK_LIMIT && noWork.profile().isEmpty(),
                    "profile does not receive an implicit renewed grant");
            var built = JniProfileContract.profileFromSelection(snapshot, remaining);
            require(built.report().status() == Status.READY,
                    "profile resolver receives explicit remainder");
            snapshot.close();
            try (var profile = built.profile().orElseThrow();
                 var model = BoundProfile.adopt(profile)
                                 .modelAt(0, new ModelCaptureLimits(BYTES, BYTES, WORK))
                                 .model()
                                 .orElseThrow();
                 var prepared = prepare(model, new JniModelOwnersContract.World())) {
                require(prepared.sample(1, new SamplingLimits(WORK, BYTES, 0)).status() ==
                            Status.READY,
                        "profile model drives real physical preparation after setup/source close");
            }
        }
    }
    private static void measure(Generation generation, int iterations) {
        var entries = List.of(new Entry("base", new Declared(MODEL, description(false)), generation));
        var bean = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        long id = Thread.currentThread().threadId();
        for (int i = 0; i < iterations; ++i) {
            long bytes = bean.getThreadAllocatedBytes(id), cpu = bean.getCurrentThreadCpuTime();
            long start = System.nanoTime();
            var build = BoundCatalogue.create(VERSION, entries, LIMITS);
            try (var source = build.catalogue().orElseThrow()) {
                var value = source.find("base", READ).entry().orElseThrow();
                require(value.generation().maximumDistance() == 100 &&
                            value.generation().reach() == generation.reach() &&
                            value.generation().durations().equals(generation.durations()),
                        "resolved generation");
            }
            long elapsed = System.nanoTime() - start;
            cpu = bean.getCurrentThreadCpuTime() - cpu;
            bytes = bean.getThreadAllocatedBytes(id) - bytes;
            var stats = build.report().statistics().orElseThrow();
            System.out.println("sample " + elapsed + " " + cpu + " " + bytes + " " + stats.work() +
                               " " + stats.peakBytes() + " " + stats.residentBytes());
        }
    }

    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "automatic" -> measure(Generation.automatic(List.of(1.0, 2.0)), Integer.parseInt(args[2]));
        case "explicit" -> measure(new Generation(100, List.of(1.0, 2.0)), Integer.parseInt(args[2]));
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI public catalogue " + args[1] + ": passed");
    }
}
