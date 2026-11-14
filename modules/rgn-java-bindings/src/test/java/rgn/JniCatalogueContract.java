// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.JniModelOwnersContract.Host;
import rgn.JniModelOwnersContract.World;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.support.Utf8;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.GravityTransfer;
import rgn.movement.GravityTransfer.Interval;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.MovementModel;
import rgn.movement.MovementStatus;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.catalogue.MovementCatalogue.Declared;
import rgn.movement.catalogue.MovementCatalogue.Entry;
import rgn.movement.catalogue.MovementCatalogue.Generation;
import rgn.movement.catalogue.MovementCatalogue.Hosted;
import rgn.movement.catalogue.MovementCatalogue.InspectionLimits;
import rgn.navigation.configuration.MovementRequest.Issue;
import rgn.movement.preparation.PreparedMovement.SamplingLimits;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.JniModelOwnersContract.description;
import static rgn.JniModelOwnersContract.prepare;

/** Main JNI catalogue and real model/preparation consumers; no test native factory. */
public final class JniCatalogueContract {
    private static final long BYTES = 65536, WORK = 100000;
    private static final Revision CATALOGUE = new Revision(100, 1),
                                  MODEL = new Revision(Long.MIN_VALUE + 3, 9);
    private static final NativeCatalogue.Limits LIMITS =
        new NativeCatalogue.Limits(8, 256, 16, BYTES, BYTES, WORK, BYTES);
    private static final InspectionLimits READ = new InspectionLimits(256, 16, BYTES);
    private static final MovementModel.CaptureLimits CAPTURE =
        new MovementModel.CaptureLimits(BYTES, 256, BYTES);
    private static Entry entry(String key, Revision model) {
        return new Entry(key, new Declared(model, description(false)),
                         new Generation(100, List.of(1.0, 2.0)));
    }
    private static NativeCatalogue create(List<Entry> entries) {
        var build = NativeCatalogue.create(CATALOGUE, entries, LIMITS);
        require(build.report().status() == Status.READY, "catalogue build " + build.report());
        return build.catalogue().orElseThrow();
    }
    private static void require(boolean condition, String message) {
        if (!condition)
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
    private static void composition() {
        var unicode = "\u00e9\ud83d\ude80\u0000";
        require(Utf8.length(unicode) == 7, "standard UTF-8 size including supplementary/NUL");
        var declared = entry(unicode, MODEL);
        try (var catalogue = create(List.of(entry("z", new Revision(2, 1)), declared,
                                            entry("a", new Revision(3, 1))))) {
            var facts = catalogue.inspect();
            var stats = facts.statistics().orElseThrow();
            require(stats.entries() == 3 && stats.keyBytes() == 9 && facts.wireBytes() == 0,
                    "copied native counts");
            require(catalogue.entry(0, READ).entry().orElseThrow().key().equals("a"),
                    "native byte sort");
            var found = catalogue.find(unicode, new InspectionLimits(7, 2, BYTES));
            require(found.status() == Status.READY &&
                        found.entry().orElseThrow().key().equals(unicode),
                    "exact Unicode key roundtrip");
            require(found.entry().orElseThrow().description().orElseThrow().equals(
                        declared.definition() instanceof Declared d ? d.description() : null),
                    "all description fields");
            require(catalogue.find("absent", READ).status() == Status.ABSENT &&
                        catalogue.entry(-1, READ).status() == Status.ABSENT,
                    "absence without phantom entry");
            var changed = entry("z", new Revision(2, 2));
            try (var derived =
                     catalogue.derive(new Revision(100, 2), List.of(), List.of(changed), LIMITS)
                         .catalogue()
                         .orElseThrow()) {
                require(derived.inspect().statistics().orElseThrow().sharedEntries() == 2,
                        "unchanged entries shared");
                require(catalogue.find("z", READ).entry().orElseThrow().model().equals(
                            new Revision(2, 1)),
                        "source immutable");
                require(derived.find("z", READ).entry().orElseThrow().model().equals(
                            new Revision(2, 2)),
                        "new immutable version");
            }
        }
        var interval = new Interval(-10, 10);
        var rich = new MovementDescription(
            20, 100, 100, 10, 2, 1, 3, MovementMetric.GRAVITY_PLANE, Contact.TAKEOFF_AND_LANDING,
            EndpointSupport.REQUIRED, OptionalDouble.of(100), false,
            Optional.of(new GravityTransfer(interval, interval, interval, interval)));
        try (var catalogue = create(List.of(new Entry("transfer", new Declared(MODEL, rich),
                                                      new Generation(100, List.of(1.0)))))) {
            require(catalogue.find("transfer", READ)
                        .entry()
                        .orElseThrow()
                        .description()
                        .orElseThrow()
                        .equals(rich),
                    "optional physical blocks roundtrip");
        }
    }
    @SuppressWarnings({"rawtypes", "unchecked"})
    private static <T> List<T> wrongItems(Object value) {
        // Deliberately violate generics to exercise the native type precondition.
        return (List)List.of(value);
    }
    private static void contracts() {
        var wrong = new Entry("wrong", new Declared(MODEL, description(false)),
                              new Generation(100, wrongItems("not a double")));
        expect(ClassCastException.class,
               () -> NativeCatalogue.create(CATALOGUE, List.of(wrong), LIMITS));

        var duplicate = NativeCatalogue.create(
            CATALOGUE, List.of(entry("x", MODEL), entry("x", new Revision(5, 1))), LIMITS);
        require(duplicate.report().issue() == Issue.DUPLICATE_KEY &&
                    duplicate.catalogue().isEmpty(),
                "duplicate refuses atomically");
        var identity = NativeCatalogue.create(
            CATALOGUE, List.of(entry("a", MODEL), entry("b", MODEL)), LIMITS);
        require(identity.report().issue() == Issue.REVISION_CONFLICT &&
                    identity.catalogue().isEmpty(),
                "distinct models cannot reuse identity/revision");
        var malformed =
            NativeCatalogue.create(CATALOGUE, List.of(entry("bad\ud800", MODEL)), LIMITS);
        require(malformed.report().status() == Status.INVALID && malformed.catalogue().isEmpty(),
                "isolated surrogate refused");
        try (var catalogue = create(List.of(entry("x", MODEL)))) {
            require(catalogue
                            .derive(CATALOGUE, List.of(), List.of(entry("x", new Revision(5, 2))),
                                    LIMITS)
                            .report()
                            .issue() == Issue.REVISION_CONFLICT,
                    "changed catalogue revision required");
            require(catalogue
                            .derive(new Revision(100, 2), List.of(),
                                    List.of(entry("unknown", new Revision(5, 2))), LIMITS)
                            .report()
                            .issue() == Issue.UNKNOWN_KEY,
                    "unknown replacement refused");
            var missing = catalogue.model("unknown", CAPTURE);
            require(missing.status() == Status.ABSENT &&
                        missing.info().detail() == MovementStatus.UNAVAILABLE &&
                        missing.model().isEmpty(),
                    "capture absence has no movement result");
        }
        var negative = new AbstractList<Entry>() {
            @Override
            public int size() {
                return -1;
            }
            @Override
            public Entry get(int index) {
                throw new AssertionError("negative count reached element");
            }
        };
        require(NativeCatalogue.create(CATALOGUE, negative, LIMITS).report().status() ==
                    Status.INVALID,
                "negative producer count keeps invalid outcome");
        var missing = new AbstractList<Entry>() {
            @Override
            public int size() {
                return 1;
            }
            @Override
            public Entry get(int index) {
                return null;
            }
        };
        expect(NullPointerException.class,
               () -> NativeCatalogue.create(CATALOGUE, missing, LIMITS));
        var cause = new IllegalStateException("collection producer failure");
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
            NativeCatalogue.create(CATALOGUE, broken, LIMITS);
            throw new AssertionError("exception expected");
        } catch (IllegalStateException error) {
            require(error == cause, "original exception survives local frame");
        }
        MovementModel foreign = new MovementModel() {
            @Override
            public Info info() {
                return new Info(MODEL, MovementStatus.READY, 0, 0, 0, 0);
            }
            @Override
            public void close() {}
        };
        expect(
            IllegalArgumentException.class,
            ()
                -> NativeCatalogue.create(CATALOGUE,
                                          List.of(new Entry("foreign", new Hosted(MODEL, foreign),
                                                            new Generation(100, List.of(2.0)))),
                                          LIMITS));
        var closed = NativeModel.hosted(MODEL, false, BYTES, new Host(),
                                        HostMovementModel.Capabilities.NONE);
        closed.close();
        expect(IllegalStateException.class,
               ()
                   -> NativeCatalogue.create(CATALOGUE,
                                             List.of(new Entry("closed", new Hosted(MODEL, closed),
                                                               new Generation(100, List.of(2.0)))),
                                             LIMITS));
    }
    private static void ownership() throws Exception {
        try (var model = NativeModel.hosted(MODEL, false, BYTES, new Host(),
                                            HostMovementModel.Capabilities.NONE)) {
            var wrongThread = new AtomicReference<Throwable>();
            Thread.ofPlatform()
                .start(() -> {
                    try {
                        NativeCatalogue.create(
                            CATALOGUE,
                            List.of(new Entry("wrong-thread", new Hosted(MODEL, model),
                                              new Generation(100, List.of(2.0)))),
                            LIMITS);
                    } catch (Throwable failure) {
                        wrongThread.set(failure);
                    }
                })
                .join();
            require(wrongThread.get() instanceof WrongThreadException,
                    "native common source-owner check");
        }
        var source = create(List.of(entry("move", MODEL)));
        var shared = source.share(source.inspect().statistics().orElseThrow().handleBytes())
                         .catalogue()
                         .orElseThrow();
        var derived = source
                          .derive(new Revision(100, 2), List.of(entry("other", new Revision(8, 1))),
                                  List.of(), LIMITS)
                          .catalogue()
                          .orElseThrow();
        source.close();
        try (shared; derived) {
            require(shared.find("move", READ).status() == Status.READY &&
                        derived.inspect().statistics().orElseThrow().entries() == 2,
                    "captures after source close");
            var error = new AtomicReference<Throwable>();
            Thread.ofPlatform()
                .start(() -> {
                    try {
                        shared.find("move", READ);
                    } catch (Throwable failure) {
                        error.set(failure);
                    }
                })
                .join();
            require(error.get() instanceof WrongThreadException, "confined catalogue");
        }
        expect(IllegalStateException.class, () -> shared.inspect());
        var host = NativeModel.hosted(MODEL, false, BYTES, new Host(),
                                      HostMovementModel.Capabilities.NONE);
        var base = create(List.of(
            new Entry("move", new Hosted(MODEL, host), new Generation(100, List.of(1.0, 2.0)))));
        var attempted = new boolean[1];
        var reentrant = new AbstractList<Entry>() {
            @Override
            public int size() {
                return 1;
            }
            @Override
            public Entry get(int index) {
                expect(IllegalStateException.class, base::close);
                expect(IllegalStateException.class, host::close);
                attempted[0] = true;
                return new Entry("alias", new Hosted(MODEL, host),
                                 new Generation(100, List.of(2.0)));
            }
        };
        try (host; base; var child = base.derive(new Revision(100, 2), reentrant, List.of(), LIMITS)
                                         .catalogue()
                                         .orElseThrow()) {
            require(attempted[0] && base.inspect().statistics().orElseThrow().entries() == 1,
                    "common Call barrier protects all sources");
            require(child.inspect().statistics().orElseThrow().externalModels() == 2,
                    "same shared model alias accepted");
        }
        var virtualFailure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var catalogue = create(List.of(entry("x", MODEL)))) {
                    Thread.sleep(1);
                    var derivedVirtual =
                        catalogue.derive(new Revision(100, 2), List.of(), List.of(), LIMITS)
                            .catalogue()
                            .orElseThrow();
                    try (derivedVirtual) {
                        require(derivedVirtual.find("x", READ).status() == Status.READY,
                                "virtual source capture");
                    }
                } catch (Throwable error) {
                    virtualFailure.set(error);
                }
            })
            .join();
        require(virtualFailure.get() == null, "virtual thread " + virtualFailure.get());
    }
    private static NativeCatalogue.Limits limits(long bytes, long conversion, long work,
                                                 long peer) {
        return new NativeCatalogue.Limits(8, 256, 16, bytes, conversion, work, peer);
    }
    private static void projections() {
        var controls = NativeCatalogue.controls();
        require(controls.peerBytes() > 0 && controls.readBytes() > 0 && controls.modelBytes() > 0 &&
                    controls.durationBytes() == Double.BYTES,
                "controls derive actual native shapes");
        var unicode = "\u00e9\ud83d\ude80\u0000";
        var keyBytes = Utf8.length(unicode);
        var output = controls.readBytes() + keyBytes + 2 * controls.durationBytes();
        var lookup = output + keyBytes;
        try (var catalogue = create(List.of(entry(unicode, MODEL)))) {
            var zero = catalogue.entry(0, new InspectionLimits(256, 16, 0));
            require(zero.status() == Status.MEMORY_LIMIT && zero.entry().isEmpty() &&
                        zero.wireBytes() == 0,
                    "zero refuses before frame admission");
            var exact = catalogue.entry(0, new InspectionLimits(keyBytes, 2, output));
            require(exact.status() == Status.READY && exact.wireBytes() == output &&
                        exact.entry().orElseThrow().key().equals(unicode),
                    "indexed exact fixed/key/durations projection");
            var shortOutput = catalogue.entry(0, new InspectionLimits(keyBytes, 2, output - 1));
            require(shortOutput.status() == Status.MEMORY_LIMIT && shortOutput.entry().isEmpty() &&
                        shortOutput.wireBytes() <= output - 1,
                    "no partially published output");
            var found = catalogue.find(unicode, new InspectionLimits(keyBytes, 2, lookup));
            require(found.status() == Status.READY && found.wireBytes() == lookup,
                    "lookup key and output share one cap");
            var shortLookup =
                catalogue.find(unicode, new InspectionLimits(keyBytes, 2, lookup - 1));
            require(shortLookup.status() == Status.MEMORY_LIMIT && shortLookup.entry().isEmpty() &&
                        shortLookup.wireBytes() <= lookup - 1,
                    "combined cap one short");
            var inputShort = catalogue.find(
                unicode, new InspectionLimits(keyBytes, 2, controls.readBytes() + keyBytes - 1));
            require(inputShort.status() == Status.MEMORY_LIMIT && inputShort.entry().isEmpty(),
                    "supplementary UTF-8 and NUL input bounded before allocation");
            var absent = catalogue.find("missing", READ);
            require(absent.status() == Status.ABSENT && absent.entry().isEmpty() &&
                        absent.wireBytes() == controls.readBytes() + Utf8.length("missing"),
                    "absent lookup reports admitted input without output");
            var invalid = catalogue.find("bad\ud800", READ);
            require(invalid.status() == Status.INVALID && invalid.entry().isEmpty(),
                    "invalid scalar refuses rather than bypassing UTF-8 accounting");
            var captureBytes = controls.modelBytes() + keyBytes;
            var zeroCapture =
                catalogue.model(unicode, new MovementModel.CaptureLimits(BYTES, keyBytes, 0));
            require(zeroCapture.status() == Status.MEMORY_LIMIT && zeroCapture.model().isEmpty() &&
                        zeroCapture.info().wireBytes() == 0 &&
                        zeroCapture.info().conversionPeakBytes() == 0,
                    "no model or key allocation for refused frame");
            var shortCapture = catalogue.model(
                unicode, new MovementModel.CaptureLimits(BYTES, keyBytes, captureBytes - 1));
            require(shortCapture.status() == Status.MEMORY_LIMIT &&
                        shortCapture.model().isEmpty() &&
                        shortCapture.info().wireBytes() <= captureBytes - 1,
                    "capture combined projection one short");
            var capture = catalogue.model(
                unicode, new MovementModel.CaptureLimits(BYTES, keyBytes, captureBytes));
            require(capture.status() == Status.READY &&
                        capture.info().wireBytes() == captureBytes &&
                        capture.info().conversionPeakBytes() == keyBytes,
                    "exact capture reports actual UTF-8 conversion");
            var model = capture.model().orElseThrow();
            require(model.info() == capture.info(), "single copied native info publication");
            model.close();
            require(model.info().wireBytes() == captureBytes, "copied info remains after close");
            var missingModel = catalogue.model("missing", CAPTURE);
            require(missingModel.status() == Status.ABSENT && missingModel.model().isEmpty() &&
                        missingModel.info().wireBytes() ==
                            controls.modelBytes() + Utf8.length("missing"),
                    "absent capture has no owner and truthful projection");
        }
    }
    private static void resources() {
        projections();
        var input = List.of(entry("move", MODEL));
        var noWork = NativeCatalogue.create(CATALOGUE, input, limits(BYTES, BYTES, 0, BYTES));
        require(noWork.report().status() == Status.WORK_LIMIT &&
                    noWork.report().statistics().orElseThrow().conversionPeakBytes() == 0,
                "no row allocation before conversion work admission");
        MovementCatalogue.Statistics measured;
        try (var catalogue = create(input)) {
            measured = catalogue.inspect().statistics().orElseThrow();
        }
        var exact = limits(measured.peakBytes(), measured.conversionPeakBytes(), measured.work(),
                           measured.handleBytes());
        var result = NativeCatalogue.create(CATALOGUE, input, exact);
        require(result.report().status() == Status.READY,
                "exact native budgets " + result.report());
        try (var catalogue = result.catalogue().orElseThrow()) {
            require(catalogue.share(measured.handleBytes() - 1).report().status() ==
                        Status.MEMORY_LIMIT,
                    "share peer one short");
            try (var share = catalogue.share(measured.handleBytes()).catalogue().orElseThrow()) {
                require(share.inspect().statistics().orElseThrow().work() == 0,
                        "share no rebuild/grant");
            }
            var captured = catalogue.model("move", CAPTURE);
            var handle = captured.info().handleBytes();
            captured.model().orElseThrow().close();
            require(catalogue.model("move", new MovementModel.CaptureLimits(handle - 1, 256, BYTES))
                            .status() == Status.MEMORY_LIMIT,
                    "model peer one short");
            require(catalogue.find("move", new InspectionLimits(3, 16, BYTES)).status() ==
                        Status.MEMORY_LIMIT,
                    "key quota");
            require(catalogue.entry(0, new InspectionLimits(256, 1, BYTES)).status() ==
                        Status.MEMORY_LIMIT,
                    "output durations quota");
        }
        require(
            NativeCatalogue
                    .create(CATALOGUE, input, limits(measured.peakBytes() - 1, BYTES, WORK, BYTES))
                    .report()
                    .status() == Status.MEMORY_LIMIT,
            "kernel payload one short");
        require(NativeCatalogue
                        .create(CATALOGUE, input,
                                limits(BYTES, measured.conversionPeakBytes() - 1, WORK, BYTES))
                        .report()
                        .status() == Status.MEMORY_LIMIT,
                "conversion one short");
        require(NativeCatalogue
                        .create(CATALOGUE, input, limits(BYTES, BYTES, measured.work() - 1, BYTES))
                        .report()
                        .status() == Status.WORK_LIMIT,
                "work one short");
        require(NativeCatalogue
                        .create(CATALOGUE, input,
                                limits(BYTES, BYTES, WORK, measured.handleBytes() - 1))
                        .report()
                        .status() == Status.MEMORY_LIMIT,
                "creation peer one short");
        require(NativeCatalogue
                        .create(CATALOGUE, input,
                                new NativeCatalogue.Limits(0, 256, 16, BYTES, BYTES, WORK, BYTES))
                        .report()
                        .issue() == Issue.ENTRY_LIMIT,
                "entries admission");
        require(NativeCatalogue
                        .create(CATALOGUE, input,
                                new NativeCatalogue.Limits(8, 256, 1, BYTES, BYTES, WORK, BYTES))
                        .report()
                        .issue() == Issue.DURATION_LIMIT,
                "durations admission");
    }
    private static void consumers() {
        var host = NativeModel.hosted(MODEL, false, BYTES, new Host(),
                                      HostMovementModel.Capabilities.NONE);
        var source = create(
            List.of(new Entry("move", new Hosted(MODEL, host), new Generation(100, List.of(2.0)))));
        host.close();
        var copied = source.share(BYTES).catalogue().orElseThrow();
        source.close();
        var model = copied.model("move", CAPTURE).model().orElseThrow();
        copied.close();
        var world = new World();
        var prepared = prepare(model, world);
        model.close();
        try (prepared) {
            require(prepared.sample(1, new SamplingLimits(WORK, BYTES, 0)).status() == Status.READY,
                    "model and callbacks retained independently of source/catalogue/share");
            world.source = new Revision(7, 3);
            require(prepared.sample(1, new SamplingLimits(WORK, BYTES, 0)).status() == Status.STALE,
                    "physical current source still authoritative");
        }
        var declared = create(List.of(entry("move", MODEL)));
        var capture = declared.model("move", CAPTURE).model().orElseThrow();
        declared.close();
        try (capture; var value = prepare(capture, new World())) {
            require(value.inspect(0).status() == Status.READY,
                    "declarative catalogue model real preparation");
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
        default -> throw new IllegalArgumentException("Unknown category");
        }
        System.out.println("JNI catalogue " + args[1] + ": OK");
    }
}
