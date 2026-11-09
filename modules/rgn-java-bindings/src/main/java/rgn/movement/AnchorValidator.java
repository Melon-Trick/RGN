// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import rgn.movement.MovementValidator.Validation;

/** Owner-thread validation of one exact requested body state in world coordinates. */
@FunctionalInterface
public interface AnchorValidator {
    /** READY certifies the body's exact requested state in world coordinates. */
    Validation validate(long body, State anchor, long availableWork);
}
