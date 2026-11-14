// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.following;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeRegistry.Detail;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringRecipe.Axes;
import rgn.motion.following.PathFollowing;
import rgn.movement.MovementStatus;
import rgn.movement.Observation;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** Data for the existing native following policy and execution authority. */
public final class NativeFollowing {
    private NativeFollowing() {}
    public record Input(Revision sequence, Revision permissions, Revision policy,
                        List<Long> modelPhases, List<Long> fixedJunctions, Optional<Source> source,
                        Optional<PathFollowing.Guide> guide,
                        Optional<PathFollowing.ProgramSource> programSource) {
        public Input(Revision sequence, Revision permissions, Revision policy,
                     List<Long> modelPhases, List<Long> fixedJunctions, Optional<Source> source) {
            this(sequence, permissions, policy, modelPhases, fixedJunctions, source,
                 Optional.empty(), Optional.empty());
        }
        /** Real public guide/episode and callback source; no path or branch selection in Java. */
        public Input(PathFollowing.Permissions permissions, Revision policy,
                     Optional<PathFollowing.ProgramSource> source) {
            this(permissions.guide().revision(), permissions.revision(), policy,
                 permissions.modelPhases(), permissions.fixedJunctions(), Optional.empty(),
                 Optional.of(permissions.guide()), source);
        }
        public Input {
            Objects.requireNonNull(sequence);
            Objects.requireNonNull(permissions);
            Objects.requireNonNull(policy);
            modelPhases = List.copyOf(modelPhases);
            fixedJunctions = List.copyOf(fixedJunctions);
            Objects.requireNonNull(source);
            Objects.requireNonNull(guide);
            Objects.requireNonNull(programSource);
            if (source.isPresent() && programSource.isPresent())
                throw new IllegalArgumentException("Choose one following observation source");
        }
    }
    /** Work funds preparation AND the admitted execution. Input bytes bound temporary permissions;
     * control bytes bound the retained grant. Source conversion has its per-query cap; source
     * shared-control allocations use the session's retained PMR. Host/VM payloads are separate. */
    public record Limits(long work, long maximumInputBytes, long maximumControlBytes,
                         long maximumSourceBytes) {
        public Limits {
            if (work < 0 || maximumInputBytes < 0 || maximumControlBytes < 0 ||
                maximumSourceBytes < 0)
                throw new IllegalArgumentException("Negative following limit");
        }
    }
    /** Static preparation borrows this work; execution retains the original plan grant.
     * Its single execution slot is already accounted in the plan's opening handle cap. */
    public record PreparationLimits(long work, long maximumInputBytes, long maximumSourceBytes) {
        public PreparationLimits {
            if (work < 0 || maximumInputBytes < 0 || maximumSourceBytes < 0)
                throw new IllegalArgumentException("Negative following preparation limit");
        }
    }
    public record Report(Revision input, Revision policy, Revision permissions,
                         Revision configuration, MovementStatus detail, long work,
                         long residentBytes, long peakBytes, long controlBytes) {}
    public record Result(NativeExecution.Admission admission, Optional<Report> following,
                         long conversionPeakBytes) {}
    public record Query(Observation observed, Steering.Epoch epoch, Vec3 guide, double duration,
                        long phase, long branch, Axes recipe, SteeringSettings settings) {}
    public record Response(Detail detail, Optional<Steering.ExtendedComposition> composition,
                           long body, Revision source, long version, Steering.Epoch epoch) {
        public Response {
            Objects.requireNonNull(detail);
            Objects.requireNonNull(composition);
            Objects.requireNonNull(source);
            Objects.requireNonNull(epoch);
        }
    }
    public interface Source {
        Revision frame();
        Response acquire(Query query, QueryContext context);
    }
}
