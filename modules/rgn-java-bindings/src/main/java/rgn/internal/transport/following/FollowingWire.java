// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.following;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.List;
import java.util.Optional;
import java.util.function.BiConsumer;
import rgn.internal.ffm.RgnFollowingAdmissionInput;
import rgn.internal.ffm.RgnFollowingAdmissionReport;
import rgn.internal.ffm.RgnFollowingGuide;
import rgn.internal.ffm.RgnFollowingSettings;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSessionAdmissionReport;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.runtime.navigation.PlanAccess;
import rgn.internal.runtime.steering.NativeSteeringRegistry;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.PathFollowing.Admission;
import rgn.motion.following.PathFollowing.Guide;
import rgn.motion.following.PathFollowing.Policy;
import rgn.motion.following.PathFollowing.Request;
import rgn.motion.following.PathFollowing.Settings;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.SteeringRegistry;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Status;

/** Shared following adaptation; admission borrows the caller's already guarded owner. */
public final class FollowingWire {
    private FollowingWire() {}

    public static MemorySegment write(SteeringWire wire, Settings settings, boolean oriented) {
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
        wire.writeKey(RgnFollowingSettings.strategy(output), settings.strategy(),
                      !oriented || count != 0);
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

    public static Optional<Guide> guide(NavigationPlan plan) {
        try (var access = PlanAccess.borrow(plan); var call = Arena.ofConfined()) {
            var output = RgnFollowingGuide.allocate(call);
            var status = NativeStatus.decode(RgnNative.rgnFollowingGuide(access.handle(), output));
            return switch (status) {
                case READY ->
                    Optional.of(new Guide(GeometryWire.revision(RgnFollowingGuide.revision(output)),
                                          RgnFollowingGuide.phaseCount(output),
                                          RgnFollowingGuide.episode(output)));
                case ABSENT, UNSUPPORTED -> Optional.empty();
                default ->
                    throw new PlanningException(new NavigationPlan.Report(status, 0, 0, 0, 0),
                                                null);
            };
        }
    }

    public static Admission admit(MemorySegment handle, HostCallbacks callbacks,
                                  MovementExecution execution, Request request,
                                  NativeSteeringRegistry.Borrow currentRegistry,
                                  BiConsumer<FollowingProgramWire, SteeringRegistry> adopt) {
        FollowingProgramWire candidate = null;
        NativeSteeringRegistry.Borrow acquiredRegistry = null;
        var selectedRegistry = request.registry().orElse(null);
        try (var call = Arena.ofConfined()) {
            NativeSteeringRegistry.Borrow selected = null;
            if (selectedRegistry != null) {
                if (currentRegistry != null && currentRegistry.isFor(selectedRegistry)) {
                    selected = currentRegistry;
                } else {
                    acquiredRegistry = NativeSteeringRegistry.borrow(selectedRegistry);
                    acquiredRegistry.clearFailure();
                    selected = acquiredRegistry;
                }
            }
            var wire = new SteeringWire(call, request.maximumWireBytes(), 0);
            var output = RgnFollowingAdmissionReport.allocate(wire);
            var input = write(wire, request);
            var source = MemorySegment.NULL;
            if (request.programSource().isPresent()) {
                candidate =
                    new FollowingProgramWire(request.programSource().orElseThrow(), callbacks);
                source = candidate.descriptor(wire);
            }
            int code = RgnNative.rgnFollowingAdmitWithRegistry(
                handle, input, source, selected == null ? MemorySegment.NULL : selected.handle(),
                output);
            var admission = RgnFollowingAdmissionReport.admission(output);
            boolean committed = RgnSessionAdmissionReport.committed(admission) != 0;
            if (committed) {
                var retained = candidate;
                candidate = null;
                adopt.accept(retained, selectedRegistry);
            }
            var status = NativeStatus.decode(code);
            var report = RgnSessionAdmissionReport.hasExecution(admission) == 0
                             ? Optional.<MovementExecution.Report>empty()
                             : Optional.of(NativeExecution.readNativeReport(
                                   execution, RgnSessionAdmissionReport.execution(admission)));
            return new Admission(
                status, committed, readPolicy(output), report,
                committed ? Optional.of(execution) : Optional.empty(),
                Optional.ofNullable(callbacks.failure() != null ? callbacks.failure()
                                    : selected == null          ? null
                                                                : selected.callbackFailure()),
                RgnFollowingAdmissionReport.work(output));
        } catch (SteeringWire.Failure failure) {
            return new Admission(failure.status, false, Optional.empty(), Optional.empty(),
                                 Optional.empty(), Optional.empty(), 0);
        } finally {
            try {
                if (candidate != null)
                    candidate.close();
            } finally {
                if (acquiredRegistry != null)
                    acquiredRegistry.close();
            }
        }
    }

    private static MemorySegment write(SteeringWire wire, Request request) {
        var permissions = request.permissions();
        int modelCount = permissions.modelPhases().size();
        int fixedCount = permissions.fixedJunctions().size();
        if ((long)modelCount + fixedCount > request.work()) {
            throw new SteeringWire.Failure(Status.WORK_LIMIT, Issue.NONE);
        }
        var output = RgnFollowingAdmissionInput.allocate(wire);
        GeometryWire.write(RgnFollowingAdmissionInput.guide(output),
                           permissions.guide().revision());
        GeometryWire.write(RgnFollowingAdmissionInput.permissions(output), permissions.revision());
        GeometryWire.write(RgnFollowingAdmissionInput.policy(output), request.policy());
        GeometryWire.write(RgnFollowingAdmissionInput.execution(output), request.execution());
        RgnFollowingAdmissionInput.episode(output, permissions.guide().episode());
        RgnFollowingAdmissionInput.modelCount(output, modelCount);
        RgnFollowingAdmissionInput.junctionCount(output, fixedCount);
        RgnFollowingAdmissionInput.modelPhases(
            output, indices(wire, permissions.modelPhases(), modelCount));
        RgnFollowingAdmissionInput.fixedJunctions(
            output, indices(wire, permissions.fixedJunctions(), fixedCount));
        RgnFollowingAdmissionInput.maximumPermissionBytes(output, request.maximumPermissionBytes());
        RgnFollowingAdmissionInput.work(output, request.work());
        return output;
    }

    // N indices are copied once into O(N) requested bytes after arena preflight.
    private static MemorySegment indices(SteeringWire wire, List<Long> values, int count) {
        if (count == 0) {
            return MemorySegment.NULL;
        }
        var data = wire.allocate(ValueLayout.JAVA_LONG.byteSize() * count,
                                 ValueLayout.JAVA_LONG.byteAlignment());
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
        return Optional.of(
            new Policy(NativeStatus.decode(RgnFollowingAdmissionReport.policyStatus(output)),
                       GeometryWire.revision(RgnFollowingAdmissionReport.guide(output)),
                       GeometryWire.revision(RgnFollowingAdmissionReport.permissions(output)),
                       GeometryWire.revision(RgnFollowingAdmissionReport.policy(output)),
                       GeometryWire.revision(RgnFollowingAdmissionReport.configuration(output)),
                       RgnFollowingAdmissionReport.policyWork(output),
                       RgnFollowingAdmissionReport.residentBytes(output),
                       RgnFollowingAdmissionReport.peakBytes(output),
                       RgnFollowingAdmissionReport.quotaControlBytes(output)));
    }
}
