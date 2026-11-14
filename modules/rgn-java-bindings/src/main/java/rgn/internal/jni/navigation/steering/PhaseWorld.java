// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.steering;

import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.movement.NativeWorldBindings;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.motion.steering.SteeringPhase;
import rgn.movement.MovementModel;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.MovementStatus;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementCoverage;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Public steering host over the existing JNI world/trajectory/grant. No physical authority. */
public final class PhaseWorld implements NativeWorldBindings.Provider,
                                         NativeWorldBindings.SteeringHost,
                                         NativeWorldBindings.BoundaryHost {
    private final Thread owner = Thread.currentThread();
    private final PoseSampler pose;
    private SteeringPhase.World world;
    private Attempt active;
    public PhaseWorld(SteeringPhase.World world, PoseSampler pose) {
        this.world = Objects.requireNonNull(world);
        Objects.requireNonNull(world.source());
        Objects.requireNonNull(world.frame());
        Objects.requireNonNull(world.gravity());
        this.pose = pose;
    }
    private void thread() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Steering world belongs to another thread");
    }
    public static final class Attempt implements AutoCloseable {
        private final Thread owner;
        private PhaseWorld parent;
        private SteeringPhase.Host host;
        private SteeringPhase.Boundary boundary;
        private Attempt(PhaseWorld parent, SteeringPhase.Host host,
                        SteeringPhase.Boundary boundary) {
            this.parent = parent;
            this.owner = parent.owner;
            this.host = host;
            this.boundary = boundary;
        }
        @Override
        public void close() {
            if (Thread.currentThread() != owner)
                throw new WrongThreadException("Steering attempt belongs to another thread");
            if (parent == null)
                return;
            if (NativeRawQuery.ownerCallActive())
                throw new ExecutionException(Status.REENTRANT, null);
            parent.active = null;
            parent = null;
            host = null;
            boundary = null;
        }
    }
    /** The native provider has fixed roles; callbacks exist only during this borrowed attempt.
     * Scope state is O(1), without a callback map or extra native owner. */
    public Attempt attempt(SteeringPhase.Host host, SteeringPhase.Boundary boundary) {
        thread();
        Objects.requireNonNull(host);
        if (active != null || NativeRawQuery.ownerCallActive())
            throw new ExecutionException(Status.REENTRANT, null);
        var result = new Attempt(this, host, boundary);
        active = result;
        return result;
    }
    public Status publish(Revision source, Revision frame) {
        thread();
        Objects.requireNonNull(source);
        Objects.requireNonNull(frame);
        if (active != null || NativeRawQuery.ownerCallActive())
            return Status.REENTRANT;
        if (source.identity() != world.source().identity() ||
            Long.compareUnsigned(source.revision(), world.source().revision()) <= 0 ||
            frame.identity() == 0 || frame.revision() == 0)
            return Status.INVALID;
        // One fixed immutable pair, O(1) time/space; no geometry rebuild or grant.
        // VM/host allocations and native validation remain separate costs.
        world = new SteeringPhase.World(source, frame, world.gravity());
        return Status.READY;
    }
    @Override
    public Metadata metadata() {
        thread();
        return new Metadata(world.source(), world.gravity());
    }
    @Override
    public Revision frame() {
        thread();
        return world.frame();
    }
    @Override
    public PoseSampler poseSampler() {
        thread();
        return pose;
    }
    @Override
    public NativeWorldBindings.Definition capabilities() {
        thread();
        return new NativeWorldBindings.Definition(this, null, null, this);
    }
    private SteeringPhase.Locomotion input(NativeWorldBindings.Locomotion value) {
        var settings = value.settings().settings();
        var facing = settings.facing();
        return new SteeringPhase.Locomotion(
            value.observation(), frame(), value.facing(), value.velocity(), value.angularVelocity(),
            value.terminalSpeedLimit(), value.duration(), settings.maximumSpeed(),
            settings.maximumAcceleration(), facing == null ? 0 : facing.maximumSpeed(),
            facing == null ? 0 : facing.maximumAcceleration());
    }
    private static MovementStatus debit(QueryContext context, long available, long used,
                                        Status status) {
        Objects.requireNonNull(status);
        if (used < 0 || used > available || !context.consume(used))
            return MovementStatus.WORK_LIMIT;
        return MovementValues.callback(status);
    }
    @Override
    public NativeWorldBindings.Endpoint resolve(NativeWorldBindings.Locomotion value,
                                                QueryContext context) {
        thread();
        if (active == null)
            return new NativeWorldBindings.Endpoint(MovementStatus.UNSUPPORTED,
                                                    MovementRefusal.CAPABILITY, Optional.empty());
        long available = context.remainingWork();
        var result = Objects.requireNonNull(active.host.resolve(input(value), available));
        var status = debit(context, available, result.work(), result.status());
        return new NativeWorldBindings.Endpoint(
            status,
            status == MovementStatus.REFUSED ? MovementValues.refusal(result.status())
                                             : MovementRefusal.NONE,
            status == MovementStatus.READY ? Optional.of(result.state()) : Optional.empty());
    }
    @Override
    public Check validate(MovementModel.Candidate candidate, MovementTrajectory trajectory) {
        thread();
        return new Check(MovementStatus.UNSUPPORTED, MovementRefusal.CAPABILITY,
                         MovementCoverage.ENDPOINTS, world.source());
    }
    @Override
    public Check validate(NativeWorldBindings.Locomotion value, MovementModel.Candidate candidate,
                          MovementTrajectory trajectory) {
        thread();
        if (active == null)
            return validate(candidate, trajectory);
        long available = trajectory.remainingWork();
        var proof = Objects.requireNonNull(active.host.validate(
            input(value), candidate.phase(), new Trajectory(trajectory), available));
        var status = debit(trajectory, available, proof.work(), proof.status());
        if (status != MovementStatus.READY)
            return new Check(status,
                             status == MovementStatus.REFUSED
                                 ? MovementValues.refusal(proof.status())
                                 : MovementRefusal.NONE,
                             MovementCoverage.ENDPOINTS, world.source());
        var coverage = switch (Objects.requireNonNull(proof.coverage())) {
            case ENDPOINTS -> MovementCoverage.ENDPOINTS;
            case WHOLE_MOVEMENT -> MovementCoverage.WHOLE_MOVEMENT;
        };
        return new Check(status, MovementRefusal.NONE, coverage, proof.source());
    }
    @Override
    public MovementStatus validate(NativeWorldBindings.Locomotion value,
                                   MovementModel.Candidate candidate, MovementTrajectory trajectory,
                                   Revision permit) {
        thread();
        if (active == null || active.boundary == null)
            return MovementStatus.UNSUPPORTED;
        if (!active.boundary.permit().equals(permit))
            return MovementStatus.STALE;
        long available = trajectory.remainingWork();
        var proof = Objects.requireNonNull(active.boundary.validator().validate(
            permit, input(value), candidate.phase(), new Trajectory(trajectory), available));
        return debit(trajectory, available, proof.work(), proof.status());
    }
    /** Delegate directly to the current native scope: expiry, nesting and thread checks
     * belong to NativeTrajectory/QueryScope, not to a second Java loan protocol. */
    private static final class Trajectory implements SteeringPhase.Trajectory {
        private final MovementTrajectory value;
        Trajectory(MovementTrajectory value) { this.value = value; }
        @Override
        public SteeringPhase.Query<MovementExecution.Reference> sample(double time) {
            try {
                var result = value.sample(time);
                return new SteeringPhase.Query<>(result.status(),
                                                 result.value().map(ExecutionValues::reference));
            } catch (RuntimeException error) {
                throw publicFailure(error);
            }
        }
        private static RuntimeException publicFailure(RuntimeException error) {
            // Preserve the public steering borrow diagnostic without another
            // thread/expiry state: the native context remains authoritative.
            return error instanceof IllegalStateException || error instanceof WrongThreadException
                ? new IllegalStateException(
                      "The steering trajectory borrow has ended or belongs to another thread",
                      error)
                : error;
        }
        @Override
        public SteeringPhase.Query<Bounds> bounds(double begin, double end) {
            try {
                var result = value.bounds(begin, end);
                return new SteeringPhase.Query<>(result.status(), result.value());
            } catch (RuntimeException error) {
                throw publicFailure(error);
            }
        }
    }
}
