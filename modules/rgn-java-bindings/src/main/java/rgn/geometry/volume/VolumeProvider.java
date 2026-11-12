// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry.volume;

import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry.Cell;
import rgn.geometry.volume.VolumeGeometry.Detail;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** Host-owned immutable Volume implementation, independent of agent/body and of SparseVolume.
 * Queries use LOCAL coordinates. The producer guarantees its partition and complete enumeration
 * under revision. FREE/BLOCKED certify the entire closed requested region. Never infer FREE
 * from unavailable data. Calls are synchronous, serialized on the attach owner thread.
 * The attached owner and its callbacks must remain open until all captures are closed. */
public interface VolumeProvider {
    record CellResult(Detail detail, Optional<Cell> cell, long visitedCells) {
        public CellResult {
            Objects.requireNonNull(detail);
            Objects.requireNonNull(cell);
            if (visitedCells < 0)
                throw new IllegalArgumentException("Negative visited count");
        }
    }
    record RegionResult(Detail detail, Optional<Region> region, long visitedCells) {
        public RegionResult {
            Objects.requireNonNull(detail);
            Objects.requireNonNull(region);
            if (visitedCells < 0)
                throw new IllegalArgumentException("Negative visited count");
        }
    }
    record VisitResult(Detail detail, long visitedCells) {
        public VisitResult {
            Objects.requireNonNull(detail);
            if (visitedCells < 0)
                throw new IllegalArgumentException("Negative visited count");
        }
    }
    @FunctionalInterface
    interface Sink {
        /** False requires immediate stop. A refusal remains latched even if ignored. */
        boolean offer(Cell cell);
    }
    /** Constant-time, nonthrowing metadata; a different revision invalidates this attachment. */
    Revision revision();
    CellResult locate(Vec3 local, QueryContext context);
    CellResult cell(long id, QueryContext context);
    RegionResult classify(Bounds local, QueryContext context);
    /** Enumerate ALL intersecting leaves, including touching boundaries, without retaining sink. */
    VisitResult visit(Bounds local, Sink sink, QueryContext context);
}
