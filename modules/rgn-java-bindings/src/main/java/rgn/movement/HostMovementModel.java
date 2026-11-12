// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.runtime.movement.NativeHostMovementModel;
import rgn.support.Revision;
import rgn.support.Status;

/** An owner-thread movement model with an immutable definition and synchronous callbacks. */
public interface HostMovementModel extends MovementModel {
    record Request(State initial, State terminal, long body, double duration) {}

    record Candidate(MovementPhase phase, Revision source, long body, int priority) {}

    /** Bézier controls in request axes, relative to the phase's initial position. */
    record CubicReference(Vec3 start, Vec3 first, Vec3 second, Vec3 end) {}

    @FunctionalInterface
    interface CubicReferenceProvider {
        /** Pure, constant-time attestation of the curve used by sample and bounds. Null declines. */
        CubicReference reference(Candidate candidate);
    }

    @FunctionalInterface
    interface RetargetPermission {
        /** Pure, constant-time check of the suffix's compatibility with this active program. */
        boolean permits(Candidate active, double elapsed, Candidate replacement);
    }

    /** Null entries disable the corresponding capability. */
    record Capabilities(CubicReferenceProvider cubic, RetargetPermission retarget) {
        public static final Capabilities NONE = new Capabilities(null, null);
    }

    record Program(Vec3 initialVelocityChange, Vec3 terminalVelocityChange, double cost,
                   int priority, Contact contact, long extension) {}

    /** hasContact distinguishes a predicted lack of support from no prediction. */
    record Sample(State state, Vec3 acceleration, boolean hasContact) {}

    /** A ready result supplies a value. Work counts the host's actual work. */
    record Result<T>(Status status, T value, long work) {}

    interface Callbacks {
        Result<Program> predict(Request request, Vec3 gravity, long availableWork);

        Result<Sample> sample(Candidate candidate, double elapsed, long availableWork);

        /** The box must enclose the reference throughout the inclusive interval. */
        Result<Bounds> bounds(Candidate candidate, double begin, double end, long availableWork);

        /** Pure constant-time check of an advance interval. The default accepts continuous time. */
        default boolean supportsAdvance(double begin, double end) { return true; }
    }

    /** The native byte cap excludes allocator metadata and the host's storage. */
    static HostMovementModel create(Revision model, boolean passiveTranslation, long maximumBytes,
                                    Callbacks callbacks) {
        return create(model, passiveTranslation, maximumBytes, callbacks, Capabilities.NONE);
    }

    /** Capabilities are bound for the lifetime of this native model. */
    static HostMovementModel create(Revision model, boolean passiveTranslation, long maximumBytes,
                                    Callbacks callbacks, Capabilities capabilities) {
        return NativeHostMovementModel.create(model, passiveTranslation, maximumBytes, callbacks,
                                              capabilities);
    }

    long retainedBytes();

    /** Close after every dependent native profile, request, plan and session has released the model. */
    @Override void close();
}
