// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.jni.support.NativeOwner;
import rgn.motion.steering.Steering.Condition;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringChoice;
import rgn.motion.steering.SteeringRecipe.Axes;
import rgn.movement.State;
import rgn.support.Status;

/** Actual native choice for profile capture. Public steering factories are not switched yet. */
public final class NativeChoice extends NativeOwner {
    /** Typed facade access only: callers still need a real, checked native choice.
     * This adds no peer, grant, lifetime flag or algorithm to the facade. */
    public interface Binding {
        NativeChoice nativeChoice();
    }
    public static NativeChoice nativeValue(SteeringChoice value) {
        if (!(Objects.requireNonNull(value) instanceof Binding binding))
            throw new IllegalArgumentException("An RGN JNI steering choice is required");
        var peer = Objects.requireNonNull(binding.nativeChoice());
        peer.checkOpen();
        return peer;
    }
    public enum Kind { RECIPE, PROGRAM }
    public record RecipeLimits(long maximumKeyBytes, long maximumBytes, long conversionBytes,
                               long work, long maximumHandleBytes, long maximumInputBytes) {
        public RecipeLimits(long maximumKeyBytes, long maximumBytes, long conversionBytes,
                            long work, long maximumHandleBytes) {
            this(maximumKeyBytes, maximumBytes, conversionBytes, work, maximumHandleBytes,
                 Long.MAX_VALUE);
        }
        public RecipeLimits {
            nonnegative(maximumKeyBytes, maximumBytes, conversionBytes, work, maximumHandleBytes,
                        maximumInputBytes);
        }
    }
    public record
        ProgramLimits(long maximumConditions, long maximumNodes, long maximumDepth, long guardBytes,
                      long maximumChoices, long programBytes, long conversionBytes, long work,
                      long maximumHandleBytes, long maximumInputBytes) {
        public ProgramLimits(long maximumConditions, long maximumNodes, long maximumDepth,
                             long guardBytes, long maximumChoices, long programBytes,
                             long conversionBytes, long work, long maximumHandleBytes) {
            this(maximumConditions, maximumNodes, maximumDepth, guardBytes, maximumChoices,
                 programBytes, conversionBytes, work, maximumHandleBytes, Long.MAX_VALUE);
        }
        public ProgramLimits {
            nonnegative(maximumConditions, maximumNodes, maximumDepth, guardBytes, maximumChoices,
                        programBytes, conversionBytes, work, maximumHandleBytes, maximumInputBytes);
        }
    }
    public record Branch(SteeringGuard guard, NativeChoice recipe) {
        public Branch {
            Objects.requireNonNull(guard);
            Objects.requireNonNull(recipe);
        }
    }
    /** A missing phase measurement means not reported/not applicable, never a measured zero. */
    public record Memory(long residentBytes, long peakBytes, long quotaControlBytes) {}
    public record Statistics(long work, long conversionPeakBytes, long handleBytes, long keyBytes,
                             long inputBytes, Optional<Memory> recipe, Optional<Memory> guards,
                             Optional<Memory> program) {}
    public record Report(Status status, Issue issue, Statistics statistics) {}
    public record Build(Report report, Optional<NativeChoice> choice, Optional<Axes> recipeAxes) {}
    public record
        Node(SteeringGuard.Kind kind, long parent, long end, Optional<Condition> predicate) {}
    public record Snapshot(Kind kind, List<Axes> choices, List<Node> nodes, long conditions,
                           long maximumNodes, long maximumDepth) {
        public Snapshot {
            choices = List.copyOf(choices);
            nodes = List.copyOf(nodes);
        }
    }
    public record
        InspectionLimits(long maximumKeyBytes, long maximumNodes, long maximumChoices, long work) {
        public InspectionLimits {
            nonnegative(maximumKeyBytes, maximumNodes, maximumChoices, work);
        }
    }
    public record Read(Status status, Optional<Snapshot> snapshot, long work) {}
    public record Selection(Status status, Issue issue, OptionalLong branch, long work) {}
    private NativeChoice(long handle) { super(handle); }
    public static Build builtinRecipe(Axes axes, RecipeLimits limits) {
        return recipeValue(Objects.requireNonNull(axes), Objects.requireNonNull(limits), null);
    }
    /** Checks keys/roles against the supplied actual registry; retains no registry/callback. */
    public static Build recipe(Axes axes, RecipeLimits limits, NativeRegistry registry) {
        return recipeValue(Objects.requireNonNull(axes), Objects.requireNonNull(limits),
                           Objects.requireNonNull(registry));
    }
    public static Build program(List<Branch> branches, NativeChoice fallback,
                                ProgramLimits limits) {
        return programValue(Objects.requireNonNull(branches), Objects.requireNonNull(fallback),
                            Objects.requireNonNull(limits));
    }
    public Build share(long maximumHandleBytes) {
        nonnegative(maximumHandleBytes);
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    public Report report() {
        long handle = enter();
        try {
            return reportValue(handle);
        } finally {
            leave();
        }
    }
    public Read inspect(InspectionLimits limits) {
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return inspectValue(handle, limits);
        } finally {
            leave();
        }
    }
    /** Selects guards only: no velocity preference, observation acquisition or physical admission. */
    public Selection select(State observed, long work) {
        Objects.requireNonNull(observed);
        nonnegative(work);
        long handle = enter();
        try {
            return selectValue(handle, observed, work);
        } finally {
            leave();
        }
    }
    private static void nonnegative(long... values) {
        for (long value : values)
            if (value < 0)
                throw new IllegalArgumentException("Negative native steering-choice quota");
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build recipeValue(Axes axes, RecipeLimits limits,
                                            NativeRegistry registry);
    private static native Build programValue(List<Branch> branches, NativeChoice fallback,
                                             ProgramLimits limits);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native Report reportValue(long handle);
    private static native Read inspectValue(long handle, InspectionLimits limits);
    private static native Selection selectValue(long handle, State observed, long work);
    private static native void destroyValue(long handle);
}
