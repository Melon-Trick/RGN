// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.VolumeRequest.Domain;
import rgn.VolumeRequest.Variant;

/** One planning request with two directed ports and a shared world, body and grant. */
public record MixedRequest(GroundRequest ground, Volume volume, Port departure, Port arrival) {
    /** Volume inputs are local to domain. Input lists are borrowed for open. */
    public record Volume(Domain domain, List<Variant> variants, List<VolumeRequest.Move> moves,
                         long temporaryBytes, long retainedBytes, long cells, long sourceBytes,
                         long sourceScratchBytes, long proposalsPerState) {
        public Volume {
            if (temporaryBytes < 0 || retainedBytes < 0 || cells < 0 || sourceBytes < 0
                || sourceScratchBytes < 0 || proposalsPerState < 0) {
                throw new IllegalArgumentException("Volume limits must be nonnegative");
            }
        }
    }

    /** The Ground endpoint is world-space. The Volume endpoint is Volume-local. */
    public record Port(State ground, State volume, Move transfer) {}

    /** Scalar-first rotation from Volume axes to world axes, with per-component round-trip bounds. */
    public record Frame(double scalar, Vec3 vector, double maximumPositionError, double maximumVelocityError) {}
}
