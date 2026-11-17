// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.BoundModel;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.NativePrepared;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Contact;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel;
import rgn.movement.MovementStatus;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.PreparedMovement;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Public model facades: one native trace/callback root and real native consumers. */
public final class JniPublicModelContract {
    private static final long BYTES = 1 << 20, WORK = 1000000;
    private static final Revision SOURCE = new Revision(7, 2),
                                  MODEL = new Revision(Long.MIN_VALUE + 3, 9);
    private static final MovementModel.Limits LIMITS =
        new MovementModel.Limits(BYTES, BYTES, WORK, BYTES);
    private static final PreparedMovement.SamplingLimits SAMPLE =
        new PreparedMovement.SamplingLimits(WORK, BYTES, 0);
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
        } catch (PlanningException value) {
            require(value.report().status() == status, "typed refusal " + value.report());
            return;
        }
        throw new AssertionError("Expected " + status);
    }
    private static SampledMovement trace() {
        var request = JniModelOwnersContract.request();
        var mid = new State(new Vec3(1, 0, 0), request.initial().velocity(),
                            request.initial().support(), 8);
        return new SampledMovement(
            MODEL, request.initial(),
            List.of(new SampledMovementStep(mid, new Bounds(new Vec3(0, 0, 0), new Vec3(1, 0, 0))),
                    new SampledMovementStep(request.terminal(),
                                            new Bounds(new Vec3(1, 0, 0), new Vec3(2, 0, 0)))),
            Contact.ENDPOINT_SUPPORT, 7, 1, BYTES);
    }
    private static HostMovementModel hosted(JniModelOwnersContract.Host host) {
        return BoundModel.hosted(MODEL, false, BYTES, host, HostMovementModel.Capabilities.NONE);
    }
    private static void creation() {
        var build =
            MovementModel.sampled(SOURCE, JniModelOwnersContract.request().body(), trace(), LIMITS);
        require(build.status() == Status.READY, "real trace creation " + build);
        try (var model = build.model().orElseThrow();
             var prepared =
                 JniModelOwnersContract.prepare(model, new JniModelOwnersContract.World())) {
            require(model.info() == build.info() && model.info().wireBytes() > 0 &&
                        model.info().model().equals(MODEL),
                    "same immutable public report");
            require(prepared.sample(1, SAMPLE).sample().orElseThrow().state().position().x() == 1,
                    "actual trace replay");
        }
        var host = new JniModelOwnersContract.Host();
        try (var model = hosted(host); var prepared = JniModelOwnersContract.prepare(
                                           model, new JniModelOwnersContract.World())) {
            require(model.retainedBytes() > model.info().handleBytes() && host.samples > 0,
                    "actual hosted model");
            require(prepared.inspect(0).candidate().orElseThrow().phase().extension() ==
                        Long.MIN_VALUE + 5,
                    "extension identity intact");
        }
    }
    private static void refuseForeignClose(MovementModel model) throws InterruptedException {
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try {
                    model.close();
                } catch (Throwable value) {
                    failure.set(value);
                }
            })
            .join();
        require(failure.get() instanceof WrongThreadException, "native owner thread retained");
    }
    private static void ownership() throws Exception {
        var model = hosted(new JniModelOwnersContract.Host());
        var facts = model.info();
        refuseForeignClose(model);
        try (var prepared =
                 JniModelOwnersContract.prepare(model, new JniModelOwnersContract.World())) {
            refused(Status.AUTHORITY_UNRESOLVED, model::close);
            require(prepared.sample(1, SAMPLE).status() == Status.READY,
                    "refused root close keeps callbacks usable");
        }
        model.close();
        model.close();
        require(model.info() == facts, "creation facts survive close");
        expect(IllegalStateException.class,
               () -> JniModelOwnersContract.prepare(model, new JniModelOwnersContract.World()));
        var trace =
            MovementModel.sampled(SOURCE, JniModelOwnersContract.request().body(), trace(), LIMITS)
                .model()
                .orElseThrow();
        try (trace; var prepared =
                        JniModelOwnersContract.prepare(trace, new JniModelOwnersContract.World())) {
            refuseForeignClose(trace);
            var traceFacts = trace.info();
            trace.close();
            require(trace.info() == traceFacts &&
                        prepared.sample(1, SAMPLE).status() == Status.READY,
                    "ordinary trace captures close independently");
        }
    }
    private static void resources() {
        var sizes = NativeModel.controls();
        long wire = sizes.sampledBytes() + 2 * sizes.stepBytes();
        for (int delta = 0; delta < 2; delta++) {
            var built = MovementModel.sampled(
                SOURCE, JniModelOwnersContract.request().body(), trace(),
                new MovementModel.Limits(sizes.peerBytes(), BYTES, WORK, wire - delta));
            require(built.status() == (delta == 0 ? Status.READY : Status.MEMORY_LIMIT),
                    "exact versus one-byte short projection");
            if (built.model().isPresent()) {
                try (var model = built.model().orElseThrow()) {
                    require(model.info().wireBytes() == wire &&
                                model.info().handleBytes() == sizes.peerBytes(),
                            "native controls/logical footprint");
                }
            }
        }
        var shortHandle = MovementModel.sampled(
            SOURCE, JniModelOwnersContract.request().body(), trace(),
            new MovementModel.Limits(sizes.peerBytes() - 1, BYTES, WORK, wire));
        require(shortHandle.status() == Status.MEMORY_LIMIT && shortHandle.model().isEmpty() &&
                    shortHandle.info().handleBytes() == sizes.peerBytes() &&
                    shortHandle.info().work() == 0,
                "one-byte-short handle refused before conversion");
        var input = trace();
        var noTraceStorage = new SampledMovement(input.model(), input.initial(), input.steps(),
                                                input.contact(), input.cost(), input.priority(), 0);
        var shortTrace = MovementModel.sampled(
            SOURCE, JniModelOwnersContract.request().body(), noTraceStorage, LIMITS);
        require(shortTrace.status() == Status.MEMORY_LIMIT && shortTrace.model().isEmpty() &&
                    shortTrace.info().detail() == MovementStatus.MEMORY_LIMIT,
                "native trace storage cap enforced separately");
        for (var limits : List.of(new MovementModel.Limits(0, BYTES, WORK, BYTES),
                                  new MovementModel.Limits(BYTES, 0, WORK, BYTES),
                                  new MovementModel.Limits(BYTES, BYTES, WORK, 0))) {
            var built = BoundModel.sampled(SOURCE, JniModelOwnersContract.request().body(), trace(),
                                           limits);
            require(built.status() == Status.MEMORY_LIMIT && built.model().isEmpty(),
                    "zero is not unlimited");
        }
        var noWork = BoundModel.sampled(SOURCE, JniModelOwnersContract.request().body(), trace(),
                                        new MovementModel.Limits(BYTES, BYTES, 0, BYTES));
        require(noWork.status() == Status.WORK_LIMIT && noWork.model().isEmpty(),
                "work grant not renewed");
        refused(Status.MEMORY_LIMIT,
                ()
                    -> BoundModel.hosted(MODEL, false, 0, new JniModelOwnersContract.Host(),
                                         HostMovementModel.Capabilities.NONE));
    }
    private static void diagnostics() {
        var input = trace();
        var first = input.steps().getFirst();
        var clipped = new SampledMovementStep(
            first.terminal(), new Bounds(new Vec3(0, 0, 0), new Vec3(0.5, 0, 0)));
        for (var steps : List.of(List.<SampledMovementStep>of(), List.of(clipped))) {
            var invalid = new SampledMovement(input.model(), input.initial(), steps,
                                             input.contact(), input.cost(), input.priority(), BYTES);
            var result = MovementModel.sampled(
                SOURCE, JniModelOwnersContract.request().body(), invalid, LIMITS);
            require(result.status() == Status.INVALID && result.model().isEmpty() &&
                        result.info().detail() == MovementStatus.INVALID_INPUT &&
                        result.info().model().equals(MODEL),
                    "bad trace refused with its native detail and revision");
            require((result.info().work() == 0) == steps.isEmpty(),
                    "missing steps need no work, invalid geometry charges visited work");
        }
        var host = new JniModelOwnersContract.Host();
        try (var model = hosted(host)) {
            var cause = new IllegalArgumentException("host cause");
            host.error = cause;
            var failed = NativePrepared.prepare(
                model, JniModelOwnersContract.request(), new PreparedMovement.Checks(1e-8, 1e-8),
                new NativePrepared.Limits(BYTES, BYTES, WORK), new JniModelOwnersContract.World());
            require(failed.report().status() == Status.CALLBACK_FAILURE &&
                        failed.cause().orElseThrow() == cause && failed.prepared().isEmpty(),
                    "first exact host cause");
            host.error = null;
            try (var prepared =
                     JniModelOwnersContract.prepare(model, new JniModelOwnersContract.World())) {
                require(prepared.sample(1, SAMPLE).status() == Status.READY,
                        "model remains valid after failed candidate");
            }
        }
        var reference = new AtomicReference<HostMovementModel>();
        var guarded = new JniModelOwnersContract.Host() {
            @Override
            public HostMovementModel.Result<HostMovementModel.Program> predict(
                MovementModel.Request request, Vec3 gravity, QueryContext context) {
                refused(Status.REENTRANT, () -> reference.get().close());
                return super.predict(request, gravity, context);
            }
        };
        try (var model = hosted(guarded)) {
            reference.set(model);
            try (var prepared =
                     JniModelOwnersContract.prepare(model, new JniModelOwnersContract.World())) {
                require(prepared.sample(1, SAMPLE).status() == Status.READY,
                        "nested refusal does not poison parent");
            }
        }
    }
    private static NativeCatalogue catalogue(MovementModel model) {
        return NativeCatalogue
            .create(new Revision(90, 1),
                    List.of(new MovementCatalogue.Entry(
                        "host.motion", new MovementCatalogue.Hosted(MODEL, model),
                        new MovementCatalogue.Generation(100, List.of(2.0)))),
                    new NativeCatalogue.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
            .catalogue()
            .orElseThrow();
    }
    private static void consumers() {
        var root = hosted(new JniModelOwnersContract.Host());
        try (root; var catalogue = catalogue(root);
             var share = catalogue.share(BYTES).catalogue().orElseThrow();
             var selection =
                 catalogue
                     .select(List.of("host.motion"), List.of(),
                             new NativeSelection.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
                     .selection()
                     .orElseThrow()) {
            refused(Status.AUTHORITY_UNRESOLVED, root::close);
            catalogue.close();
            share.close();
            refused(Status.AUTHORITY_UNRESOLVED, root::close);
            var read = selection.read(4096, 16);
            require(read.status() == Status.READY &&
                        read.values().orElseThrow().keys().equals(List.of("host.motion")),
                    "real immutable selection");
            selection.close();
        }
        var fake = new MovementModel() {
            @Override
            public Info info() {
                throw new AssertionError("unowned model info must not be trusted");
            }
            @Override
            public void close() {}
        };
        expect(IllegalArgumentException.class, () -> catalogue(fake));
        var model =
            BoundModel.sampled(SOURCE, JniModelOwnersContract.request().body(), trace(), LIMITS)
                .model()
                .orElseThrow();
        try (model; var catalogue = catalogue(model);
             var capture =
                 catalogue.model("host.motion", new MovementModel.CaptureLimits(BYTES, 4096, BYTES))
                     .model()
                     .orElseThrow()) {
            model.close();
            catalogue.close();
            try (var prepared =
                     JniModelOwnersContract.prepare(capture, new JniModelOwnersContract.World())) {
                require(prepared.sample(1, SAMPLE).status() == Status.READY,
                        "same captured trace after source facades close");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "creation" -> creation();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "diagnostics" -> diagnostics();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException("Unknown public model category");
        }
        System.out.println("JNI public model " + args[1] + ": passed");
    }
}
