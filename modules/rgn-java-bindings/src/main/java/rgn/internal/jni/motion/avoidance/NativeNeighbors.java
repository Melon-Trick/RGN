// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.avoidance;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.support.NativeOwner;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.NeighborIndex;
import rgn.motion.avoidance.NeighborSnapshot;
import rgn.support.Revision;

/** Actual immutable NeighborSource; indices belong to its revision, not to body IDs. */
public final class NativeNeighbors extends NativeOwner implements NeighborSnapshot {
    private NativeNeighbors(long handle) { super(handle); }
    private static void nonnegative(long value) {
        if (value < 0)
            throw new IllegalArgumentException("Negative neighbor limit or index");
    }
    public static Build build(Description description, List<Actor> actors, Limits limits) {
        return buildValue(Objects.requireNonNull(description), Objects.requireNonNull(actors),
                          Objects.requireNonNull(limits));
    }
    public static Build indexed(Description description, List<Actor> actors, NeighborIndex index,
                                IndexLimits limits) {
        return indexedValue(Objects.requireNonNull(description), Objects.requireNonNull(actors),
                            Objects.requireNonNull(index), Objects.requireNonNull(limits));
    }
    @Override
    public Build share(long maximumHandleBytes) {
        nonnegative(maximumHandleBytes);
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    @Override
    public Info inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public Optional<Actor> actor(long index) {
        nonnegative(index);
        long handle = enter();
        try {
            return actorValue(handle, index);
        } finally {
            leave();
        }
    }
    /** Synchronous borrow. Failure leaves output byte-for-byte unchanged; no distance order. */
    @Override
    public QueryResult query(Query query, long[] output, QueryLimits limits) {
        Objects.requireNonNull(query);
        Objects.requireNonNull(output);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return queryValue(handle, query, output, limits);
        } finally {
            leave();
        }
    }
    @Override
    public AvoidanceSnapshot.Preparation
    prepare(Revision world, AvoidanceSnapshot.Separation separation,
            AvoidanceSnapshot.Projection projection, long maximumHandleBytes) {
        return prepareInWorld(Objects.requireNonNull(world), separation, projection,
                              maximumHandleBytes);
    }

    /** Internal source preparation before a consumer performs its own epoch checks. */
    public AvoidanceSnapshot.Preparation prepareUnscoped(AvoidanceSnapshot.Separation separation,
                                                         AvoidanceSnapshot.Projection projection,
                                                         long maximumHandleBytes) {
        return prepareInWorld(null, separation, projection, maximumHandleBytes);
    }

    private AvoidanceSnapshot.Preparation prepareInWorld(Revision world,
                                                         AvoidanceSnapshot.Separation separation,
                                                         AvoidanceSnapshot.Projection projection,
                                                         long maximumHandleBytes) {
        Objects.requireNonNull(separation);
        Objects.requireNonNull(projection);
        nonnegative(maximumHandleBytes);
        long handle = enter();
        try {
            return prepareValue(handle, world, separation, projection, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build buildValue(Description description, List<Actor> actors,
                                           Limits limits);
    private static native Build indexedValue(Description description, List<Actor> actors,
                                             NeighborIndex index, IndexLimits limits);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native Info inspectValue(long handle);
    private static native Optional<Actor> actorValue(long handle, long index);
    private static native QueryResult queryValue(long handle, Query query, long[] output,
                                                 QueryLimits limits);
    private static native AvoidanceSnapshot.Preparation
    prepareValue(long handle, Revision world, AvoidanceSnapshot.Separation separation,
                 AvoidanceSnapshot.Projection projection, long maximumHandleBytes);
    private static native void destroyValue(long handle);
}
