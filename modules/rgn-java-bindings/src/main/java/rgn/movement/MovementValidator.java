// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import rgn.geometry.Bounds;
import rgn.support.Status;

/** Owner-thread physical validation under the request's coherent world revision. */
@FunctionalInterface
public interface MovementValidator {
    /** READY certifies the whole body/contact trajectory. Bounds enclose its reference point. */
    Validation validate(long body, MovementPhase phase, Bounds referenceBounds, long availableWork);

    record Validation(Status status, long work) {}
}
