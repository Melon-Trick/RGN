// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.mixed;

import java.util.List;
import java.util.Objects;
import rgn.geometry.Vec3;
import rgn.movement.CubicMovement;
import rgn.movement.State;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.navigation.volume.VolumeRequest;

/** One planning request with two directed ports and a shared world, body and grant. */
public record MixedRequest(GroundRequest ground, Volume volume, Port departure, Port arrival) {
    /** Volume inputs are local to domain. Input lists are borrowed for open. */
    public record Volume(Domain domain, List<Variant> variants, List<VolumeRequest.Move> moves,
        long temporaryBytes, long retainedBytes, long cells, long sourceBytes,
        long sourceScratchBytes, long proposalsPerState) {
        public Volume {
            checkVolumeLimits(temporaryBytes, retainedBytes, cells, sourceBytes, sourceScratchBytes,
                proposalsPerState);
        }
    }

    /** Volume geometry and quotas for an attempt with a resolved profile. */
    public record VolumeGeometry(Domain domain, List<Variant> variants, long temporaryBytes,
        long retainedBytes, long cells, long sourceBytes, long sourceScratchBytes,
        long proposalsPerState) {
        public VolumeGeometry {
            Objects.requireNonNull(domain);
            variants = List.copyOf(variants);
            checkVolumeLimits(temporaryBytes, retainedBytes, cells, sourceBytes, sourceScratchBytes,
                proposalsPerState);
        }
    }

    /** A directed port selects an allowed profile movement and one of its declared durations. */
    public record ProfilePort(State ground, State volume, String movement, double duration) {
        public ProfilePort {
            Objects.requireNonNull(ground);
            Objects.requireNonNull(volume);
            Objects.requireNonNull(movement);
        }
    }

    /** Shared attempt limits come from Ground. Provider quotas and role selections are explicit. */
    public record Attempt(GroundRequest.Attempt ground, NavigationProfile.GroundSource groundSource,
        AttemptLimits limits, VolumeGeometry volume, ProfilePort departure, ProfilePort arrival,
        List<String> groundMovements, List<String> volumeMovements) {
        public Attempt {
            Objects.requireNonNull(ground);
            Objects.requireNonNull(groundSource);
            Objects.requireNonNull(limits);
            Objects.requireNonNull(volume);
            Objects.requireNonNull(departure);
            Objects.requireNonNull(arrival);
            groundMovements = List.copyOf(groundMovements);
            volumeMovements = List.copyOf(volumeMovements);
        }
    }

    private static void checkVolumeLimits(long temporaryBytes, long retainedBytes, long cells,
        long sourceBytes, long sourceScratchBytes, long proposalsPerState) {
        if (temporaryBytes < 0 || retainedBytes < 0 || cells < 0 || sourceBytes < 0
            || sourceScratchBytes < 0 || proposalsPerState < 0) {
            throw new IllegalArgumentException("Volume limits must be nonnegative");
        }
    }

    /** The Ground endpoint is world-space. The Volume endpoint is Volume-local. */
    public record Port(State ground, State volume, CubicMovement transfer) {}

    /** Scalar-first rotation from Volume axes to world axes, with per-component round-trip bounds. */
    public record Frame(
        double scalar, Vec3 vector, double maximumPositionError, double maximumVelocityError) {}
}
