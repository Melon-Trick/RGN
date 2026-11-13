// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.ground;

import java.util.Optional;
import java.util.Objects;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundFrame;
import rgn.geometry.ground.GroundMesh.Corner;
import rgn.geometry.ground.GroundMesh.Polygon;
import rgn.geometry.ground.GroundMesh.Settings;
import rgn.movement.State;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Complete native GroundStateSampler contract. Query points use the mesh LOCAL frame;
 * offered physical states use its WORLD frame and require an explicit support identity.
 * Revision covers physical geometry/body/sampling policy, remains coherent during an operation.
 * READY promises all variants for the declared policy, not continuous reachability. */
public interface GroundSampling {
    record Acquisition(Availability status, Optional<GroundSampling> sampler) {
        public Acquisition {
            Objects.requireNonNull(status);
            Objects.requireNonNull(sampler);
        }
    }
    @FunctionalInterface
    interface Provider {
        /** One acquisition per used Ground domain/opening. Body preserves all uint64 bits.
         * Context expires at return; returned policy/host payload has its own lifetime. */
        Acquisition acquire(long body, QueryContext context);
    }
    record Mesh(Revision revision, GroundFrame frame, Settings settings, long vertices,
                long polygons, long corners) {}
    record Lookup<T>(Status status, Optional<T> value) {}
    /** Borrowed callback-local topology. One copied element per lookup, charged
     * to the same WorkBudget. The inspected record is a durable value. */
    interface View {
        Mesh inspect();
        Lookup<Vec3> vertex(long index);
        Lookup<Polygon> polygon(long index);
        Lookup<Corner> corner(long index);
    }
    @FunctionalInterface
    interface Sink {
        /** False means stop immediately. Sink/context expire on callback return. */
        boolean offer(State state);
    }
    /** Constant-time, nonthrowing metadata. Zero has its native source semantics. */
    Revision revision();
    /** Emit zero or more complete body states under the actual cumulative credits/scratch.
     * No actuation, retained views or hidden allocations into native storage. */
    Availability sample(View mesh, long polygon, Vec3 local, Sink states, QueryContext context);
}
