// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.execution;

import java.util.AbstractList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Supplier;
import rgn.coordination.PhaseCoordination;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.movement.MovementEngagement;
import rgn.movement.Observation;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.NavigationStop;
import rgn.support.Revision;
import rgn.support.Status;

/** Public borrowed view. Every call uses the original authority; this view has no close/state. */
public final class BoundExecution implements MovementExecution {
    private final NativeExecution.Owner owner;
    private BoundExecution(NativeExecution.Owner owner) { this.owner = owner; }
    public static BoundExecution view(NativeExecution.Owner owner) {
        // Native typed dispatch authenticates even an implementation of Owner.
        // This O(1) read creates no grant and does not require an admitted slot.
        Objects.requireNonNull(owner).maximumSamplingBytes();
        return new BoundExecution(owner);
    }
    private static <T> T call(Supplier<T> operation) {
        if (NativeRawQuery.ownerCallActive())
            throw new ExecutionException(Status.REENTRANT, null);
        try {
            return operation.get();
        } catch (WrongThreadException failure) {
            throw new ExecutionException(Status.WRONG_THREAD, failure);
        }
    }
    public static NativeExecution.Owner nativeOwner(MovementExecution value) {
        if (!(Objects.requireNonNull(value) instanceof BoundExecution bound))
            throw new IllegalArgumentException("An RGN JNI execution view is required");
        return bound.owner;
    }
    @Override
    public Report report() {
        return call(() -> ExecutionValues.report(owner.execution()));
    }
    @Override
    public Optional<MovementEngagement> engagement(MovementEngagement.Limits limits) {
        return call(() -> owner.engagement(limits));
    }
    @Override
    public Optional<NavigationStop> stopped(NavigationStop.Limits limits) {
        return call(() -> owner.stopped(limits));
    }
    @Override
    public Proposal propose(Observation current, double step) {
        return call(() -> ExecutionValues.proposal(owner.propose(current, step)));
    }
    private static Optional<NativeAvoidance.VelocityPlane> plane(AvoidancePlane value) {
        return Optional.ofNullable(value).map(
            v -> new NativeAvoidance.VelocityPlane(v.normal(), v.offset(), v.maximumResidual()));
    }
    private static Proposal proposal(NativeExecution.Attempt value) {
        if (value.status() != Status.READY)
            throw new ExecutionException(value.status(), value.outcome().failure().orElse(null));
        return ExecutionValues.proposal(value.outcome());
    }
    @Override
    public Proposal proposeAvoiding(Observation current, double step, AvoidanceSnapshot snapshot,
                                    long selfIndex, boolean selfHullCoversPhase) {
        return proposeAvoiding(current, step, snapshot, selfIndex, selfHullCoversPhase, null);
    }
    @Override
    public Proposal proposeAvoiding(Observation current, double step, AvoidanceSnapshot snapshot,
                                    long selfIndex, boolean selfHullCoversPhase,
                                    AvoidancePlane plane) {
        return call(
            ()
                -> proposal(owner.propose(current, step,
                                          new NativeAvoidance.Independent(
                                              NativePopulation.nativeValue(snapshot), selfIndex,
                                              selfHullCoversPhase, plane(plane)))));
    }
    @Override
    public CoordinatedProposal proposeCoordinated(Observation current, double step,
                                                  AvoidanceSnapshot snapshot, long selfIndex,
                                                  boolean selfHullCoversPhase, AvoidancePlane plane,
                                                  PhaseCoordination.Permit permit) {
        Objects.requireNonNull(permit);
        return call(() -> {
            List<PhaseCoordination.Peer> peers = Objects.requireNonNull(permit.peers());
            // O(1) Java adapter storage, O(P) native conversion for P peers only
            // after native count/byte preflight. No eager peer/proof copies or
            // grants. VM allocations, host list access and physical work are separate.
            var commitments = new AbstractList<NativeAvoidance.Commitment>() {
                @Override
                public int size() {
                    return peers.size();
                }
                @Override
                public NativeAvoidance.Commitment get(int index) {
                    var peer = Objects.requireNonNull(peers.get(index));
                    return new NativeAvoidance.Commitment(
                        peer.actorIndex(), nativeOwner(peer.owner()), peer.trackingError(),
                        Optional.empty(), Optional.empty());
                }
            };
            var metadata = new AbstractList<NativeAvoidance.Peer>() {
                @Override
                public int size() {
                    return peers.size();
                }
                @Override
                public NativeAvoidance.Peer get(int index) {
                    var peer = Objects.requireNonNull(peers.get(index));
                    return new NativeAvoidance.Peer(
                        peer.body(), peer.execution(), peer.observationVersion(),
                        peer.receiptSequence(), peer.trackingError(), Optional.empty());
                }
            };
            var limits = Objects.requireNonNull(permit.limits());
            var rawPermit = new NativeAvoidance.Permit(
                permit.revision(), permit.population(), permit.frame(), permit.body(),
                permit.observationVersion(), permit.sampledAt(), permit.duration(), metadata);
            var input = new NativeAvoidance.Coordinated(
                NativePopulation.nativeValue(snapshot), selfIndex, selfHullCoversPhase,
                plane(plane), commitments, Optional.of(rawPermit),
                new NativeAvoidance.Limits(peers.size(), 0, limits.maximumWireBytes(), 0));
            var result = owner.propose(current, step, input, limits);
            return new CoordinatedProposal(proposal(result), result.conversionWork(),
                                           result.conversionPeakBytes());
        });
    }
    @Override
    public Optional<RegionalFrontier> regionalFrontier() {
        return call(owner::regionalFrontier);
    }
    @Override
    public Optional<RegionalStop> regionalStop() {
        return call(owner::regionalStop);
    }
    @Override
    public Proposal proposeRegionalContinuation(Observation current, Revision permit) {
        return call(
            () -> ExecutionValues.proposal(owner.proposeRegionalContinuation(current, permit)));
    }
    @Override
    public Status stageRegional(NavigationPlan successor, Revision permit, long maximumBytes) {
        Objects.requireNonNull(permit);
        if (maximumBytes < 0)
            throw new IllegalArgumentException("Negative regional memory limit");
        return call(() -> {
            var next = BoundPlan.nativeValue(successor);
            if (owner == next)
                return Status.INVALID;
            var status = MovementValues.status(owner.stageRegional(next, permit, maximumBytes));
            if (status == Status.READY)
                successor.close();
            return status;
        });
    }
    @Override
    public long regionalResidentBytes() {
        return call(owner::regionalResidentBytes);
    }
    @Override
    public Report acknowledge(Receipt value) {
        return call(
            () -> ExecutionValues.report(owner.acknowledge(ExecutionValues.receipt(value))));
    }
    @Override
    public Report requestInterruption() {
        return call(() -> ExecutionValues.report(owner.requestInterruption()));
    }
    @Override
    public SampleResult samplePending(long sequence, Revision source, long maximumWork) {
        return call(()
                        -> ExecutionValues.samples(
                            owner.samplePending(sequence, source,
                                                new NativeExecution.SamplingLimits(
                                                    maximumWork, owner.maximumSamplingBytes()))));
    }
}
