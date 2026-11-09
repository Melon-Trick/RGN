// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.CubicMovement;
import rgn.movement.State;
import rgn.navigation.ground.GroundHost.Sampler;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Regional source inputs consumed by the native geometry and movement builders. */
public final class RegionalGeometry {
    private RegionalGeometry() {}

    public sealed interface Source permits Ground, Volume {}

    public record GroundLimits(long meshTemporaryBytes, long meshRetainedBytes, long meshCells,
                               long sourceStates, long sourceBytes, long movementChoices) {
        public GroundLimits {
            if (meshTemporaryBytes < 0 || meshRetainedBytes < 0 || meshCells < 0 || sourceStates < 0
                || sourceBytes < 0 || movementChoices < 0) {
                throw new IllegalArgumentException("Regional Ground limits must be nonnegative");
            }
        }
    }

    /** Triangles, sampled states and anchors use the region's coordinates before placement. */
    public record Ground(Mesh mesh, List<State> anchors, List<CubicMovement> moves, double edgeSpacing,
                         double projectionDistance, GroundLimits limits, Sampler sampler) implements Source {}

    public record VolumeLimits(long temporaryBytes, long retainedBytes, long cells, long sourceBytes,
                               long sourceScratchBytes, long proposalsPerState) {
        public VolumeLimits {
            if (temporaryBytes < 0 || retainedBytes < 0 || cells < 0 || sourceBytes < 0 || sourceScratchBytes < 0
                || proposalsPerState < 0) {
                throw new IllegalArgumentException("Regional Volume limits must be nonnegative");
            }
        }
    }

    /** Distinct entry and exit are local state IDs 0 and 1. */
    public record Volume(Domain domain, State entry, State exit, List<Variant> variants,
                         List<VolumeRequest.Move> moves, VolumeLimits limits, Classifier classifier) implements Source {}

    public record Rotation(double scalar, Vec3 vector, double maximumPositionError, double maximumVelocityError) {}

    /** Bounds enclose anchors in the common world frame. Rotation is applied before translation. */
    public record Region(Revision revision, Bounds bounds, Vec3 translation, Optional<Rotation> rotation, Source source) {}
    public record Load(Status status, Region region, long work) {}

    @FunctionalInterface
    public interface Provider {
        /** READY lends one region until the next load or until refinement returns. */
        Load load(Revision region, long transferBytes, long availableWork);
    }
}
