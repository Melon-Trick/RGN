// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement.preparation;

import java.util.Optional;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.State;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** Live owner-thread endpoint information. Never generates trajectories or applies motion. */
public interface MovementEndpointQueries {
    Revision revision();
    Result resolve(long query, Context context, QueryContext work);
    record Context(State start, State goal, State initial, long body, long phase, double elapsed,
                   double duration) {}
    record Result(MovementStatus status, MovementRefusal refusal, Optional<State> state) {}
}
