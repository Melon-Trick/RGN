// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.movement;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnBorrowHostMovementCallbacks;
import rgn.internal.ffm.RgnHostMovementAdvance;
import rgn.internal.ffm.RgnHostMovementCandidate;
import rgn.internal.ffm.RgnHostMovementCubic;
import rgn.internal.ffm.RgnHostMovementCubicReference;
import rgn.internal.ffm.RgnHostMovementDefinition;
import rgn.internal.ffm.RgnHostMovementEnclose;
import rgn.internal.ffm.RgnHostMovementEvaluate;
import rgn.internal.ffm.RgnHostMovementPredict;
import rgn.internal.ffm.RgnHostMovementPrediction;
import rgn.internal.ffm.RgnHostMovementRequest;
import rgn.internal.ffm.RgnHostMovementRetarget;
import rgn.internal.ffm.RgnHostMovementSample;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementWorld;
import rgn.support.Status;
import java.util.OptionalLong;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.transport.search.SearchCallback;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.internal.ffm.RgnMovementModelReport;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.support.Revision;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;
import static java.lang.foreign.ValueLayout.JAVA_INT;

/** Owns the FFM stubs until the native model has no remaining dependent. */
public final class NativeHostMovementModel
    extends NativeMovementModel implements HostMovementModel {
    private final HostCallbacks diagnostics;
    private static final ThreadLocal<CallbackCapture> callbackCapture = new ThreadLocal<>();
    private static final class CallbackRoot {
        private NativeHostMovementModel model;
    }
    /** One synchronous root loan, never a persistent model registry. */
    public static final class CallbackCapture implements AutoCloseable {
        private final Thread owner = Thread.currentThread();
        private NativeHostMovementModel root;
        private boolean closed;
        private CallbackCapture() {
            if (callbackCapture.get() != null)
                throw new PlanningException(new Report(Status.REENTRANT, 0, 0, 0, 0), null);
            callbackCapture.set(this);
        }
        private void active() {
            if (Thread.currentThread() != owner)
                throw new WrongThreadException("Callback root loan belongs to another thread");
            if (closed || callbackCapture.get() != this)
                throw new IllegalStateException("Callback root loan has ended");
        }
        public HostMovementModel root() {
            active();
            return root;
        }
        public void close() {
            if (closed)
                return;
            active();
            root = null;
            callbackCapture.remove();
            closed = true;
        }
    }
    public static CallbackCapture captureCallbacks() { return new CallbackCapture(); }
    private static int loanCallbacks(CallbackRoot holder) {
        try {
            var capture = callbackCapture.get();
            if (capture == null) {
                callbackCapture.remove();
                return NativeStatus.encode(Status.UNSUPPORTED);
            }
            if (holder.model == null)
                return NativeStatus.encode(Status.UNSUPPORTED);
            capture.active();
            holder.model.requireOwner();
            if (!holder.model.lifetime.scope().isAlive())
                return NativeStatus.encode(Status.STALE);
            if (capture.root != null && capture.root != holder.model)
                return NativeStatus.encode(Status.INVALID);
            capture.root = holder.model;
            return NativeStatus.encode(Status.READY);
        } catch (Throwable error) {
            return NativeStatus.encode(Status.CALLBACK_FAILURE);
        }
    }
    private NativeHostMovementModel(Arena lifetime, MemorySegment handle, long retainedBytes,
                                    Info info, HostCallbacks diagnostics) {
        super(lifetime, handle, info, retainedBytes, null);
        this.diagnostics = diagnostics;
    }

    public static HostMovementModel create(Revision revision, boolean passive, long maximumBytes,
                                           Callbacks callbacks, Capabilities capabilities) {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(callbacks);
        Objects.requireNonNull(capabilities);
        if (maximumBytes < 0)
            throw new IllegalArgumentException("Negative movement model byte limit");
        var lifetime = Arena.ofConfined();
        var handle = MemorySegment.NULL;
        boolean published = false;
        try (var call = Arena.ofConfined()) {
            var definition = RgnHostMovementDefinition.allocate(call);
            GeometryWire.write(RgnHostMovementDefinition.model(definition), revision);
            RgnHostMovementDefinition.passiveTranslation(definition, passive ? 1 : 0);
            var diagnostics = new HostCallbacks();
            bind(definition, lifetime, callbacks, diagnostics);
            bindCapabilities(definition, lifetime, capabilities);
            // One capsule per model, one root per capture: O(1) binding state.
            // The root retains this model/stubs, not a profile, plan or world.
            // Objects captured by the user's callbacks and VM controls are separate costs.
            var root = new CallbackRoot();
            RgnHostMovementDefinition.borrowCallbacks(
                definition,
                RgnBorrowHostMovementCallbacks.allocate(user -> loanCallbacks(root), lifetime));
            var output = call.allocate(ADDRESS);
            var bytes = call.allocate(JAVA_LONG);
            check(RgnNative.rgnHostMovementModelCreate(definition, maximumBytes, output, bytes));
            handle = output.get(ADDRESS, 0);
            if (handle.equals(MemorySegment.NULL))
                throw new LinkageError("Missing native movement model");
            var facts = RgnMovementModelReport.allocate(call);
            check(RgnNative.rgnMovementModelInspect(handle, facts));
            var model = new NativeHostMovementModel(
                lifetime, handle, bytes.get(JAVA_LONG, 0),
                info(facts, RgnHostMovementDefinition.sizeof() + ADDRESS.byteSize() +
                                JAVA_LONG.byteSize() + RgnMovementModelReport.sizeof()),
                diagnostics);
            root.model = model;
            published = true;
            return model;
        } finally {
            if (!published) {
                if (!handle.equals(MemorySegment.NULL))
                    check(RgnNative.rgnMovementModelDestroy(handle));
                lifetime.close();
            }
        }
    }

    @Override
    public long retainedBytes() {
        return creationBytes;
    }

    private static final class ModelCall extends SearchCallback implements MovementWorld.View {
        private MemorySegment source, gravity, pose, detail;
        ModelCall(long token) {
            // Fixed layout cap: two technical slots plus optional metadata/pose.
            // O(1) slots/vues per call, reused by repeated queries. Native scratch,
            // allocator/VM and host/model costs remain separately bounded/owned.
            super(token, JAVA_LONG.byteSize() * 2 + ADDRESS.byteSize() + RgnRevision.sizeof() +
                             RgnVec3.sizeof() + JAVA_INT.byteSize());
        }
        public MovementWorld.Metadata metadata() {
            active();
            if (source == null) {
                source = RgnRevision.allocate(payload());
                gravity = RgnVec3.allocate(payload());
            }
            pause();
            try {
                var status =
                    NativeStatus.decode(RgnNative.rgnMovementModelWorld(token(), source, gravity));
                if (status != Status.READY)
                    throw new SearchException(status);
                return new MovementWorld.Metadata(GeometryWire.revision(source),
                                                  GeometryWire.point(gravity));
            } finally {
                resume();
            }
        }
        public MovementWorld.PoseSample samplePose(double elapsed) {
            active();
            if (pose == null) {
                pose = payload().allocate(JAVA_LONG);
                detail = payload().allocate(JAVA_INT);
            }
            pause();
            try {
                var status = NativeStatus.decode(
                    RgnNative.rgnMovementModelPose(token(), elapsed, pose, detail));
                return new MovementWorld.PoseSample(
                    status, MovementWire.movementStatus(detail.get(JAVA_INT, 0)),
                    status == Status.READY ? OptionalLong.of(pose.get(JAVA_LONG, 0))
                                           : OptionalLong.empty());
            } finally {
                resume();
            }
        }
    }
    private static int report(Result<?> result) { return NativeStatus.encode(result.status()); }

    /** Bounded diagnostic only; this sink never owns the model, arena or provider. */
    public static HostCallbacks diagnostics(HostMovementModel root) {
        return root == null ? null : ((NativeHostMovementModel)root).diagnostics;
    }

    // Each upcall copies fixed-size values. The borrowed wire segments never
    // reach the host. Catch all throwables before returning through the stub.
    private static void bind(MemorySegment definition, Arena lifetime, Callbacks callbacks,
                             HostCallbacks diagnostics) {
        RgnHostMovementDefinition.predict(
            definition, RgnHostMovementPredict.allocate((user, input, gravity, token, output) -> {
                diagnostics.enterCallback();
                try (var call = new ModelCall(token)) {
                    var request = input.reinterpret(RgnHostMovementRequest.sizeof());
                    var value =
                        new Request(GeometryWire.state(RgnHostMovementRequest.initial(request)),
                                    GeometryWire.state(RgnHostMovementRequest.terminal(request)),
                                    RgnHostMovementRequest.body(request),
                                    RgnHostMovementRequest.duration(request));
                    var result = callbacks.predict(
                        value, GeometryWire.point(gravity.reinterpret(RgnVec3.sizeof())), call);
                    int status = report(result);
                    if (status == RgnNative.rgnReady()) {
                        var target = output.reinterpret(RgnHostMovementPrediction.sizeof());
                        var program = result.value();
                        GeometryWire.write(RgnHostMovementPrediction.initialVelocityChange(target),
                                           program.initialVelocityChange());
                        GeometryWire.write(RgnHostMovementPrediction.terminalVelocityChange(target),
                                           program.terminalVelocityChange());
                        RgnHostMovementPrediction.cost(target, program.cost());
                        RgnHostMovementPrediction.extension(target, program.extension());
                        RgnHostMovementPrediction.priority(target, program.priority());
                        RgnHostMovementPrediction.contact(target,
                                                          MovementWire.contact(program.contact()));
                    }
                    return call.finish(status);
                } catch (SearchException failure) {
                    diagnostics.failed(failure);
                    return NativeStatus.encode(failure.status());
                } catch (Throwable failure) {
                    return diagnostics.failed(failure);
                } finally {
                    diagnostics.leaveCallback();
                }
            }, lifetime));
        RgnHostMovementDefinition.evaluate(definition,
                                           sample(lifetime, callbacks, diagnostics, false));
        RgnHostMovementDefinition.evaluateInWorld(definition,
                                                  sample(lifetime, callbacks, diagnostics, true));
        RgnHostMovementDefinition.enclose(
            definition,
            RgnHostMovementEnclose.allocate((user, input, begin, end, token, output) -> {
                diagnostics.enterCallback();
                try (var call = new ModelCall(token)) {
                    var result = callbacks.bounds(MovementWire.candidate(input), begin, end, call);
                    int status = report(result);
                    if (status == RgnNative.rgnReady())
                        GeometryWire.write(output.reinterpret(RgnBounds.sizeof()), result.value());
                    return call.finish(status);
                } catch (SearchException failure) {
                    diagnostics.failed(failure);
                    return NativeStatus.encode(failure.status());
                } catch (Throwable failure) {
                    return diagnostics.failed(failure);
                } finally {
                    diagnostics.leaveCallback();
                }
            }, lifetime));
        RgnHostMovementDefinition.advance(
            definition, RgnHostMovementAdvance.allocate((user, begin, end) -> {
                try {
                    return callbacks.supportsAdvance(begin, end) ? 1 : 0;
                } catch (Throwable failure) {
                    return 0;
                }
            }, lifetime));
    }

    private static MemorySegment sample(Arena lifetime, Callbacks callbacks,
                                        HostCallbacks diagnostics, boolean inWorld) {
        return RgnHostMovementEvaluate.allocate((user, input, elapsed, token, output) -> {
            diagnostics.enterCallback();
            try (var call = new ModelCall(token)) {
                var candidate = MovementWire.candidate(input);
                var result = inWorld ? callbacks.sampleInWorld(candidate, elapsed, call, call)
                                     : callbacks.sample(candidate, elapsed, call);
                int status = report(result);
                if (status == RgnNative.rgnReady())
                    MovementWire.writeSample(output.reinterpret(RgnHostMovementSample.sizeof()),
                                             result.value());
                return call.finish(status);
            } catch (SearchException failure) {
                diagnostics.failed(failure);
                return NativeStatus.encode(failure.status());
            } catch (Throwable failure) {
                return diagnostics.failed(failure);
            } finally {
                diagnostics.leaveCallback();
            }
        }, lifetime);
    }
    private static void bindCapabilities(MemorySegment definition, Arena lifetime,
                                         Capabilities capabilities) {
        var cubic = capabilities.cubic();
        if (cubic != null) {
            RgnHostMovementDefinition.cubic(
                definition, RgnHostMovementCubic.allocate((user, input, output) -> {
                    try {
                        var value = cubic.reference(MovementWire.candidate(input));
                        if (value == null)
                            return 0;
                        var target = output.reinterpret(RgnHostMovementCubicReference.sizeof());
                        var controls = RgnHostMovementCubicReference.controls(target);
                        GeometryWire.write(RgnVec3.asSlice(controls, 0), value.start());
                        GeometryWire.write(RgnVec3.asSlice(controls, 1), value.first());
                        GeometryWire.write(RgnVec3.asSlice(controls, 2), value.second());
                        GeometryWire.write(RgnVec3.asSlice(controls, 3), value.end());
                        return 1;
                    } catch (Throwable failure) {
                        return 0;
                    }
                }, lifetime));
        }
        var retarget = capabilities.retarget();
        if (retarget != null) {
            RgnHostMovementDefinition.retarget(
                definition,
                RgnHostMovementRetarget.allocate((user, active, elapsed, replacement) -> {
                    try {
                        return retarget.permits(MovementWire.candidate(active), elapsed,
                                                MovementWire.candidate(replacement))
                            ? 1
                            : 0;
                    } catch (Throwable failure) {
                        return 0;
                    }
                }, lifetime));
        }
    }
}
