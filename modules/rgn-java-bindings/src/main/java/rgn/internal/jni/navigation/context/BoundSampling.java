// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.movement.State;
import rgn.navigation.ground.GroundHost.Sampler;
import rgn.navigation.ground.GroundSampling;
import rgn.navigation.ground.GroundSamplingProvider;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Adapts legacy host callbacks to the same borrowed native sampling protocol. */
public final class BoundSampling implements GroundSampling {
    @FunctionalInterface
    private interface Sample {
        Availability apply(int polygon, Vec3 point, Sink sink, QueryContext context);
    }
    private final Revision revision;
    private final Sample sample;
    private BoundSampling(Revision revision, Sample sample) {
        this.revision = Objects.requireNonNull(revision);
        this.sample = sample;
    }
    private static Availability status(Status value, boolean absentIsEmpty) {
        return switch (Objects.requireNonNull(value)) {
            case READY -> Availability.READY;
            case ABSENT -> absentIsEmpty ? Availability.READY : Availability.MISSING_DATA;
            case UNSUPPORTED -> Availability.UNSUPPORTED;
            case WORK_LIMIT -> Availability.WORK_LIMIT;
            case MEMORY_LIMIT -> Availability.MEMORY_LIMIT;
            case MISSING_DATA -> Availability.MISSING_DATA;
            case STALE -> Availability.STALE;
            case ALLOCATION_FAILURE -> Availability.ALLOCATION_FAILURE;
            case CALLBACK_FAILURE -> Availability.CALLBACK_FAILURE;
            case NUMERIC_RANGE -> Availability.NUMERIC_RANGE;
            default -> Availability.INVALID;
        };
    }
    private static boolean charge(QueryContext context, long work) {
        if (work < 0)
            throw new IllegalArgumentException("Negative host sampling work");
        return context.consume(work);
    }
    static GroundSampling single(Revision revision, Sampler host) {
        return single(revision, host, false);
    }
    public static GroundSampling field(Revision revision, Sampler host) {
        return single(revision, host, true);
    }
    private static GroundSampling single(Revision revision, Sampler host, boolean field) {
        Objects.requireNonNull(host);
        return new BoundSampling(revision, (polygon, point, sink, context) -> {
            if (field && !context.consume(1))
                return Availability.WORK_LIMIT;
            var result =
                Objects.requireNonNull(host.sample(polygon, point, context.remainingWork()));
            if (!charge(context, result.work()))
                return Availability.WORK_LIMIT;
            if (result.status() == Status.READY &&
                !sink.offer(Objects.requireNonNull(result.state())) && field)
                return Availability.INVALID;
            if (field && result.status() != Status.READY && result.status() != Status.ABSENT &&
                result.status() != Status.UNSUPPORTED && result.status() != Status.STALE &&
                result.status() != Status.MISSING_DATA && result.status() != Status.WORK_LIMIT)
                return Availability.CALLBACK_FAILURE;
            return status(result.status(), true);
        });
    }
    static GroundSampling.Provider provider(GroundSamplingProvider host,
                                            GroundSamplingProvider.Limits limits, long stateBytes) {
        Objects.requireNonNull(host);
        Objects.requireNonNull(limits);
        long capacity =
            Math.min(limits.maximumStatesPerSample(), limits.maximumConversionBytes() / stateBytes);
        return (body, context) -> {
            var acquired = Objects.requireNonNull(host.acquire(body, context.remainingWork()));
            if (!charge(context, acquired.work()))
                return new Acquisition(Availability.WORK_LIMIT, Optional.empty());
            var outcome = status(acquired.status(), false);
            if (outcome != Availability.READY)
                return new Acquisition(outcome, Optional.empty());
            var policy = Objects.requireNonNull(acquired.policy());
            return new Acquisition(
                Availability.READY,
                Optional.of(new BoundSampling(policy, (polygon, point, sink, query) -> {
                    var result = Objects.requireNonNull(
                        host.sample(body, policy, polygon, point, capacity, query.remainingWork()));
                    if (!charge(query, result.work()))
                        return Availability.WORK_LIMIT;
                    if (result.status() != Status.READY)
                        return status(result.status(), true);
                    var states = Objects.requireNonNull(result.states());
                    int count = states.size();
                    if (count < 0)
                        return Availability.CALLBACK_FAILURE;
                    if (count > capacity)
                        return Availability.MEMORY_LIMIT;
                    // S states: O(S) offers, O(1) adapter state; no list copy.
                    // Native sink owns cumulative work/scratch and latches refusals.
                    // Host/VM list storage and native downstream calculations are excluded.
                    var iterator = states.iterator();
                    for (int index = 0; index < count; ++index) {
                        if (!iterator.hasNext())
                            return Availability.CALLBACK_FAILURE;
                        State state = Objects.requireNonNull(iterator.next());
                        if (!sink.offer(state))
                            return Availability.READY;
                    }
                    return iterator.hasNext() ? Availability.CALLBACK_FAILURE : Availability.READY;
                })));
        };
    }
    @Override
    public Revision revision() {
        return revision;
    }
    @Override
    public Availability sample(View mesh, long polygon, Vec3 local, Sink states,
                               QueryContext context) {
        // Legacy callbacks carry uint32 polygon bits in an int, including its sign bit.
        if (polygon < 0 || polygon > 0xffff_ffffL)
            return Availability.NUMERIC_RANGE;
        var world = mesh.inspect().frame().toWorld(local);
        if (world.isEmpty())
            return Availability.INVALID;
        return sample.apply((int)polygon, world.orElseThrow(), states, context);
    }
}
