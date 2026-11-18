// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.execution;

import java.util.Objects;
import java.util.Optional;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.profile.NavigationProfile;
import rgn.support.Revision;
import rgn.support.Status;

/** Native sealed facts of a confirmed stop.
 * Close explicitly. Capturing/using the proof is confined to its thread; copied
 * Info is immutable. Host state IDs retain their external lifetime/epoch contract. */
public interface NavigationStop extends AutoCloseable {
    record Limits(long maximumNativeBytes, long maximumWireBytes) {
        public Limits {
            if (maximumNativeBytes < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative stop capture limit");
        }
    }
    record Info(Observation observation, Revision execution, long nativeBytes, long wireBytes,
                Optional<State> originalGoal) {
        public Info(Observation observation, Revision execution, long nativeBytes, long wireBytes) {
            this(observation, execution, nativeBytes, wireBytes, Optional.empty());
        }
    }
    /** A resolved host model from this profile is shared at afterStop, not the profile owner. */
    record Connector(NavigationProfile profile, String movement, double duration) {
        public Connector {
            Objects.requireNonNull(profile);
            Objects.requireNonNull(movement);
        }
    }
    record SetupLimits(long maximumWork, long maximumKeyBytes) {
        public SetupLimits {
            if (maximumWork < 0 || maximumKeyBytes < 0)
                throw new IllegalArgumentException("Negative stop setup limit");
        }
    }
    record SetupReport(Status status, long work, long wireBytes) {}
    /** Copied facts remain inspectable after the proof handle is closed. */
    Info info();
    void close();
}
