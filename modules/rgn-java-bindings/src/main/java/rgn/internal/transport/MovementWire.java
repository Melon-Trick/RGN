// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport;

import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnPhase;
import rgn.movement.Contact;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.support.Revision;

/** Internal conversion of common physical metadata; retains no input memory. */
public final class MovementWire {
    private MovementWire() {}

    public static int contact(Contact value) {
        return switch (value) {
            case CONTINUOUS_SUPPORT -> RgnNative.rgnContinuousSupport();
            case ENDPOINT_SUPPORT -> RgnNative.rgnEndpointSupport();
            case TAKEOFF_AND_LANDING -> RgnNative.rgnTakeoffAndLanding();
        };
    }

    // Three closed ABI values: O(1) time and no per-call allocation. Do not
    // interpret enum ordinals as protocol codes; reject an unknown native value.
    public static Contact contact(int code) {
        if (code == RgnNative.rgnContinuousSupport())
            return Contact.CONTINUOUS_SUPPORT;
        if (code == RgnNative.rgnEndpointSupport())
            return Contact.ENDPOINT_SUPPORT;
        if (code == RgnNative.rgnTakeoffAndLanding())
            return Contact.TAKEOFF_AND_LANDING;
        throw new LinkageError("Unknown RGN contact " + code);
    }

    public static MovementPhase phase(MemorySegment value) {
        return new MovementPhase(GeometryWire.state(RgnPhase.initial(value)),
            GeometryWire.state(RgnPhase.terminal(value)),
            GeometryWire.revision(RgnPhase.model(value)), RgnPhase.duration(value),
            RgnPhase.cost(value), contact(RgnPhase.contact(value)));
    }
    public static void write(MemorySegment output, Observation value) {
        GeometryWire.write(RgnObservation.source(output), value.source());
        GeometryWire.write(RgnObservation.state(output), value.state());
        RgnObservation.body(output, value.body());
        RgnObservation.version(output, value.version());
        RgnObservation.time(output, value.time());
        RgnObservation.hasOwner(output, value.owner().isPresent() ? 1 : 0);
        if (value.owner().isPresent()) {
            GeometryWire.write(RgnObservation.owner(output), value.owner().get());
        }
    }

    public static Observation observation(MemorySegment value) {
        var owner = RgnObservation.hasOwner(value) == 0
            ? Optional.<Revision>empty()
            : Optional.of(GeometryWire.revision(RgnObservation.owner(value)));
        return new Observation(RgnObservation.body(value),
            GeometryWire.revision(RgnObservation.source(value)), RgnObservation.version(value),
            RgnObservation.time(value), GeometryWire.state(RgnObservation.state(value)), owner);
    }
}
