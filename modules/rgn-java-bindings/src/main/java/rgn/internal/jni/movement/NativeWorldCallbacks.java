// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.MovementStatus;
import rgn.movement.MovementWorld;
import rgn.movement.Observation;
import rgn.support.Revision;

/** Typed capability dispatch only; no steering, model, host physics or policy calculation. */
public final class NativeWorldCallbacks extends NativeCallback {
    private NativeWorldCallbacks() {}
    private static Revision frame(NativeWorldBindings.Definition definition) {
        return Objects.requireNonNull(definition.steering().frame());
    }
    private static NativeWorldBindings.Endpoint resolve(NativeWorldBindings.Definition definition,
                                                        NativeWorldBindings.Locomotion input,
                                                        long token, boolean coasting) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(
                coasting
                    ? definition.coasting().resolve(input, new NativeModelView(context), context)
                    : definition.steering().resolve(input, context));
        }
    }
    private static MovementWorld.Check validate(NativeWorldBindings.Definition definition,
                                                NativeWorldBindings.Locomotion input,
                                                Candidate candidate, long token, boolean coasting) {
        try (var trajectory = new NativeTrajectory(token, candidate)) {
            return Objects.requireNonNull(
                coasting ? definition.coasting().validate(input, candidate, trajectory)
                         : definition.steering().validate(input, candidate, trajectory));
        }
    }
    private static MovementStatus boundary(NativeWorldBindings.Definition definition,
                                           NativeWorldBindings.Locomotion input,
                                           Candidate candidate, long token, Revision permit) {
        try (var trajectory = new NativeTrajectory(token, candidate)) {
            return Objects.requireNonNull(
                definition.boundary().validate(input, candidate, trajectory, permit));
        }
    }
    private static NativeWorldBindings.Observed observe(NativeWorldBindings.Definition definition,
                                                        Observation observed, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(definition.following().observe(observed, context));
        }
    }
}
