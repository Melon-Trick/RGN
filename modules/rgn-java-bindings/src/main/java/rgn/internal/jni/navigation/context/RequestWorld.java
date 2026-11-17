// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.movement.NativeWorldBindings;
import rgn.internal.jni.movement.WorldValues;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.movement.CorridorClearance;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementValidator;
import rgn.movement.MovementWorld;
import rgn.movement.Observation;
import rgn.navigation.context.AgentPlanRequest;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual request world retained by JNI; snapshot replacement never changes its live sibling. */
public class RequestWorld implements MovementWorld {
    private final Thread owner = Thread.currentThread();
    private final AgentPlanRequest.World input;
    private Metadata metadata;
    private RequestWorld(AgentPlanRequest.World input) {
        this.input = input;
        metadata = new Metadata(input.revision(), input.gravity());
    }
    public static RequestWorld create(AgentPlanRequest.World input) {
        Objects.requireNonNull(input);
        return input.following().isPresent() ? new Oriented(input) : new RequestWorld(input);
    }
    public static boolean followingWithin(OrientedFollowing.Binding binding, boolean session) {
        return followingWithin(binding, session, NativeAgentRequest.controls());
    }
    static boolean followingWithin(OrientedFollowing.Binding binding, boolean session,
                                   RequestControls controls) {
        return binding.maximumWireBytes() >=
            (session ? controls.followingSessionBytes() : controls.followingWorldBytes());
    }
    protected final void thread() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Request world belongs to another thread");
    }
    public final boolean needsSnapshotPose() {
        thread();
        return poseSampler() != null;
    }
    public final RequestWorld snapshot(Revision source, MovementValidator validator,
                                       PoseSampler pose) {
        thread();
        return create(new AgentPlanRequest.World(source, input.gravity(), validator,
                                                 Optional.empty(), Optional.ofNullable(pose)));
    }
    public final Status publish(Revision next) {
        thread();
        Objects.requireNonNull(next);
        if (NativeRawQuery.ownerCallActive())
            return Status.REENTRANT;
        if (next.identity() == 0 || next.revision() == 0)
            return Status.INVALID;
        var revision = metadata.source();
        if (next.identity() != revision.identity() ||
            Long.compareUnsigned(next.revision(), revision.revision()) <= 0)
            return Status.STALE;
        // One immutable pair per accepted revision, O(1) work and storage.
        // Reads on the owner thread reuse it without allocating. Geometry,
        // actuation and the existing revision/grant checks are independent.
        metadata = new Metadata(next, metadata.gravity());
        return Status.READY;
    }
    @Override
    public final Metadata metadata() {
        thread();
        return metadata;
    }
    @Override
    public PoseSampler poseSampler() {
        thread();
        return input.snapshotPose().orElse(null);
    }
    @Override
    public final CorridorClearance routeClearance() {
        thread();
        return input.validator().routeClearance();
    }
    @Override
    public final Check validate(MovementModel.Candidate candidate, MovementTrajectory trajectory) {
        thread();
        var bounds = trajectory.bounds(0, trajectory.duration());
        if (bounds.status() != Status.READY)
            return new Check(bounds.detail(), MovementRefusal.NONE, MovementCoverage.ENDPOINTS,
                             metadata.source());
        long available = trajectory.remainingWork();
        var validator = input.validator();
        var checked = Objects.requireNonNull(
            validator instanceof MovementValidator.WithTrajectory full
                ? full.validate(candidate.body(), candidate.phase(), bounds.value().orElseThrow(),
                                trajectory, available)
                : validator.validate(candidate.body(), candidate.phase(),
                                     bounds.value().orElseThrow(), available));
        var status = WorldValues.debit(trajectory, available, checked.work(), checked.status());
        return new Check(status, MovementValues.refusal(checked.status()),
                         status == MovementStatus.READY ? MovementCoverage.WHOLE_MOVEMENT
                                                        : MovementCoverage.ENDPOINTS,
                         metadata.source());
    }
    private static final class Oriented extends RequestWorld
        implements NativeWorldBindings.Provider, NativeWorldBindings.SteeringHost,
                   NativeWorldBindings.FollowingHost {
        private final OrientedFollowing.Binding binding;
        Oriented(AgentPlanRequest.World input) {
            super(input);
            binding = input.following().orElseThrow();
        }
        @Override
        public PoseSampler poseSampler() {
            thread();
            return binding.pose();
        }
        @Override
        public NativeWorldBindings.Definition capabilities() {
            thread();
            return new NativeWorldBindings.Definition(this, this, null, null);
        }
        @Override
        public Revision frame() {
            thread();
            return binding.frame();
        }
        @Override
        public NativeWorldBindings.Endpoint resolve(NativeWorldBindings.Locomotion input,
                                                    QueryContext context) {
            thread();
            long available = context.remainingWork();
            var endpoint = Objects.requireNonNull(binding.host().resolve(
                WorldValues.locomotion(input, frame()), input.guide().orElse(null), available));
            var status = WorldValues.debit(context, available, endpoint.work(), endpoint.status());
            return new NativeWorldBindings.Endpoint(
                status,
                status == MovementStatus.REFUSED ? MovementValues.refusal(endpoint.status())
                                                 : MovementRefusal.NONE,
                status == MovementStatus.READY ? Optional.of(endpoint.state()) : Optional.empty());
        }
        @Override
        public Check validate(NativeWorldBindings.Locomotion input,
                              MovementModel.Candidate candidate, MovementTrajectory trajectory) {
            thread();
            long available = trajectory.remainingWork();
            return WorldValues.proof(
                binding.host().validate(WorldValues.locomotion(input, frame()), candidate.phase(),
                                        WorldValues.trajectory(trajectory), available),
                trajectory, available, metadata().source());
        }
        @Override
        public NativeWorldBindings.Observed observe(Observation observed, QueryContext context) {
            thread();
            long available = context.remainingWork();
            var response = Objects.requireNonNull(binding.host().observe(observed, available));
            var status = WorldValues.debit(context, available, response.work(), response.status());
            Optional<NativeWorldBindings.Snapshot> snapshot = Optional.empty();
            if (status == MovementStatus.READY) {
                var v = Objects.requireNonNull(response.snapshot());
                snapshot = Optional.of(new NativeWorldBindings.Snapshot(
                    v.body(), v.source(), v.version(), v.facing(), v.translationTarget(),
                    Optional.ofNullable(v.prediction()), Optional.ofNullable(v.facingTarget())));
            }
            return new NativeWorldBindings.Observed(status, snapshot);
        }
    }
}
