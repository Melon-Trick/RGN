// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement.preparation;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.movement.State;
import rgn.movement.MovementModel;
import rgn.movement.MovementStatus;
import rgn.movement.MovementRefusal;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.support.Revision;
import rgn.support.Status;
import rgn.internal.runtime.preparation.NativeGenericPreparation;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.runtime.preparation.NativeMovementPreparation;
import rgn.movement.MovementValidator;
import rgn.movement.MovementWorld;
import rgn.navigation.NavigationPlan;
import rgn.navigation.search.SampledSearchRequest;

/** Domain-independent host preparation; the returned plans own their native resources. */
public interface MovementPreparation {
    /** Prepare one native candidate under a live, physically checked host world. */
    PreparedMovement.Result prepare(PreparedMovement.Request request, MovementWorld world);
    sealed interface Target permits Goal, Endpoint, Query {}
    enum Goal implements Target { INSTANCE }
    record Endpoint(State state) implements Target {
        public Endpoint { Objects.requireNonNull(state); }
    }
    record Query(long id) implements Target {}
    record Phase(MovementModel model, Target target, double duration) {
        public Phase {
            Objects.requireNonNull(model);
            Objects.requireNonNull(target);
        }
    }
    record Limits(long maximumPhases, long maximumWireBytes, long maximumCallbackWireBytes,
                  long conversionBytes, long checkBytes, long sequenceScratchBytes,
                  long sequenceBytes, long samplingBytes, long maximumPlanBytes, long work) {
        public Limits {
            if (maximumPhases < 0 || maximumWireBytes < 0 || maximumCallbackWireBytes < 0 ||
                conversionBytes < 0 || checkBytes < 0 || sequenceScratchBytes < 0 ||
                sequenceBytes < 0 || samplingBytes < 0 || maximumPlanBytes < 0 || work < 0)
                throw new IllegalArgumentException("Negative preparation quota");
        }
    }
    /** Phases are borrowed and stable through prepare. Null endpoints/pose explicitly omit them. */
    record Request(Revision world, Revision request, long body, Vec3 gravity, State start,
                   State goal, List<Phase> phases, MovementEndpointQueries endpoints,
                   PoseSampler pose, PreparationSettings settings, Limits limits) {
        public Request {
            Objects.requireNonNull(world);
            Objects.requireNonNull(request);
            Objects.requireNonNull(gravity);
            Objects.requireNonNull(start);
            Objects.requireNonNull(goal);
            Objects.requireNonNull(phases);
            Objects.requireNonNull(settings);
            Objects.requireNonNull(limits);
        }
    }
    record Statistics(long totalWork, long nativeWork, long preparedPhases, long peakScratchBytes,
                      long residentBytes, long peakRetainedBytes, long controlBytes,
                      long conversionPeakBytes, long planBytes) {}
    record Sequence(Revision source, Optional<Revision> queries, double duration, double cost) {}
    record Report(Status status, Revision request, MovementStatus detail, MovementRefusal refusal,
                  Statistics statistics, Optional<Sequence> sequence, long wireBytes) {}
    record Result(Report report, Optional<NavigationPlan> plan, Optional<Throwable> cause) {}
    /** Complete native preparation; a refused result retains facts, never a partial plan. */
    default Result prepare(Request request, MovementValidator validator) {
        Objects.requireNonNull(request);
        Objects.requireNonNull(validator);
        return NativeGenericPreparation.prepare(request, validator);
    }

    /** Uses the shared loader and one stateless native implementation, without a work budget. */
    static MovementPreparation load(Path path) throws IOException {
        NativeLibrary.load(path);
        return new NativeMovementPreparation();
    }

    /** Search a finite host graph without constructing or sampling a mesh. */
    NavigationPlan open(SampledSearchRequest request, MovementValidator validator);

    /** Prepare a host-described sequence without route search or mesh sampling. */
    NavigationPlan prepare(MovementSequenceRequest request, MovementValidator host);
}
