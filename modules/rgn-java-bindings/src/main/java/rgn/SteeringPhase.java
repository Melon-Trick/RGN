// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.function.LongFunction;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Reference;
import rgn.GroundPlanner.HostCallbacks;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest.SampledMove;
import rgn.Steering.Epoch;
import rgn.Steering.ExtendedComposition;
import rgn.Steering.ExtendedReport;
import rgn.Steering.FacingObservation;
import rgn.Steering.Input;
import rgn.Steering.Limits;
import rgn.Steering.Selection;
import rgn.Steering.Settings;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnMove;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnPlanReport;
import rgn.internal.ffm.RgnReferenceSample;
import rgn.internal.ffm.RgnResolveSteeringPhase;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSampledMove;
import rgn.internal.ffm.RgnSampledStep;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnSteeringFacingObservation;
import rgn.internal.ffm.RgnSteeringBoundary;
import rgn.internal.ffm.RgnSteeringLocomotion;
import rgn.internal.ffm.RgnSteeringPhaseHost;
import rgn.internal.ffm.RgnSteeringPhaseInput;
import rgn.internal.ffm.RgnSteeringPhaseProof;
import rgn.internal.ffm.RgnSteeringPhaseReport;
import rgn.internal.ffm.RgnSteeringSelectedPhaseReport;
import rgn.internal.ffm.RgnValidateSteeringPhase;
import rgn.internal.ffm.RgnValidateSteeringBoundary;
import rgn.internal.ffm.RgnVec3;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;

/** One local steering phase, admitted against a host's physical world. */
public final class SteeringPhase implements AutoCloseable {
    public record World(Revision source, Revision frame, Vec3 gravity) {}

    public record PhysicalLimits(double positionError, double velocityError, double timeError, double maximumStep,
                                 long checkBytes, long samplingBytes, long maximumModelBytes) {
        public PhysicalLimits {
            if (checkBytes < 0 || samplingBytes < 0 || maximumModelBytes < 0) {
                throw new IllegalArgumentException("Phase byte limits must be nonnegative");
            }
        }
    }

    public sealed interface Model permits CubicModel, SampledModel {}

    /** The cubic model keeps one host state. Use sampled states when the state identity changes. */
    public record CubicModel(Move move, OptionalDouble maximumControlAcceleration) implements Model {}

    public record SampledModel(SampledMove move) implements Model {}

    public record Request(World world, long body, Revision execution, Revision configuration,
                          Observation observed, double duration, Settings steering, Limits limits,
                          PhysicalLimits physical, Model model, ExtendedComposition composition,
                          Selection selection) {
        public Request {
            if ((composition == null) == (selection == null)) {
                throw new IllegalArgumentException("Provide one steering composition or selection");
            }
        }

        public Request(World world, long body, Revision execution, Revision configuration,
                       Observation observed, double duration, Settings steering, Limits limits,
                       PhysicalLimits physical, Model model, ExtendedComposition composition) {
            this(world, body, execution, configuration, observed, duration, steering, limits,
                physical, model, composition, null);
        }

        public Request withSelection(Selection value) {
            return new Request(world, body, execution, configuration, observed, duration, steering, limits,
                physical, model, null, Objects.requireNonNull(value));
        }
    }

    public record Locomotion(Observation observed, Revision frame, Optional<FacingObservation> facing,
                             Optional<Vec3> velocity, Optional<Vec3> angularVelocity, OptionalDouble terminalSpeedLimit,
                             double duration, double maximumSpeed, double maximumAcceleration,
                             double maximumAngularSpeed, double maximumAngularAcceleration) {}

    /** A ready endpoint must belong to the same body and the observed world. */
    public record Endpoint(Status status, State state, long work) {}

    public enum Coverage { ENDPOINTS, WHOLE_MOVEMENT }

    public record Proof(Status status, Revision source, Coverage coverage, long work) {}

    /** Synchronous queries. The host checks the complete oriented body and contacts during the phase. */
    public interface Host {
        Endpoint resolve(Locomotion input, long availableWork);
        Proof validate(Locomotion input, Phase phase, Trajectory trajectory, long availableWork);
    }

    public record BoundaryProof(Status status, long work) {}

    @FunctionalInterface
    public interface BoundaryValidator {
        /** Certify the candidate and a bounded physical fallback from its endpoint. */
        BoundaryProof validate(Revision permit, Locomotion input, Phase phase, Trajectory trajectory,
                               long availableWork);
    }

    public record Boundary(Revision permit, BoundaryValidator validator) {
        public Boundary {
            Objects.requireNonNull(permit);
            Objects.requireNonNull(validator);
        }
    }

    public record Diagnostics(Status status, Optional<ExtendedReport> preference, long work,
                              long preparationWork, long preparationPeakBytes, OptionalLong branch) {
        public Diagnostics(Status status, Optional<ExtendedReport> preference, long work,
                           long preparationWork, long preparationPeakBytes) {
            this(status, preference, work, preparationWork, preparationPeakBytes, OptionalLong.empty());
        }
    }

    public record Preparation(Diagnostics diagnostics, Optional<SteeringPhase> phase) {}

    public record Query<T>(Status status, Optional<T> value) {}

    /** Read-only borrow valid on the callback thread for the duration of validation. */
    public static final class Trajectory {
        private final long token;
        private final Thread owner = Thread.currentThread();
        private final MemorySegment reference;
        private final MemorySegment bounds;
        private boolean active = true;

        private Trajectory(long token, SteeringWire wire) {
            this(token, RgnReferenceSample.allocate(wire), RgnBounds.allocate(wire));
        }

        private Trajectory(long token, MemorySegment reference, MemorySegment bounds) {
            this.token = token;
            this.reference = reference;
            this.bounds = bounds;
        }

        public Query<Reference> sample(double time) {
            requireActive();
            var status = Status.fromWire(RgnNative.rgnSteeringTrajectorySample(token, time, reference));
            return new Query<>(status, status == Status.READY ? Optional.of(ExecutionWire.reference(reference))
                                                             : Optional.empty());
        }

        public Query<Bounds> bounds(double begin, double end) {
            requireActive();
            var status = Status.fromWire(RgnNative.rgnSteeringTrajectoryBounds(token, begin, end, bounds));
            return new Query<>(status, status == Status.READY
                ? Optional.of(new Bounds(GroundWire.point(RgnBounds.minimum(bounds)),
                    GroundWire.point(RgnBounds.maximum(bounds)))) : Optional.empty());
        }

        private void requireActive() {
            if (Thread.currentThread() != owner || !active) {
                throw new IllegalStateException("The steering trajectory borrow has ended or belongs to another thread");
            }
        }
    }

    private final Plan plan;
    private final GroundExecution execution;

    private SteeringPhase(Plan plan, GroundExecution execution) {
        this.plan = plan;
        this.execution = execution;
    }

    public GroundExecution execution() {
        plan.requireOpen();
        return execution;
    }

    /** Publish a newer world and its frame so proposals check that physical revision. */
    public Status publishWorld(Revision world, Revision frame) {
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var source = RgnRevision.allocate(call);
            var reference = RgnRevision.allocate(call);
            GroundWire.write(source, world);
            GroundWire.write(reference, frame);
            return Status.fromWire(RgnNative.rgnSteeringPublishWorld(plan.handle(), source, reference));
        } finally {
            plan.leaveNative();
        }
    }

    @Override
    public void close() {
        plan.close();
    }

    static Preparation prepare(Request request, Host host) {
        return prepare(request, host, null);
    }

    static Preparation prepare(Request request, Host host, Boundary boundary) {
        Objects.requireNonNull(request);
        Objects.requireNonNull(host);
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, request.limits());
            try {
                var input = writeRequest(wire, request);
                boolean conditional = request.selection() != null;
                var intent = conditional ? wire.selection(request.selection()) : wire.extendedComposition(request.composition());
                boolean extended = conditional || boundary != null;
                var selected = extended ? RgnSteeringSelectedPhaseReport.allocate(wire) : MemorySegment.NULL;
                var output = extended ? RgnSteeringSelectedPhaseReport.phase(selected) : RgnSteeringPhaseReport.allocate(wire);
                var callbacks = new HostCallbacks();
                var nativeHost = host(arena, wire, host, callbacks);
                var nativeBoundary = boundary == null ? MemorySegment.NULL : boundary(arena, wire, boundary, callbacks);
                Plan plan;
                try {
                    plan = GroundPlanner.openNative(false, callbacks, (call, lifetime, ignored, handle, planReport) -> {
                        int result;
                        if (boundary != null) {
                            result = RgnNative.rgnSteeringPrepareRetainedPhase(input,
                                conditional ? MemorySegment.NULL : intent, conditional ? intent : MemorySegment.NULL,
                                nativeHost, nativeBoundary, handle, selected);
                        } else {
                            result = conditional
                                ? RgnNative.rgnSteeringPrepareSelectedPhase(input, intent, nativeHost, handle, selected)
                                : RgnNative.rgnSteeringPreparePhase(input, intent, nativeHost, handle, output);
                        }
                        RgnPlanReport.status(planReport, result);
                        RgnPlanReport.work(planReport, RgnSteeringPhaseReport.work(output));
                        return result;
                    });
                } catch (PlanningException refused) {
                    if (refused.getCause() != null) {
                        throw refused;
                    }
                    return new Preparation(readDiagnostics(refused.report().status(), output, selected, wire.used()),
                        Optional.empty());
                }
                try {
                    var result = plan.adoptExecution(RgnSteeringPhaseReport.execution(output));
                    return new Preparation(readDiagnostics(Status.READY, output, selected, wire.used()),
                        Optional.of(new SteeringPhase(plan, result)));
                } catch (RuntimeException | Error failure) {
                    plan.close();
                    throw failure;
                }
            } catch (SteeringWire.Failure failure) {
                return new Preparation(new Diagnostics(failure.status, Optional.empty(), 0, 0, 0), Optional.empty());
            }
        }
    }

    private static MemorySegment writeRequest(SteeringWire wire, Request request) {
        var output = RgnSteeringPhaseInput.allocate(wire);
        var observed = request.observed();
        var world = request.world();
        wire.writeInput(RgnSteeringPhaseInput.steering(output), new Input(observed.state(), request.configuration(),
            new Epoch(world.frame(), observed.time()), request.duration(), request.steering(), request.limits()));
        GroundWire.write(RgnSteeringPhaseInput.world(output), world.source());
        GroundWire.write(RgnSteeringPhaseInput.frame(output), world.frame());
        GroundWire.write(RgnSteeringPhaseInput.execution(output), request.execution());
        GroundWire.write(RgnSteeringPhaseInput.observedSource(output), observed.source());
        observed.owner().ifPresent(owner -> GroundWire.write(RgnSteeringPhaseInput.observedOwner(output), owner));
        GroundWire.write(RgnSteeringPhaseInput.gravity(output), world.gravity());
        RgnSteeringPhaseInput.body(output, request.body());
        RgnSteeringPhaseInput.observedBody(output, observed.body());
        RgnSteeringPhaseInput.observationVersion(output, observed.version());
        var physical = request.physical();
        RgnSteeringPhaseInput.positionError(output, physical.positionError());
        RgnSteeringPhaseInput.velocityError(output, physical.velocityError());
        RgnSteeringPhaseInput.timeError(output, physical.timeError());
        RgnSteeringPhaseInput.maximumStep(output, physical.maximumStep());
        RgnSteeringPhaseInput.checkBytes(output, physical.checkBytes());
        RgnSteeringPhaseInput.samplingBytes(output, physical.samplingBytes());
        RgnSteeringPhaseInput.maximumModelBytes(output, physical.maximumModelBytes());
        switch (request.model()) {
            case CubicModel model -> {
                var movement = RgnMove.allocate(wire);
                GroundWire.write(movement, model.move());
                RgnSteeringPhaseInput.model(output, movement);
                RgnSteeringPhaseInput.maximumControlAcceleration(output, wire.optionalScalar(model.maximumControlAcceleration()));
            }
            case SampledModel model -> writeSampledModel(wire, output, model.move(), request.limits().work());
        }
        return output;
    }

    // N caller-owned ticks are copied in O(N) time and bounded arena bytes.
    // Native conversion and retained trace storage have a separate byte limit.
    private static void writeSampledModel(SteeringWire wire, MemorySegment output, SampledMove model, long work) {
        int count = model.steps().size();
        if (count == 0) {
            throw new SteeringWire.Failure(Status.INVALID, Steering.Issue.INVALID_INPUT);
        }
        if (count > work) {
            throw new SteeringWire.Failure(Status.WORK_LIMIT, Steering.Issue.NONE);
        }
        var movement = RgnSampledMove.allocate(wire);
        GroundWire.write(movement, model, 0, count);
        var steps = RgnSampledStep.allocateArray(count, wire);
        int index = 0;
        for (var step : model.steps()) {
            if (index >= count) {
                throw new SteeringWire.Failure(Status.INVALID, Steering.Issue.INVALID_INPUT);
            }
            GroundWire.write(RgnSampledStep.asSlice(steps, index++), step);
        }
        if (index != count) {
            throw new SteeringWire.Failure(Status.INVALID, Steering.Issue.INVALID_INPUT);
        }
        RgnSteeringPhaseInput.sampledModel(output, movement);
        RgnSteeringPhaseInput.sampledSteps(output, steps);
        RgnSteeringPhaseInput.sampledStepCount(output, count);
    }

    private static MemorySegment host(Arena arena, SteeringWire wire, Host host, HostCallbacks callbacks) {
        var output = RgnSteeringPhaseHost.allocate(wire);
        RgnSteeringPhaseHost.resolve(output, RgnResolveSteeringPhase.allocate((user, input, endpoint, available, work) -> {
            try {
                var result = host.resolve(readLocomotion(input), available);
                if (result.status() == Status.READY) {
                    GroundWire.write(endpoint.reinterpret(RgnState.sizeof()), result.state());
                }
                return HostCallbacks.outcome(result.status(), result.work(), available, work);
            } catch (Throwable failure) {
                return callbacks.failed(failure);
            }
        }, arena));
        RgnSteeringPhaseHost.validate(output, validator(arena, callbacks, host::validate,
            token -> new Trajectory(token, wire)));
        return output;
    }

    private static MemorySegment boundary(Arena arena, SteeringWire wire, Boundary boundary, HostCallbacks callbacks) {
        var output = RgnSteeringBoundary.allocate(wire);
        GroundWire.write(RgnSteeringBoundary.permit(output), boundary.permit());
        RgnSteeringBoundary.validate(output, RgnValidateSteeringBoundary.allocate(
            (user, input, phase, token, permit, available, work) -> {
                try {
                    var trajectory = new Trajectory(token, wire);
                    try {
                        var proof = boundary.validator().validate(
                            GroundWire.revision(permit.reinterpret(RgnRevision.sizeof())), readLocomotion(input),
                            GroundWire.phase(phase.reinterpret(RgnPhase.sizeof())), trajectory, available);
                        return HostCallbacks.outcome(proof.status(), proof.work(), available, work);
                    } finally {
                        trajectory.active = false;
                    }
                } catch (Throwable failure) {
                    return callbacks.failed(failure);
                }
            }, arena));
        return output;
    }

    static MemorySegment retainedValidator(Arena arena, SegmentAllocator scratch, HostCallbacks callbacks,
                                           Validator validate) {
        // Synchronous validation reuses two fixed buffers in O(1) retained
        // space. Each callback gets a fresh borrow that expires on return.
        var reference = RgnReferenceSample.allocate(scratch);
        var bounds = RgnBounds.allocate(scratch);
        return validator(arena, callbacks, validate, token -> new Trajectory(token, reference, bounds));
    }

    @FunctionalInterface
    interface Validator {
        Proof validate(Locomotion input, Phase phase, Trajectory trajectory, long available);
    }

    private static MemorySegment validator(Arena arena, HostCallbacks callbacks, Validator validate,
                                           LongFunction<Trajectory> borrow) {
        return RgnValidateSteeringPhase.allocate((user, input, phase, token, proof, available, work) -> {
            try {
                var trajectory = borrow.apply(token);
                try {
                    var result = validate.validate(readLocomotion(input),
                        GroundWire.phase(phase.reinterpret(RgnPhase.sizeof())), trajectory, available);
                    if (result.status() == Status.READY) {
                        var record = proof.reinterpret(RgnSteeringPhaseProof.sizeof());
                        GroundWire.write(RgnSteeringPhaseProof.source(record), result.source());
                        RgnSteeringPhaseProof.coverage(record, switch (result.coverage()) {
                            case ENDPOINTS -> RgnNative.rgnSteeringEndpointsOnly();
                            case WHOLE_MOVEMENT -> RgnNative.rgnSteeringWholeMovement();
                        });
                    }
                    return HostCallbacks.outcome(result.status(), result.work(), available, work);
                } finally {
                    trajectory.active = false;
                }
            } catch (SteeringWire.Failure failure) {
                return failure.status.wire;
            } catch (Throwable failure) {
                return callbacks.failed(failure);
            }
        }, arena);
    }

    static Locomotion readLocomotion(MemorySegment input) {
        var value = input.reinterpret(RgnSteeringLocomotion.sizeof());
        var facing = RgnSteeringLocomotion.facing(value);
        var cap = RgnSteeringLocomotion.terminalSpeedLimit(value);
        return new Locomotion(ExecutionWire.observation(RgnSteeringLocomotion.observed(value)),
            GroundWire.revision(RgnSteeringLocomotion.frame(value)),
            facing.equals(MemorySegment.NULL) ? Optional.empty() : Optional.of(readFacing(facing)),
            vector(RgnSteeringLocomotion.velocity(value)), vector(RgnSteeringLocomotion.angularVelocity(value)),
            cap.equals(MemorySegment.NULL) ? OptionalDouble.empty()
                : OptionalDouble.of(cap.reinterpret(JAVA_DOUBLE.byteSize()).get(JAVA_DOUBLE, 0)),
            RgnSteeringLocomotion.duration(value), RgnSteeringLocomotion.maximumSpeed(value),
            RgnSteeringLocomotion.maximumAcceleration(value), RgnSteeringLocomotion.maximumAngularSpeed(value),
            RgnSteeringLocomotion.maximumAngularAcceleration(value));
    }

    private static FacingObservation readFacing(MemorySegment value) {
        var facing = value.reinterpret(RgnSteeringFacingObservation.sizeof());
        return new FacingObservation(GroundWire.point(RgnSteeringFacingObservation.forward(facing)),
            GroundWire.point(RgnSteeringFacingObservation.angularVelocity(facing)),
            SteeringWire.readEpoch(RgnSteeringFacingObservation.epoch(facing)),
            vector(RgnSteeringFacingObservation.upHint(facing)).orElse(null));
    }

    private static Optional<Vec3> vector(MemorySegment value) {
        return value.equals(MemorySegment.NULL) ? Optional.empty()
                                              : Optional.of(GroundWire.point(value.reinterpret(RgnVec3.sizeof())));
    }

    private static Diagnostics readDiagnostics(Status status, MemorySegment output, MemorySegment selected,
                                               long wireBytes) {
        var preferenceStatus = Status.fromWire(RgnSteeringPhaseReport.preferenceStatus(output));
        var nativePreference = RgnSteeringPhaseReport.preference(output);
        var preference = preferenceStatus == Status.ABSENT ? Optional.<ExtendedReport>empty() :
            Optional.of(Steering.readExtended(preferenceStatus, nativePreference, wireBytes));
        var branch = selected.equals(MemorySegment.NULL) || RgnSteeringSelectedPhaseReport.hasBranch(selected) == 0
            ? OptionalLong.empty() : OptionalLong.of(RgnSteeringSelectedPhaseReport.branch(selected));
        return new Diagnostics(status, preference, RgnSteeringPhaseReport.work(output),
            RgnSteeringPhaseReport.preparationWork(output), RgnSteeringPhaseReport.preparationPeakBytes(output), branch);
    }
}
