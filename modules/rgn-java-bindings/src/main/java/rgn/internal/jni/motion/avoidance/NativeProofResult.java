// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.avoidance;

import rgn.motion.avoidance.SeparationProof.Report;

/** Preserves the public proof wrapper around the original host bounds failure. */
public record NativeProofResult(Report report, Throwable failure) {
    public Report checkedReport(String message) {
        if (failure != null)
            throw new IllegalStateException(message, failure);
        return report;
    }
}
