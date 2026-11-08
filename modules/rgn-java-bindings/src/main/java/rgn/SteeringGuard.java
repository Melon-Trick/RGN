// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import rgn.Steering.Condition;
import rgn.Steering.ExtendedComposition;

/** Immutable guard expressions evaluated by the native steering selector. */
public final class SteeringGuard {
    enum Kind { PREDICATE, ALL, ANY, NOT }

    final Kind kind;
    final Condition predicate;
    final SteeringGuard left, right;
    final long nodes, depth;

    private SteeringGuard(Kind kind, Condition predicate, SteeringGuard left, SteeringGuard right) {
        this.kind = kind;
        this.predicate = predicate;
        this.left = left;
        this.right = right;
        nodes = left == null ? 1 : Math.addExact(1, Math.addExact(left.nodes, right == null ? 0 : right.nodes));
        depth = left == null ? 1 : 1 + Math.max(left.depth, right == null ? 0 : right.depth);
    }

    public static SteeringGuard test(Condition condition) {
        return new SteeringGuard(Kind.PREDICATE, Objects.requireNonNull(condition), null, null);
    }

    public static SteeringGuard all(SteeringGuard left, SteeringGuard right) {
        return new SteeringGuard(Kind.ALL, null, Objects.requireNonNull(left), Objects.requireNonNull(right));
    }

    public static SteeringGuard any(SteeringGuard left, SteeringGuard right) {
        return new SteeringGuard(Kind.ANY, null, Objects.requireNonNull(left), Objects.requireNonNull(right));
    }

    public static SteeringGuard not(SteeringGuard operand) {
        return new SteeringGuard(Kind.NOT, null, Objects.requireNonNull(operand), null);
    }

    /** A root counts as one level. Reused expressions count once per occurrence. */
    public record Limits(long maximumConditions, long maximumNodes, long maximumDepth) {
        public Limits {
            if (maximumConditions < 0 || maximumNodes < 0 || maximumDepth < 0) {
                throw new IllegalArgumentException("Guard limits must be nonnegative");
            }
        }
    }

    record Branch(SteeringGuard guard, ExtendedComposition composition) {}

    public static final class Selection {
        final List<Branch> branches;
        final ExtendedComposition fallback;
        final Limits limits;
        final long nodes;

        private Selection(List<Branch> branches, ExtendedComposition fallback, Limits limits, long nodes) {
            this.branches = List.copyOf(branches);
            this.fallback = fallback;
            this.limits = limits;
            this.nodes = nodes;
        }
    }

    public static final class Builder {
        private final Limits limits;
        private final List<Branch> branches = new ArrayList<>();
        private long nodes;

        private Builder(Limits limits) {
            this.limits = Objects.requireNonNull(limits);
        }

        public Builder when(SteeringGuard guard, ExtendedComposition composition) {
            Objects.requireNonNull(guard);
            Objects.requireNonNull(composition);
            if (branches.size() >= limits.maximumConditions() || guard.depth > limits.maximumDepth()
                || guard.nodes > limits.maximumNodes() - nodes) {
                throw new IllegalArgumentException("Guard exceeds the declared branch, node or depth limit");
            }
            branches.add(new Branch(guard, composition));
            nodes += guard.nodes;
            return this;
        }

        public Selection otherwise(ExtendedComposition composition) {
            return new Selection(branches, Objects.requireNonNull(composition), limits, nodes);
        }
    }

    public static Builder selection(Limits limits) {
        return new Builder(limits);
    }
}
