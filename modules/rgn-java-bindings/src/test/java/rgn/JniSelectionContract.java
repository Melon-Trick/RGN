// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.JniModelOwnersContract.Host;
import rgn.JniModelOwnersContract.World;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.movement.catalogue.NativeSelection.Statistics;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementDescription;
import rgn.movement.catalogue.MovementCatalogue.Declared;
import rgn.movement.catalogue.MovementCatalogue.Entry;
import rgn.movement.catalogue.MovementCatalogue.Generation;
import rgn.movement.catalogue.MovementCatalogue.Hosted;
import rgn.movement.catalogue.MovementCatalogue.Patch;
import rgn.movement.preparation.PreparedMovement.SamplingLimits;
import rgn.navigation.configuration.ConfigurationIssue;
import rgn.navigation.configuration.MovementRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.JniModelOwnersContract.description;
import static rgn.JniModelOwnersContract.prepare;

/** Main owners and real physical consumers; no native test factory or C DTO. */
public final class JniSelectionContract {
    private static final long BYTES = 65536, WORK = 100000;
    private static final Revision MODEL = new Revision(Long.MIN_VALUE + 3, 9);
    private static final NativeSelection.Limits LIMITS =
        new NativeSelection.Limits(16, 256, 16, BYTES, BYTES, WORK, BYTES);
    private static final NativeModel.CreationLimits CREATE =
        new NativeModel.CreationLimits(BYTES, BYTES, 0, WORK);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> kind, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable error) {
            if (kind.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + kind.getSimpleName());
    }
    private static NativeCatalogue catalogue() {
        var row = new Entry("base", new Declared(new Revision(91, 1), description(false)),
                            new Generation(100, List.of(1.0, 2.0)));
        return NativeCatalogue
            .create(new Revision(90, 1), List.of(row),
                    new NativeCatalogue.Limits(16, 256, 16, BYTES, BYTES, WORK, BYTES))
            .catalogue()
            .orElseThrow();
    }
    private static Patch patch(String key, MovementDescription description) {
        return new Patch(
            new MovementRequest.Patch(
                key, Optional.of(new MovementRequest.Objective(new Revision(92, 2), 100, 200, -8)),
                Optional.of(new MovementRequest.Generation(50, List.of(2.0, 4.0)))),
            Optional.of(new Declared(MODEL, description)));
    }
    private static NativeSelection select(NativeCatalogue source, List<String> keys,
                                          List<Patch> patches) {
        var built = source.select(keys, patches, LIMITS);
        require(built.report().status() == Status.READY, "select " + built.report());
        return built.selection().orElseThrow();
    }
    private static void composition() {
        var unicode = "\u00e9\ud83d\ude80\u0000";
        var keys = new ArrayList<>(List.of(unicode, "base"));
        var input = patch(unicode, description(false));
        var patches = new ArrayList<>(List.of(input));
        try (var catalogue = catalogue(); var selection = select(catalogue, keys, patches)) {
            keys.clear();
            patches.clear();
            var info = selection.read(18, 2).values().orElseThrow();
            require(info.keys().equals(List.of(unicode, "base")), "exact owned UTF-8 keys");
            var captured = info.patches().getFirst();
            require(captured.values().equals(input.values()) &&
                        captured.definition().orElseThrow().model().equals(MODEL) &&
                        captured.definition().orElseThrow().description().orElseThrow().equals(
                            description(false)),
                    "all typed patch fields and description");
            var stats = selection.inspect().statistics();
            require(stats.items() == 3 && stats.keyBytes() == 18 && stats.durations() == 2 &&
                        stats.work() > stats.nativeWork(),
                    "combined native/conversion accounting");
            expect(UnsupportedOperationException.class, () -> info.keys().clear());
            expect(UnsupportedOperationException.class, () -> info.patches().clear());
            expect(UnsupportedOperationException.class,
                   () -> captured.values().generation().orElseThrow().durations().clear());
        }
        try (var catalogue = catalogue(); var empty = select(catalogue, List.of(), List.of())) {
            require(empty.read(0, 0).values().orElseThrow().keys().isEmpty(),
                    "explicit empty snapshot");
        }
    }
    @SuppressWarnings({"rawtypes", "unchecked"})
    private static <T> List<T> wrongItems(Object value) {
        // Deliberately violate generics to exercise the native type precondition.
        return (List)List.of(value);
    }
    private static void contracts() {
        try (var source = catalogue()) {
            expect(ClassCastException.class,
                   () -> source.select(wrongItems(1.0), List.of(), LIMITS));
        }

        try (var catalogue = catalogue()) {
            var bad = description(false);
            var invalid = new MovementDescription(
                -1, bad.maximumAcceleration(), bad.maximumRange(), bad.maximumDuration(),
                bad.costPerSecond(), bad.fixedCost(), bad.priority(), bad.metric(), bad.contact(),
                bad.endpoints(), bad.maximumControlAcceleration(), bad.poseFromWorld(),
                bad.transfer());
            try (var frozen =
                     select(catalogue, List.of("unknown"), List.of(patch("unknown", invalid)))) {
                require(
                    frozen.read(256, 16).values().orElseThrow().keys().equals(List.of("unknown")),
                    "capture does not resolve availability or certify physics");
                var refused = frozen.definitionModel(0, CREATE);
                require(refused.status() == Status.INVALID && refused.model().isEmpty(),
                        "real builder refuses physics");
                require(frozen.definitionModel(-1, CREATE).status() == Status.ABSENT &&
                            frozen.definitionModel(1, CREATE).status() == Status.ABSENT,
                        "no phantom definition");
            }
            var malformed = catalogue.select(List.of("bad\ud800"), List.of(), LIMITS);
            require(malformed.report().status() == Status.INVALID &&
                        malformed.selection().isEmpty(),
                    "malformed UTF-16 refuses atomically");
            var values = new MovementRequest.Patch("base", Optional.empty(), Optional.empty());
            try (var selection = select(catalogue, List.of("base"),
                                        List.of(new Patch(values, Optional.empty())))) {
                require(selection.definitionModel(0, CREATE).status() == Status.ABSENT,
                        "absent patch definition is not catalogue lookup or fake model");
            }
            var negative = new AbstractList<String>() {
                @Override
                public int size() {
                    return -1;
                }
                @Override
                public String get(int index) {
                    throw new AssertionError("negative count reached element");
                }
            };
            require(catalogue.select(negative, List.of(), LIMITS).report().status() ==
                        Status.INVALID,
                    "negative producer count before allocation");
            var missing = new AbstractList<String>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public String get(int index) {
                    return null;
                }
            };
            expect(NullPointerException.class, () -> catalogue.select(missing, List.of(), LIMITS));
            var cause = new IllegalStateException("selection source failure");
            var broken = new AbstractList<String>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public String get(int index) {
                    throw cause;
                }
            };
            try {
                catalogue.select(broken, List.of(), LIMITS);
                throw new AssertionError("missing failure");
            } catch (IllegalStateException actual) {
                require(actual == cause, "original input exception identity");
            }
            var changing = new AbstractList<String>() {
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
            var refused = catalogue.select(changing, List.of(), LIMITS);
            require(refused.report().issue() == ConfigurationIssue.INVALID &&
                        refused.selection().isEmpty(),
                    "size mutation refuses unpublished capture");
        }
    }
    private static void ownership() throws Exception {
        var catalogue = catalogue();
        var source = select(catalogue, List.of("base"), List.of(patch("base", description(false))));
        var handleBytes = source.inspect().statistics().handleBytes();
        var shared = source.share(handleBytes).selection().orElseThrow();
        catalogue.close();
        source.close();
        source.close();
        try (shared) {
            require(shared.read(256, 16).values().orElseThrow().patches().size() == 1,
                    "independent snapshot share");
            var failure = new AtomicReference<Throwable>();
            Thread.ofPlatform()
                .start(() -> {
                    try {
                        shared.inspect();
                    } catch (Throwable error) {
                        failure.set(error);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException, "Java Thread confinement");
        }
        expect(IllegalStateException.class, shared::inspect);
        expect(IllegalStateException.class, () -> select(catalogue, List.of(), List.of()));
        var host = NativeModel.hosted(MODEL, false, BYTES, new Host(),
                                      HostMovementModel.Capabilities.NONE);
        try (host; var parent = catalogue()) {
            var row =
                new Patch(new MovementRequest.Patch("base", Optional.empty(), Optional.empty()),
                          Optional.of(new Hosted(MODEL, host)));
            var attempted = new boolean[1];
            var entries = new AbstractList<Patch>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public Patch get(int index) {
                    expect(IllegalStateException.class, parent::close);
                    expect(IllegalStateException.class, host::close);
                    attempted[0] = true;
                    return row;
                }
            };
            try (var result = select(parent, List.of("base"), entries)) {
                require(attempted[0] && result.read(256, 16)
                                            .values()
                                            .orElseThrow()
                                            .patches()
                                            .getFirst()
                                            .definition()
                                            .orElseThrow()
                                            .description()
                                            .isEmpty(),
                        "opaque metadata without hidden owner");
            }
        }
        var virtualFailure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var parent = catalogue();
                     var selection = select(parent, List.of("base"), List.of())) {
                    Thread.sleep(1);
                    try (var sharedVirtual = selection.share(BYTES).selection().orElseThrow()) {
                        require(sharedVirtual.read(256, 0).status() == Status.READY,
                                "virtual capture after suspension");
                    }
                } catch (Throwable error) {
                    virtualFailure.set(error);
                }
            })
            .join();
        require(virtualFailure.get() == null, "virtual owner " + virtualFailure.get());
    }
    private static NativeSelection.Limits limits(long bytes, long conversion, long work,
                                                 long peer) {
        return new NativeSelection.Limits(16, 256, 16, bytes, conversion, work, peer);
    }
    private static void resources() {
        try (var catalogue = catalogue()) {
            var patches = List.of(patch("x", description(false)));
            Statistics measured;
            try (var value = select(catalogue, List.of("x"), patches)) {
                measured = value.inspect().statistics();
            }
            var exact = limits(measured.peakBytes(), measured.conversionPeakBytes(),
                               measured.work(), measured.handleBytes());
            try (var value =
                     catalogue.select(List.of("x"), patches, exact).selection().orElseThrow()) {
                require(value.read(2, 2).status() == Status.READY, "exact inspection caps");
                require(value.read(1, 2).values().isEmpty() && value.read(2, 1).values().isEmpty(),
                        "inspection caps before result publication");
                require(value.share(measured.handleBytes() - 1).report().status() ==
                            Status.MEMORY_LIMIT,
                        "share peer one short");
                require(value.definitionModel(0, new NativeModel.CreationLimits(BYTES, BYTES, 0, 0))
                                .status() == Status.WORK_LIMIT,
                        "definition creation explicit grant");
                require(value.definitionModel(0, new NativeModel.CreationLimits(BYTES, 0, 0, WORK))
                                .status() == Status.MEMORY_LIMIT,
                        "definition peer cap");
            }
            for (var reduced :
                 List.of(limits(measured.peakBytes() - 1, BYTES, WORK, BYTES),
                         limits(BYTES, measured.conversionPeakBytes() - 1, WORK, BYTES),
                         limits(BYTES, BYTES, WORK, measured.handleBytes() - 1))) {
                var failed = catalogue.select(List.of("x"), patches, reduced);
                require(failed.report().status() == Status.MEMORY_LIMIT &&
                            failed.selection().isEmpty(),
                        "one byte short " + failed.report());
            }
            var noWork = catalogue.select(List.of("x"), patches, limits(BYTES, BYTES, 0, BYTES));
            require(noWork.report().status() == Status.WORK_LIMIT &&
                        noWork.report().statistics().conversionPeakBytes() == 0,
                    "no descriptor allocation before item work admission");
            var shortWork = catalogue.select(List.of("x"), patches,
                                             limits(BYTES, BYTES, measured.work() - 1, BYTES));
            require(shortWork.report().status() == Status.WORK_LIMIT &&
                        shortWork.selection().isEmpty(),
                    "one credit short");
            var items =
                catalogue.select(List.of("x"), patches,
                                 new NativeSelection.Limits(1, 256, 16, BYTES, BYTES, WORK, BYTES));
            require(items.report().issue() == ConfigurationIssue.COLLECTION_LIMIT,
                    "combined item cap");
            var keys =
                catalogue.select(List.of("x"), patches,
                                 new NativeSelection.Limits(16, 1, 16, BYTES, BYTES, WORK, BYTES));
            require(keys.report().issue() == ConfigurationIssue.KEY_LIMIT, "aggregate key cap");
            var times =
                catalogue.select(List.of("x"), patches,
                                 new NativeSelection.Limits(16, 256, 1, BYTES, BYTES, WORK, BYTES));
            require(times.report().issue() == ConfigurationIssue.COLLECTION_LIMIT,
                    "aggregate duration cap");
        }
    }
    private static void consumers() {
        var callbacks = new Host();
        var host =
            NativeModel.hosted(MODEL, false, BYTES, callbacks, HostMovementModel.Capabilities.NONE);
        var parent = catalogue();
        var row = new Patch(new MovementRequest.Patch("base", Optional.empty(), Optional.empty()),
                            Optional.of(new Hosted(MODEL, host)));
        var selection = select(parent, List.of("base"), List.of(row));
        parent.close();
        host.close();
        var captured = selection.definitionModel(0, CREATE).model().orElseThrow();
        selection.close();
        try (captured; var prepared = prepare(captured, new World())) {
            var sampled = prepared.sample(1, new SamplingLimits(WORK, BYTES, 0));
            require(sampled.status() == Status.READY &&
                        sampled.sample().orElseThrow().state().position().x() == 1 &&
                        callbacks.samples > 0,
                    "actual shared extension executes after all setup owners close");
        }
        try (var catalogue = catalogue();
             var data =
                 select(catalogue, List.of("base"), List.of(patch("base", description(false))));
             var model = data.definitionModel(0, CREATE).model().orElseThrow();
             var prepared = prepare(model, new World())) {
            require(
                prepared.inspect(0).candidate().orElseThrow().phase().cost() == 5,
                "raw definition is real interpreter; objective resolution not silently applied");
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException("Unknown selection category");
        }
        System.out.println("PASS JNI selection " + args[1]);
    }
}
