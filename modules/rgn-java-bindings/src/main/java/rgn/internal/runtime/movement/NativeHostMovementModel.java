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
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementEngagement.EngagementException;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Owns the FFM stubs until the native model has no remaining dependent. */
public final class NativeHostMovementModel implements HostMovementModel {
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
                throw new EngagementException(Status.REENTRANT, null);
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
    private final Thread owner = Thread.currentThread();
    private final Arena lifetime;
    private final MemorySegment handle;
    private final long retainedBytes;

    private NativeHostMovementModel(Arena lifetime, MemorySegment handle, long retainedBytes) {
        this.lifetime = lifetime;
        this.handle = handle;
        this.retainedBytes = retainedBytes;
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
            bind(definition, lifetime, callbacks);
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
            var model = new NativeHostMovementModel(lifetime, handle, bytes.get(JAVA_LONG, 0));
            root.model = model;
            published = true;
            return model;
        } finally {
            if (!published) {
                if (!handle.equals(MemorySegment.NULL))
                    check(RgnNative.rgnHostMovementModelDestroy(handle));
                lifetime.close();
            }
        }
    }

    public static MemorySegment handle(HostMovementModel value) {
        if (!(value instanceof NativeHostMovementModel model))
            throw new IllegalArgumentException("An RGN-created movement model is required");
        model.requireOwner();
        if (!model.lifetime.scope().isAlive())
            throw new IllegalStateException("Movement model is closed");
        return model.handle;
    }

    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new IllegalStateException("Movement model belongs to another thread");
    }

    @Override
    public long retainedBytes() {
        return retainedBytes;
    }

    @Override
    public void close() {
        requireOwner();
        if (!lifetime.scope().isAlive())
            return;
        check(RgnNative.rgnHostMovementModelDestroy(handle));
        lifetime.close();
    }

    private static void check(int code) {
        var status = NativeStatus.decode(code);
        if (status != Status.READY)
            throw new PlanningException(new Report(status, 0, 0, 0, 0), null);
    }

    private static int report(Result<?> result, MemorySegment work) {
        if (result.work() < 0)
            return NativeStatus.encode(Status.CALLBACK_FAILURE);
        work.reinterpret(JAVA_LONG.byteSize()).set(JAVA_LONG, 0, result.work());
        return NativeStatus.encode(result.status());
    }

    private static Candidate candidate(MemorySegment input) {
        var value = input.reinterpret(RgnHostMovementCandidate.sizeof());
        return new Candidate(MovementWire.phase(RgnHostMovementCandidate.phase(value)),
                             GeometryWire.revision(RgnHostMovementCandidate.source(value)),
                             RgnHostMovementCandidate.body(value),
                             RgnHostMovementCandidate.priority(value));
    }

    // Each upcall copies fixed-size values. The borrowed wire segments never
    // reach the host. Catch all throwables before returning through the stub.
    private static void bind(MemorySegment definition, Arena lifetime, Callbacks callbacks) {
        RgnHostMovementDefinition.predict(
            definition,
            RgnHostMovementPredict.allocate((user, input, gravity, available, output, work) -> {
                try {
                    var request = input.reinterpret(RgnHostMovementRequest.sizeof());
                    var value =
                        new Request(GeometryWire.state(RgnHostMovementRequest.initial(request)),
                                    GeometryWire.state(RgnHostMovementRequest.terminal(request)),
                                    RgnHostMovementRequest.body(request),
                                    RgnHostMovementRequest.duration(request));
                    var result = callbacks.predict(
                        value, GeometryWire.point(gravity.reinterpret(RgnVec3.sizeof())),
                        available);
                    int status = report(result, work);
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
                    return status;
                } catch (Throwable failure) {
                    return NativeStatus.encode(Status.CALLBACK_FAILURE);
                }
            }, lifetime));
        RgnHostMovementDefinition.evaluate(
            definition,
            RgnHostMovementEvaluate.allocate((user, input, elapsed, available, output, work) -> {
                try {
                    var result = callbacks.sample(candidate(input), elapsed, available);
                    int status = report(result, work);
                    if (status == RgnNative.rgnReady()) {
                        var target = output.reinterpret(RgnHostMovementSample.sizeof());
                        var sample = result.value();
                        GeometryWire.write(RgnHostMovementSample.state(target), sample.state());
                        GeometryWire.write(RgnHostMovementSample.acceleration(target),
                                           sample.acceleration());
                        RgnHostMovementSample.hasContact(target, sample.hasContact() ? 1 : 0);
                    }
                    return status;
                } catch (Throwable failure) {
                    return NativeStatus.encode(Status.CALLBACK_FAILURE);
                }
            }, lifetime));
        RgnHostMovementDefinition.enclose(
            definition,
            RgnHostMovementEnclose.allocate((user, input, begin, end, available, output, work) -> {
                try {
                    var result = callbacks.bounds(candidate(input), begin, end, available);
                    int status = report(result, work);
                    if (status == RgnNative.rgnReady())
                        GeometryWire.write(output.reinterpret(RgnBounds.sizeof()), result.value());
                    return status;
                } catch (Throwable failure) {
                    return NativeStatus.encode(Status.CALLBACK_FAILURE);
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

    private static void bindCapabilities(MemorySegment definition, Arena lifetime,
                                         Capabilities capabilities) {
        var cubic = capabilities.cubic();
        if (cubic != null) {
            RgnHostMovementDefinition.cubic(
                definition, RgnHostMovementCubic.allocate((user, input, output) -> {
                    try {
                        var value = cubic.reference(candidate(input));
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
                        return retarget.permits(candidate(active), elapsed, candidate(replacement))
                            ? 1
                            : 0;
                    } catch (Throwable failure) {
                        return 0;
                    }
                }, lifetime));
        }
    }
}
