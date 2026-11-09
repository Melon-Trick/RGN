// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.navigation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.GroundHost.AnchorValidator;
import rgn.GroundHost.Validator;
import rgn.GroundHost;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnGroundHost;
import rgn.internal.ffm.RgnGroundSample;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnValidateGroundAnchor;
import rgn.internal.ffm.RgnValidatePhase;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.support.Status;

/** One native owner's host adapter and callback failure sink. */
public final class HostCallbacks implements CallbackStatus {
    private Throwable failure;

    public HostCallbacks() {}

    public void clearFailure() {
        failure = null;
    }
    public Throwable failure() {
        return failure;
    }

    public Throwable takeFailure() {
        var result = failure;
        failure = null;
        return result;
    }

    public MemorySegment groundHost(Arena call, Validator validator, Arena lifetime) {
        var host = RgnGroundHost.allocate(call);
        RgnGroundHost.validate(host, validator(validator, lifetime));
        return host;
    }

    public MemorySegment groundHost(Arena call, GroundHost host, Arena lifetime) {
        var output = groundHost(call, host::validate, lifetime);
        RgnGroundHost.sample(output, sampler(host, lifetime));
        return output;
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

    public MemorySegment sampler(GroundHost host, Arena lifetime) {
        return sampler(host::sample, lifetime);
    }

    public MemorySegment sampler(GroundHost.Sampler host, Arena lifetime) {
        return RgnGroundSample.allocate(
            (user, polygon, point, output, available, work)
                -> sample(host, polygon, point, output, available, work),
            lifetime);
    }

    public MemorySegment validator(Validator validator, Arena lifetime) {
        return RgnValidatePhase.allocate(
            (user, body, phase, bounds, available, work)
                -> validate(validator, body, phase, bounds, available, work),
            lifetime);
    }

    @Override
    public int failed(Throwable error) {
        failure = error;
        return NativeStatus.encode(Status.CALLBACK_FAILURE);
    }

    private int sample(GroundHost.Sampler host, int polygon, MemorySegment point,
        MemorySegment output, long available, MemorySegment work) {
        try {
            var result = host.sample(
                polygon, GeometryWire.point(point.reinterpret(RgnVec3.sizeof())), available);
            if (result.status() == Status.READY) {
                GeometryWire.write(output.reinterpret(RgnState.sizeof()), result.state());
            }
            return CallbackStatus.outcome(result.status(), result.work(), available, work);
        } catch (Throwable error) {
            return failed(error);
        }
    }

    private int validate(Validator validator, long body, MemorySegment phase, MemorySegment bounds,
        long available, MemorySegment work) {
        try {
            var result =
                validator.validate(body, MovementWire.phase(phase.reinterpret(RgnPhase.sizeof())),
                    GeometryWire.bounds(bounds.reinterpret(RgnBounds.sizeof())), available);
            return CallbackStatus.outcome(result.status(), result.work(), available, work);
        } catch (Throwable error) {
            return failed(error);
        }
    }
}
