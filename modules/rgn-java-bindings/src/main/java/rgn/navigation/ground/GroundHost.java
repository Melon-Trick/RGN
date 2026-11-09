// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.ground;

import rgn.geometry.Vec3;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.support.Status;

/** Owner-thread queries. Implementations keep body shapes and physics under the request's revision. */
public interface GroundHost extends MovementValidator {
    /** Return READY with one canonical state, ABSENT with none, or an explicit error. */
    Sample sample(int polygon, Vec3 worldPoint, long availableWork);

    @FunctionalInterface
    interface Sampler {
        Sample sample(int polygon, Vec3 point, long availableWork);
    }

    record Sample(Status status, State state, long work) {}
}
