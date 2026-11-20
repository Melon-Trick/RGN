// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.following;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.geometry.Vec3;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRegistry;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

/** Native linear following and bounded local recovery configuration/results. */
public final class PathFollowing {
    public record
        VelocityLimits(double maximumSpeed, double maximumAcceleration, double arrivalRadius,
                       double slowingRadius, OptionalDouble fleeDistance, long maximumTerms,
                       long maximumScratchBytes) {
        public VelocityLimits {
            if (maximumTerms < 0 || maximumScratchBytes < 0) {
                throw new IllegalArgumentException("Steering quotas must be nonnegative");
            }
        }
    }

    public record
        Limits(long maximumLookAheadPhases, long maximumModels, long maximumFixedJunctions,
               long maximumCandidates, long maximumKeyBytes, long maximumScratchBytes,
               long maximumRecoveryPhases, long maximumPolicyBytes, long maximumConfigurationBytes,
               long maximumWireBytes) {
        public Limits {
            if (maximumLookAheadPhases < 0 || maximumModels < 0 || maximumFixedJunctions < 0 ||
                maximumCandidates < 0 || maximumKeyBytes < 0 || maximumScratchBytes < 0 ||
                maximumRecoveryPhases < 0 || maximumPolicyBytes < 0 ||
                maximumConfigurationBytes < 0 || maximumWireBytes < 0) {
                throw new IllegalArgumentException("Following quotas must be nonnegative");
            }
        }
    }

    /** World length, time and length per second squared. The fixed distance becomes the cap. */
    public record AdaptiveSettings(double minimumLookAheadDistance, double lookAheadTime,
                                   double maximumLateralAcceleration) {}

    /** Weights and their order are explicit. Zero recovery phases disables reconnection. */
    public record Settings(String strategy, double lookAheadDistance, double maximumPhaseCost,
                           List<Double> weights, VelocityLimits velocity, Limits limits,
                           Optional<AdaptiveSettings> adaptive) {
        public Settings(String strategy, double lookAheadDistance, double maximumPhaseCost,
                        List<Double> weights, VelocityLimits velocity, Limits limits) {
            this(strategy,
                 lookAheadDistance,
                 maximumPhaseCost,
                 weights,
                 velocity,
                 limits,
                 Optional.empty());
        }
        public Settings { Objects.requireNonNull(adaptive); }
    }

    public record Guide(Revision revision, long phaseCount, long episode) {}

    /** Model phases name one zero-based representative per permitted model. */
    public record Permissions(Guide guide, Revision revision, List<Long> modelPhases,
                              List<Long> fixedJunctions) {}

    public record ProgramQuery(Observation observed, Epoch epoch, Vec3 guidePoint, double duration,
                               long phase) {}

    public record ProgramObservation(SteeringProgram.Observation value, long body, Revision source,
                                     long version, Epoch epoch) {
        public ProgramObservation {
            Objects.requireNonNull(value);
            Objects.requireNonNull(source);
            Objects.requireNonNull(epoch);
        }
    }

    /** Owner-thread reads. The acquisition scope ends when the callback returns. */
    public interface ProgramCallbacks {
        Revision frame();
        ProgramObservation acquire(ProgramQuery query, SteeringProgram.Acquisition selected);
    }

    public record ProgramSource(ProgramCallbacks callbacks, long maximumObservationBytes) {
        public ProgramSource {
            Objects.requireNonNull(callbacks);
            if (maximumObservationBytes < 0)
                throw new IllegalArgumentException(
                    "Following observation bytes must be nonnegative");
        }
    }

    /** Plan work prepares the policy. Session work also funds the execution it admits. */
    public record
        Request(Permissions permissions, Revision policy, Revision execution,
                long maximumPermissionBytes, long maximumWireBytes, long work,
                Optional<ProgramSource> programSource, Optional<SteeringRegistry> registry) {
        public Request(Permissions permissions, Revision policy, Revision execution,
                       long maximumPermissionBytes, long maximumWireBytes, long work) {
            this(permissions, policy, execution, maximumPermissionBytes, maximumWireBytes, work,
                 Optional.empty(), Optional.empty());
        }
        public Request(Permissions permissions, Revision policy, Revision execution,
                       long maximumPermissionBytes, long maximumWireBytes, long work,
                       Optional<ProgramSource> programSource) {
            this(permissions, policy, execution, maximumPermissionBytes, maximumWireBytes, work,
                 programSource, Optional.empty());
        }
        /** Explicit registry selection; the admitted plan retains its native callback owner. */
        public Request usingRegistry(SteeringRegistry value) {
            return new Request(permissions, policy, execution, maximumPermissionBytes,
                               maximumWireBytes, work, programSource, Optional.of(value));
        }
        public Request {
            Objects.requireNonNull(programSource);
            Objects.requireNonNull(registry);
            if (maximumPermissionBytes < 0 || maximumWireBytes < 0 || work < 0) {
                throw new IllegalArgumentException(
                    "Following admission quotas must be nonnegative");
            }
        }
    }

    public record Policy(Status status, Revision guide, Revision permissions, Revision revision,
                         Revision configuration, long work, long residentBytes, long peakBytes,
                         long quotaControlBytes) {}

    public record
        Admission(Status status, boolean committed, Optional<Policy> policy,
                  Optional<MovementExecution.Report> report, Optional<MovementExecution> execution,
                  Optional<Throwable> callbackFailure, long work) {}

    private PathFollowing() {}
}
