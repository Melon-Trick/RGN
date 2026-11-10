// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.ground;

import java.util.List;
import rgn.geometry.Vec3;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

/** Host-owned immutable sampling policies. Calls are synchronous on the context owner thread.
 * The provider and its policies outlive the context and every derived request/plan.
 * A policy token identifies data, never a graph, resource handle or movement authority. */
public interface GroundSamplingProvider {
    record Acquisition(Status status, Revision policy, long work) {}
    /** The list is borrowed only for the callback. READY promises complete, untruncated output. */
    record Samples(Status status, List<State> states, long work) {}
    record Limits(long maximumStatesPerSample, long maximumConversionBytes) {
        public Limits {
            if (maximumStatesPerSample < 0 || maximumConversionBytes < 0)
                throw new IllegalArgumentException("Negative sampling limit");
        }
    }
    Acquisition acquire(long body, long availableWork);
    /** Ground/common world coordinates; zero states is valid. Host allocations are separate
     * from the native conversion cap; respect capacity before constructing a result list. */
    Samples sample(long body,
                   Revision policy,
                   int polygon,
                   Vec3 worldPoint,
                   long capacity,
                   long availableWork);
}
