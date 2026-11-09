// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.internal.ffm.RgnFollowingAdmissionInput;
import rgn.internal.ffm.RgnFollowingAdmissionReport;
import rgn.internal.ffm.RgnFollowingGuide;
import rgn.internal.ffm.RgnFollowingSettings;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSessionAdmissionReport;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering;
import rgn.support.Revision;
import rgn.support.Status;

/** Linear guide tracking and bounded local recovery using the native execution owner. */
public final class PathFollowing {
    public record VelocityLimits(double maximumSpeed, double maximumAcceleration, double arrivalRadius,
                                 double slowingRadius, OptionalDouble fleeDistance,
                                 long maximumTerms, long maximumScratchBytes) {
        public VelocityLimits {
            if (maximumTerms < 0 || maximumScratchBytes < 0) {
                throw new IllegalArgumentException("Steering quotas must be nonnegative");
            }
        }
    }

    public record Limits(long maximumLookAheadPhases, long maximumModels, long maximumFixedJunctions,
                         long maximumCandidates, long maximumKeyBytes, long maximumScratchBytes,
                         long maximumRecoveryPhases, long maximumPolicyBytes, long maximumConfigurationBytes,
                         long maximumWireBytes) {
        public Limits {
            if (maximumLookAheadPhases < 0 || maximumModels < 0 || maximumFixedJunctions < 0
                || maximumCandidates < 0 || maximumKeyBytes < 0 || maximumScratchBytes < 0
                || maximumRecoveryPhases < 0 || maximumPolicyBytes < 0 || maximumConfigurationBytes < 0
                || maximumWireBytes < 0) {
                throw new IllegalArgumentException("Following quotas must be nonnegative");
            }
        }
    }

    /** Weights and their order are explicit. Zero recovery phases disables reconnection. */
    public record Settings(String strategy, double lookAheadDistance, double maximumPhaseCost,
                           List<Double> weights, VelocityLimits velocity, Limits limits) {}

    public record Guide(Revision revision, long phaseCount, long episode) {}

    /** Model phases name one zero-based representative per permitted model. */
    public record Permissions(Guide guide, Revision revision, List<Long> modelPhases, List<Long> fixedJunctions) {}

    /** Plan work prepares the policy. Session work also funds the execution it admits. */
    public record Request(Permissions permissions, Revision policy, Revision execution,
                          long maximumPermissionBytes, long maximumWireBytes, long work) {
        public Request {
            if (maximumPermissionBytes < 0 || maximumWireBytes < 0 || work < 0) {
                throw new IllegalArgumentException("Following admission quotas must be nonnegative");
            }
        }
    }

    public record Policy(Status status, Revision guide, Revision permissions, Revision revision,
                         Revision configuration, long work, long residentBytes, long peakBytes,
                         long quotaControlBytes) {}

    public record Admission(Status status, boolean committed, Optional<Policy> policy,
                            Optional<GroundExecution.Report> report, Optional<GroundExecution> execution,
                            Optional<Throwable> callbackFailure, long work) {}

    private PathFollowing() {}

    static MemorySegment write(SteeringWire wire, Settings settings, boolean oriented) {
        var limits = settings.limits();
        var velocity = settings.velocity();
        int count = settings.weights().size();
        if (count > limits.maximumCandidates()) {
            throw new SteeringWire.Failure(Status.MEMORY_LIMIT, Issue.TERM_LIMIT);
        }
        if (count == 0 && !oriented) {
            throw new SteeringWire.Failure(Status.INVALID, Issue.INVALID_SETTINGS);
        }
        var output = RgnFollowingSettings.allocate(wire);
        wire.writeKey(RgnFollowingSettings.strategy(output), settings.strategy(), !oriented || count != 0);
        // K weights are copied in O(K) time and arena bytes after the count
        // and byte preflight. The native resolver separately owns its copy.
        if (count != 0) {
            var weights = wire.allocate(ValueLayout.JAVA_DOUBLE.byteSize() * count,
                ValueLayout.JAVA_DOUBLE.byteAlignment());
            int index = 0;
            for (var weight : settings.weights()) {
                checkLength(index, count, false);
                weights.setAtIndex(ValueLayout.JAVA_DOUBLE, index++, weight);
            }
            checkLength(index, count, true);
            RgnFollowingSettings.weights(output, weights);
        }
        RgnFollowingSettings.weightCount(output, count);
        RgnFollowingSettings.fleeDistance(output, wire.optionalScalar(velocity.fleeDistance()));
        RgnFollowingSettings.lookAheadDistance(output, settings.lookAheadDistance());
        RgnFollowingSettings.maximumPhaseCost(output, settings.maximumPhaseCost());
        RgnFollowingSettings.maximumSpeed(output, velocity.maximumSpeed());
        RgnFollowingSettings.maximumAcceleration(output, velocity.maximumAcceleration());
        RgnFollowingSettings.arrivalRadius(output, velocity.arrivalRadius());
        RgnFollowingSettings.slowingRadius(output, velocity.slowingRadius());
        RgnFollowingSettings.maximumSteeringTerms(output, velocity.maximumTerms());
        RgnFollowingSettings.maximumSteeringScratchBytes(output, velocity.maximumScratchBytes());
        RgnFollowingSettings.maximumLookAheadPhases(output, limits.maximumLookAheadPhases());
        RgnFollowingSettings.maximumModels(output, limits.maximumModels());
        RgnFollowingSettings.maximumFixedJunctions(output, limits.maximumFixedJunctions());
        RgnFollowingSettings.maximumCandidates(output, limits.maximumCandidates());
        RgnFollowingSettings.maximumKeyBytes(output, limits.maximumKeyBytes());
        RgnFollowingSettings.maximumScratchBytes(output, limits.maximumScratchBytes());
        RgnFollowingSettings.maximumRecoveryPhases(output, limits.maximumRecoveryPhases());
        RgnFollowingSettings.maximumPolicyBytes(output, limits.maximumPolicyBytes());
        RgnFollowingSettings.maximumConfigurationBytes(output, limits.maximumConfigurationBytes());
        return output;
    }

    static Optional<Guide> guide(Plan plan) {
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var output = RgnFollowingGuide.allocate(call);
            var status = NativeStatus.decode(RgnNative.rgnFollowingGuide(plan.handle(), output));
            return switch (status) {
                case READY -> Optional.of(new Guide(GroundWire.revision(RgnFollowingGuide.revision(output)),
                    RgnFollowingGuide.phaseCount(output), RgnFollowingGuide.episode(output)));
                case ABSENT, UNSUPPORTED -> Optional.empty();
                default -> throw new PlanningException(new GroundPlanner.Report(status, 0, 0, 0, 0), null);
            };
        } finally {
            plan.leaveNative();
        }
    }

    static Admission admit(Plan plan, GroundExecution execution, Request request) {
        try (var call = Arena.ofConfined()) {
            var wire = new SteeringWire(call, request.maximumWireBytes(), 0);
            var output = RgnFollowingAdmissionReport.allocate(wire);
            var status = NativeStatus.decode(RgnNative.rgnFollowingAdmit(plan.handle(), write(wire, request), output));
            var admission = RgnFollowingAdmissionReport.admission(output);
            boolean committed = RgnSessionAdmissionReport.committed(admission) != 0;
            var report = RgnSessionAdmissionReport.hasExecution(admission) == 0 ? Optional.<GroundExecution.Report>empty()
                : Optional.of(execution.readNativeReport(RgnSessionAdmissionReport.execution(admission)));
            return new Admission(status, committed, readPolicy(output), report,
                committed ? Optional.of(execution) : Optional.empty(), Optional.ofNullable(plan.callbackFailure()),
                RgnFollowingAdmissionReport.work(output));
        } catch (SteeringWire.Failure failure) {
            return new Admission(failure.status, false, Optional.empty(), Optional.empty(), Optional.empty(),
                Optional.empty(), 0);
        }
    }

    private static MemorySegment write(SteeringWire wire, Request request) {
        var permissions = request.permissions();
        int modelCount = permissions.modelPhases().size();
        int fixedCount = permissions.fixedJunctions().size();
        if ((long) modelCount + fixedCount > request.work()) {
            throw new SteeringWire.Failure(Status.WORK_LIMIT, Issue.NONE);
        }
        var output = RgnFollowingAdmissionInput.allocate(wire);
        GroundWire.write(RgnFollowingAdmissionInput.guide(output), permissions.guide().revision());
        GroundWire.write(RgnFollowingAdmissionInput.permissions(output), permissions.revision());
        GroundWire.write(RgnFollowingAdmissionInput.policy(output), request.policy());
        GroundWire.write(RgnFollowingAdmissionInput.execution(output), request.execution());
        RgnFollowingAdmissionInput.episode(output, permissions.guide().episode());
        RgnFollowingAdmissionInput.modelCount(output, modelCount);
        RgnFollowingAdmissionInput.junctionCount(output, fixedCount);
        RgnFollowingAdmissionInput.modelPhases(output, indices(wire, permissions.modelPhases(), modelCount));
        RgnFollowingAdmissionInput.fixedJunctions(output, indices(wire, permissions.fixedJunctions(), fixedCount));
        RgnFollowingAdmissionInput.maximumPermissionBytes(output, request.maximumPermissionBytes());
        RgnFollowingAdmissionInput.work(output, request.work());
        return output;
    }

    // N indices are copied once into O(N) requested bytes after arena preflight.
    private static MemorySegment indices(SteeringWire wire, List<Long> values, int count) {
        if (count == 0) {
            return MemorySegment.NULL;
        }
        var data = wire.allocate(ValueLayout.JAVA_LONG.byteSize() * count, ValueLayout.JAVA_LONG.byteAlignment());
        int index = 0;
        for (var value : values) {
            checkLength(index, count, false);
            if (value < 0) {
                throw new SteeringWire.Failure(Status.INVALID, Issue.INVALID_INPUT);
            }
            data.setAtIndex(ValueLayout.JAVA_LONG, index++, value);
        }
        checkLength(index, count, true);
        return data;
    }

    private static void checkLength(int index, int expected, boolean end) {
        if (end ? index != expected : index >= expected) {
            throw new SteeringWire.Failure(Status.INVALID, Issue.INVALID_INPUT);
        }
    }

    private static Optional<Policy> readPolicy(MemorySegment output) {
        if (RgnFollowingAdmissionReport.hasPolicyReport(output) == 0) {
            return Optional.empty();
        }
        return Optional.of(new Policy(NativeStatus.decode(RgnFollowingAdmissionReport.policyStatus(output)),
            GroundWire.revision(RgnFollowingAdmissionReport.guide(output)),
            GroundWire.revision(RgnFollowingAdmissionReport.permissions(output)),
            GroundWire.revision(RgnFollowingAdmissionReport.policy(output)),
            GroundWire.revision(RgnFollowingAdmissionReport.configuration(output)),
            RgnFollowingAdmissionReport.policyWork(output), RgnFollowingAdmissionReport.residentBytes(output),
            RgnFollowingAdmissionReport.peakBytes(output), RgnFollowingAdmissionReport.quotaControlBytes(output)));
    }
}
