// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;

/** Owner-thread queries. Implementations keep body shapes and physics under the request's revision. */
public interface GroundHost {
    /** Return READY with one canonical state, ABSENT with none, or an explicit error. */
    Sample sample(int polygon, Vec3 worldPoint, long availableWork);

    /** READY certifies the whole body/contact trajectory. Bounds enclose its reference point. */
    Validation validate(long body, Phase phase, Bounds referenceBounds, long availableWork);

    @FunctionalInterface
    interface Sampler {
        Sample sample(int polygon, Vec3 point, long availableWork);
    }

    @FunctionalInterface
    interface Validator {
        Validation validate(long body, Phase phase, Bounds referenceBounds, long availableWork);
    }

    @FunctionalInterface
    interface AnchorValidator {
        /** READY certifies the body's exact requested state in world coordinates. */
        Validation validate(long body, State anchor, long availableWork);
    }

    record Sample(Status status, State state, long work) {}
    record Validation(Status status, long work) {}
}
