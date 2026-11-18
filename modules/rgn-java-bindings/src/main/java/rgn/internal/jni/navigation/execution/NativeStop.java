// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.execution;

import java.util.Optional;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

/** Native sealed stop facts with an optional original goal. */
public final class NativeStop extends NativeOwner {
    public record Info(Observation observation, Revision execution, long handleBytes,
                       Optional<State> originalGoal) {}
    public record Build(Status status, long handleBytes, Optional<NativeStop> stop) {}
    private NativeStop(long handle) { super(handle); }
    public Info inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Info inspectValue(long handle);
    private static native void destroyValue(long handle);
}
