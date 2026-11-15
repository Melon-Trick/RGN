// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.coordination;

import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.motion.avoidance.AvoidanceSnapshot;

/** Checked borrow used by the proof operations on an existing population. */
final class GroupProof {
    private GroupProof() {}
    static NativePopulation snapshot(AvoidanceSnapshot snapshot) {
        try {
            return NativePopulation.nativeValue(snapshot);
        } catch (WrongThreadException failure) {
            throw new IllegalStateException("RGN avoidance snapshot belongs to another thread",
                                            failure);
        } catch (IllegalStateException failure) {
            throw new IllegalStateException("RGN avoidance snapshot is closed or engaged", failure);
        }
    }
}
