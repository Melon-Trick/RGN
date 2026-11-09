// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.volume;

import rgn.geometry.Bounds;
import rgn.movement.MovementValidator;
import rgn.support.Status;

/** Owner-thread queries in the domain's local frame. */
public interface VolumeHost extends MovementValidator {
    /** Classify the whole closed region under the request's world revision. */
    Classification classify(Bounds bounds, long availableWork);

    @FunctionalInterface
    interface Classifier {
        /** Classify the whole closed region in the Volume-local frame. */
        Classification classify(Bounds bounds, long availableWork);
    }

    enum Region { FREE, BLOCKED, MIXED, UNKNOWN, MIXED_UNKNOWN }

    /** Region is required on READY. Failures such as STALE need no region. */
    record Classification(Status status, Region region, long work) {}
}
