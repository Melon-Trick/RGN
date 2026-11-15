// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.BoundModel;
import rgn.internal.jni.movement.BoundPrepared;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.NativePrepared;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Contact;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.preparation.PreparedMovement;
import rgn.movement.preparation.PreparedMovement.PreparedException;
import rgn.support.Revision;
import rgn.support.Status;

/** Whole public candidate contract using real native models, world checks and replay. */
public final class JniPublicPreparedContract {
    private static final long BYTES = 1 << 20, WORK = 100000;
    private static final Revision MODEL = new Revision(Long.MIN_VALUE + 3, 9),
                                  SOURCE = new Revision(7, 2);
    private static void require(boolean condition, String message) {
        if (!condition)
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
    private static MovementModel model() {
        return NativeModel
            .declared(MODEL, JniModelOwnersContract.description(false), null,
                      new NativeModel.CreationLimits(BYTES, BYTES, BYTES, WORK))
            .model()
            .orElseThrow();
    }
    private static PreparedMovement.Request request(MovementModel model,
                                                    PreparedMovement.Limits limits) {
        return new PreparedMovement.Request(model, JniModelOwnersContract.request(),
                                            new PreparedMovement.Checks(1e-8, 1e-8), limits);
    }
    private static PreparedMovement.Limits limits(long handle, long wire, long callback,
                                                  long work) {
        return new PreparedMovement.Limits(handle, wire, callback, BYTES, work);
    }
    private static PreparedMovement.Result prepare(MovementModel model, MovementWorld world) {
        return BoundPrepared.prepare(request(model, limits(BYTES, BYTES, BYTES, WORK)), world);
    }
    private static PreparedMovement.SamplingLimits sampling() {
        return new PreparedMovement.SamplingLimits(WORK, BYTES, BYTES);
    }
    private static void composition() {
        try (var model = model()) {
            var world = new JniModelOwnersContract.World();
            var result = prepare(model, world);
            require(result.report().status() == Status.READY && result.cause().isEmpty(),
                    "real preparation");
            try (var prepared = result.prepared().orElseThrow()) {
                var facts = prepared.inspect(BYTES);
                require(facts.candidate().equals(result.report().candidate()) &&
                            facts.statistics().equals(result.report().statistics()) &&
                            facts.bodyCheck().orElseThrow().coverage() ==
                                MovementCoverage.WHOLE_MOVEMENT,
                        "immutable real preparation facts");
                require(facts.wireBytes() == NativePrepared.controls().reportBytes() &&
                            result.report().wireBytes() == NativePrepared.controls().inputBytes(),
                        "distinct logical result/input footprints");
                var sample = prepared.sample(1, sampling());
                require(sample.status() == Status.READY &&
                            sample.sample().orElseThrow().state().position().x() == 1 &&
                            world.validates == 1,
                        "native replay does not repeat whole-body validation");
            }
        }
    }
    private static void contracts() {
        try (var model = model()) {
            var collision = new JniModelOwnersContract.World();
            collision.refusal = MovementRefusal.COLLISION;
            var refused = prepare(model, collision);
            require(refused.report().status() == Status.COLLISION && refused.prepared().isEmpty() &&
                        refused.report().refusal() == MovementRefusal.COLLISION,
                    "collision retained");
            var incomplete = new JniModelOwnersContract.World();
            incomplete.coverage = MovementCoverage.ENDPOINTS;
            require(prepare(model, incomplete).prepared().isEmpty(),
                    "incomplete body coverage refused");
            var world = new JniModelOwnersContract.World();
            try (var prepared = prepare(model, world).prepared().orElseThrow()) {
                world.source = new Revision(7, 3);
                require(prepared.sample(1, sampling()).status() == Status.STALE,
                        "world change invalidates replay");
                require(prepared.inspect(BYTES).status() == Status.READY,
                        "historical facts do not revalidate world");
            }
            var cause = new IllegalStateException("world validation");
            var throwing = new JniModelOwnersContract.World() {
                @Override
                public Check validate(MovementModel.Candidate candidate,
                                      MovementTrajectory trajectory) {
                    throw cause;
                }
            };
            var failed = prepare(model, throwing);
            require(failed.report().status() == Status.CALLBACK_FAILURE &&
                        failed.cause().orElseThrow() == cause && failed.prepared().isEmpty(),
                    "first cause retained");
        }
    }
    private static void ownership() throws Exception {
        var model = model();
        var world = new JniModelOwnersContract.World();
        var prepared = prepare(model, world).prepared().orElseThrow();
        try (model; prepared) {
            model.close();
            require(prepared.sample(1, sampling()).status() == Status.READY,
                    "native shared model survives root close");
            var thrown = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    prepared.inspect(BYTES);
                } catch (Throwable error) {
                    thrown.set(error);
                }
            });
            thread.start();
            thread.join();
            require(thrown.get() instanceof WrongThreadException, "owner confinement");
            expect(IllegalStateException.class, () -> world.retained.sample(1));
        }
        prepared.close();
        expect(IllegalStateException.class, () -> prepared.inspect(BYTES));
        try (var next = model()) {
            var reentrant = new JniModelOwnersContract.World() {
                @Override
                public Check validate(MovementModel.Candidate candidate,
                                      MovementTrajectory trajectory) {
                    require(prepare(next, new JniModelOwnersContract.World()).report().status() ==
                                Status.REENTRANT,
                            "nested creation refused before owner publication");
                    return super.validate(candidate, trajectory);
                }
            };
            try (var result = prepare(next, reentrant).prepared().orElseThrow()) {
                require(result.inspect(BYTES).status() == Status.READY,
                        "outer scope remains usable");
            }
        }
    }
    private static void resources() {
        var controls = NativePrepared.controls();
        try (var model = model()) {
            long exactWork;
            try (var measured =
                     prepare(model, new JniModelOwnersContract.World()).prepared().orElseThrow()) {
                exactWork = measured.inspect(BYTES).statistics().work();
            }
            var world = new JniModelOwnersContract.World();
            var exact = BoundPrepared.prepare(
                request(model, limits(controls.peerBytes(), controls.inputBytes(),
                                      controls.callbackBytes(), exactWork)),
                world);
            require(exact.report().status() == Status.READY && world.validates == 1,
                    "exact limits succeed");
            try (var prepared = exact.prepared().orElseThrow()) {
                require(prepared.inspect(controls.reportBytes()).wireBytes() ==
                            controls.reportBytes(),
                        "exact inspection cap");
                expect(PreparedException.class, () -> prepared.inspect(controls.reportBytes() - 1));
                var refused = prepared.sample(1, new PreparedMovement.SamplingLimits(
                                                     WORK, BYTES, controls.samplingBytes() - 1));
                require(refused.status() == Status.MEMORY_LIMIT && refused.statistics().work() == 0,
                        "sampling output cap before work");
                require(prepared.sample(1, new PreparedMovement.SamplingLimits(
                                               WORK, BYTES, controls.samplingBytes()))
                                .status() == Status.READY,
                        "exact sampling cap");
            }
            for (int role = 0; role < 3; ++role) {
                var untouched = new JniModelOwnersContract.World();
                var result = BoundPrepared.prepare(
                    request(model,
                            limits(controls.peerBytes() - (role == 0 ? 1 : 0),
                                   controls.inputBytes() - (role == 1 ? 1 : 0),
                                   controls.callbackBytes() - (role == 2 ? 1 : 0), exactWork)),
                    untouched);
                require(result.report().status() == Status.MEMORY_LIMIT &&
                            result.prepared().isEmpty() && untouched.validates == 0 &&
                            result.report().statistics().work() == 0,
                        "each distinct cap refuses before callback");
            }
            require(BoundPrepared
                            .prepare(request(model, limits(BYTES, BYTES, BYTES, exactWork - 1)),
                                     new JniModelOwnersContract.World())
                            .report()
                            .status() == Status.WORK_LIMIT,
                    "one credit below native preparation work");
        }
    }
    private static void consumers() {
        var movement = JniModelOwnersContract.request();
        var mid =
            new State(new Vec3(1, 0, 0), movement.initial().velocity(), OptionalLong.empty(), 8);
        var trace = new SampledMovement(
            MODEL, movement.initial(),
            List.of(new SampledMovementStep(mid, new Bounds(new Vec3(0, 0, 0), new Vec3(1, 0, 0))),
                    new SampledMovementStep(movement.terminal(),
                                            new Bounds(new Vec3(1, 0, 0), new Vec3(2, 0, 0)))),
            Contact.ENDPOINT_SUPPORT, 7, 1, BYTES);
        var model = BoundModel
                        .sampled(SOURCE, movement.body(), trace,
                                 new MovementModel.Limits(BYTES, BYTES, WORK, BYTES))
                        .model()
                        .orElseThrow();
        try (model;
             var prepared =
                 prepare(model, new JniModelOwnersContract.World()).prepared().orElseThrow()) {
            model.close();
            require(prepared.sample(1, sampling()).sample().orElseThrow().state().equals(mid),
                    "public sampled model replay");
        }
        var host = new JniModelOwnersContract.Host();
        try (var hosted = BoundModel.hosted(MODEL, false, BYTES, host,
                                            HostMovementModel.Capabilities.NONE)) {
            try (var prepared =
                     prepare(hosted, new JniModelOwnersContract.World()).prepared().orElseThrow()) {
                expect(IllegalStateException.class, hosted::close);
                require(prepared.sample(1, sampling()).status() == Status.READY && host.samples > 0,
                        "same host callbacks remain owned during candidate lifetime");
            }
            hosted.close();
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
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI public prepared " + args[1] + ": OK");
    }
}
