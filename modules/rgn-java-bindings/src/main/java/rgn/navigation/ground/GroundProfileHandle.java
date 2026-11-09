// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.ground;

import java.util.Objects;
import rgn.movement.AnchorValidator;
import rgn.movement.CubicMovement;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;

/**
 * Immutable resolved Ground profile. Open/close are confined to the creating thread.
 * Plans retain their native copies after it closes; copied setup work remains readable.
 */
public interface GroundProfileHandle extends AutoCloseable {
    public record NamedMove(String key, CubicMovement movement) {
        public NamedMove {
            Objects.requireNonNull(key);
            Objects.requireNonNull(movement);
        }
    }

    public record SetupLimits(
        long work, long inputBytes, long keyBytes, long catalogueBytes, long selectionBytes) {
        public SetupLimits {
            if (work < 0 || inputBytes < 0 || keyBytes < 0 || catalogueBytes < 0
                || selectionBytes < 0) {
                throw new IllegalArgumentException("Profile setup limits must be nonnegative");
            }
        }
    }

    public long setupWork();

    public NavigationPlan open(Attempt attempt, GroundHost host, AnchorValidator anchors);

    public NavigationPlan open(
        Attempt attempt, GroundHost host, AnchorValidator anchors, AttemptLimits limits);

    public void close();
}
