// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.Objects;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** Independent pose extension of the native declarative interpreter.
 * Immutable/reproducible for the same model/request/time. Charge actual work in
 * the borrowed context; geometry, body and contact certification remain native
 * world queries. This interface creates neither a model nor an authority. */
@FunctionalInterface
public interface MovementPoseSampler {
    record Sample(MovementStatus status, long hostState) {
        public Sample { Objects.requireNonNull(status); }
    }
    Sample sample(Revision model, MovementModel.Request request, double elapsed,
                  QueryContext context);
}
