// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import rgn.GroundHost.Validation;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.internal.ffm.RgnNative;

/** Owner-thread queries in the domain's local frame. */
public interface VolumeHost {
    /** Classify the whole closed region under the request's world revision. */
    Classification classify(Bounds bounds, long availableWork);

    /** READY certifies the whole body/contact trajectory. Bounds enclose its reference point. */
    Validation validate(long body, Phase phase, Bounds referenceBounds, long availableWork);

    @FunctionalInterface
    interface Classifier {
        /** Classify the whole closed region in the Volume-local frame. */
        Classification classify(Bounds bounds, long availableWork);
    }

    enum Region {
        FREE(RgnNative.rgnVolumeFree()),
        BLOCKED(RgnNative.rgnVolumeBlocked()),
        MIXED(RgnNative.rgnVolumeMixed()),
        UNKNOWN(RgnNative.rgnVolumeUnknown()),
        MIXED_UNKNOWN(RgnNative.rgnVolumeMixedUnknown());

        final int wire;

        Region(int wire) {
            this.wire = wire;
        }
    }

    /** Region is required on READY. Failures such as STALE need no region. */
    record Classification(Status status, Region region, long work) {}
}
