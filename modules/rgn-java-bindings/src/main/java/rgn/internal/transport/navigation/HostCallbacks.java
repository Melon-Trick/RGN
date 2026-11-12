// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.navigation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.function.Supplier;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnGroundHost;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnValidateGroundAnchor;
import rgn.internal.ffm.RgnValidatePhase;
import rgn.internal.transport.movement.TrajectoryCall;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.movement.AnchorValidator;
import rgn.movement.MovementValidator;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Status;

/** One native owner's host adapter and callback failure sink. */
public final class HostCallbacks implements CallbackStatus {
    private Throwable failure;
    private int activeCallbacks;
    private final HostCallbacks parent;
    private final Supplier<Throwable> queryFailure;
    private final Runnable clearQueryFailure;

    public HostCallbacks() { this(null); }
    /** Context composition uses bounded owner depth: two sinks, or three with a
     * plan diagnostic. No per-call table; parents do not transfer arena ownership. */
    public HostCallbacks(HostCallbacks parent) { this(parent, null); }
    /** A plan's terminal query cause survives transient host-error resets.
     * The supplier retains one diagnostic, never a registry-global last error. */
    public HostCallbacks(HostCallbacks parent, Supplier<Throwable> queryFailure) {
        this(parent, queryFailure, null);
    }
    /** Fixed diagnostic hook only. Suppliers/resetters must not capture a provider/arena owner. */
    public HostCallbacks(HostCallbacks parent, Supplier<Throwable> queryFailure,
                         Runnable clearQueryFailure) {
        this.parent = parent;
        this.queryFailure = queryFailure;
        this.clearQueryFailure = clearQueryFailure;
    }

    public void clearFailure() {
        if (activeCallbacks != 0)
            throw new SearchException(Status.REENTRANT);
        failure = null;
        if (parent != null)
            parent.clearFailure();
        if (clearQueryFailure != null)
            clearQueryFailure.run();
    }
    /** Nested metadata callbacks are legitimate; resetting an active producer's cause is not. */
    public void enterCallback() { ++activeCallbacks; }
    public void leaveCallback() { --activeCallbacks; }
    public Throwable failure() {
        if (failure != null)
            return failure;
        var query = queryFailure == null ? null : queryFailure.get();
        return query != null ? query : parent == null ? null : parent.failure();
    }

    public Throwable takeFailure() {
        var result = failure();
        clearFailure();
        return result;
    }

    public MemorySegment preparationHost(Arena call, MovementValidator validator, Arena lifetime) {
        var host = RgnGroundHost.allocate(call);
        RgnGroundHost.validate(host, validator(validator, lifetime));
        return host;
    }

    public MemorySegment anchor(AnchorValidator validator, Arena call) {
        return RgnValidateGroundAnchor.allocate((user, body, state, available, work) -> {
            try {
                var result = validator.validate(
                    body, GeometryWire.state(state.reinterpret(RgnState.sizeof())), available);
                return CallbackStatus.outcome(result.status(), result.work(), available, work);
            } catch (Throwable error) {
                return failed(error);
            }
        }, call);
    }

    public MemorySegment validator(MovementValidator validator, Arena lifetime) {
        return RgnValidatePhase.allocate(
            (user, body, phase, bounds, trajectory, available, work)
                -> validate(validator, body, phase, bounds, trajectory, available, work),
            lifetime);
    }

    @Override
    public int failed(Throwable error) {
        failure = error;
        return NativeStatus.encode(Status.CALLBACK_FAILURE);
    }

    private int validate(MovementValidator validator, long body, MemorySegment phase,
                         MemorySegment bounds, long trajectory, long available,
                         MemorySegment work) {
        enterCallback();
        try {
            if (validator instanceof MovementValidator.WithTrajectory full) {
                try (var call = new TrajectoryCall(trajectory)) {
                    var result = full.validate(
                        body, MovementWire.phase(phase.reinterpret(RgnPhase.sizeof())),
                        GeometryWire.bounds(bounds.reinterpret(RgnBounds.sizeof())), call.view(),
                        available);
                    return call.finish(
                        CallbackStatus.outcome(result.status(), result.work(), available, work));
                }
            }
            var result = validator.validate(
                body, MovementWire.phase(phase.reinterpret(RgnPhase.sizeof())),
                GeometryWire.bounds(bounds.reinterpret(RgnBounds.sizeof())), available);
            return CallbackStatus.outcome(result.status(), result.work(), available, work);
        } catch (Throwable error) {
            return failed(error);
        } finally {
            leaveCallback();
        }
    }
}
