// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.following;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.motion.following.PathFollowing.AdaptiveSettings;
import rgn.navigation.configuration.NavigationSections.Axes;
import rgn.navigation.configuration.NavigationSections.Avoidance;
import rgn.navigation.profile.NavigationProfile;

/** Owned native profile following section; no live observations or admission. */
public interface ProfileFollowing {
    record
        Limits(long maximumLookAheadPhases, long maximumModels, long maximumFixedJunctions,
               long maximumCandidates, long maximumKeyBytes, long scratchBytes, long policyBytes) {
        public Limits {
            if (maximumLookAheadPhases < 0 || maximumModels < 0 || maximumFixedJunctions < 0 ||
                maximumCandidates < 0 || maximumKeyBytes < 0 || scratchBytes < 0 || policyBytes < 0)
                throw new IllegalArgumentException("Following limits must be nonnegative");
        }
    }
    record Parameters(double lookAheadDistance, double maximumPhaseCost, Limits limits,
                      Optional<Avoidance> avoidance) {
        public Parameters {
            Objects.requireNonNull(limits);
            Objects.requireNonNull(avoidance);
        }
    }
    ProfileFollowing linear(String key);
    /** Use the resolved profile's conditional program, including host-observed facing. */
    ProfileFollowing useSteeringProgram();
    ProfileFollowing weights(List<Double> values);
    ProfileFollowing axes(Axes value);
    /** Opt in to speed-dependent look-ahead and corner speed regulation. */
    ProfileFollowing adaptive(AdaptiveSettings settings);
    /** Zero disables guide bridges; no global search or implicit grant. */
    ProfileFollowing guideRecovery(long maximumPhases);
    NavigationProfile.Builder end();
}
