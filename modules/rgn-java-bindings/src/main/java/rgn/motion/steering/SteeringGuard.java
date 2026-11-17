// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import rgn.geometry.Vec3;
import rgn.motion.steering.Steering.Condition;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;

/** Immutable guard expressions evaluated by the native steering selector. */
public final class SteeringGuard {
    public enum Kind { PREDICATE, ALL, ANY, NOT }

    /** Position at the evaluation instant, in the same versioned frame as the agent. */
    public record Target(Vec3 position, Epoch epoch) {
        public Target {
            Objects.requireNonNull(position);
            Objects.requireNonNull(epoch);
        }
    }

    private final Kind kind;
    private final Condition predicate;
    private final SteeringGuard left, right;
    private final long nodes, depth;

    private SteeringGuard(Kind kind, Condition predicate, SteeringGuard left, SteeringGuard right) {
        this.kind = kind;
        this.predicate = predicate;
        this.left = left;
        this.right = right;
        nodes = left == null
            ? 1
            : Math.addExact(1, Math.addExact(left.nodes, right == null ? 0 : right.nodes));
        depth = left == null ? 1 : 1 + Math.max(left.depth, right == null ? 0 : right.depth);
    }

    /** Structural inspection only; operators are not evaluated in Java. */
    public Kind kind() {
        return kind;
    }
    /** Non-null only for PREDICATE. */
    public Condition predicate() {
        return predicate;
    }
    /** Null for a predicate. */
    public SteeringGuard left() {
        return left;
    }
    /** Non-null only for binary operators. */
    public SteeringGuard right() {
        return right;
    }
    public long nodes() {
        return nodes;
    }
    public long depth() {
        return depth;
    }

    public static SteeringGuard test(Condition condition) {
        return new SteeringGuard(Kind.PREDICATE, Objects.requireNonNull(condition), null, null);
    }

    public static SteeringGuard all(SteeringGuard left, SteeringGuard right) {
        return new SteeringGuard(
            Kind.ALL, null, Objects.requireNonNull(left), Objects.requireNonNull(right));
    }

    public static SteeringGuard any(SteeringGuard left, SteeringGuard right) {
        return new SteeringGuard(
            Kind.ANY, null, Objects.requireNonNull(left), Objects.requireNonNull(right));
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

    public record Branch(SteeringGuard guard, ExtendedComposition composition) {}

    public static final class Selection {
        private final List<Branch> branches;
        private final ExtendedComposition fallback;
        private final Limits limits;
        private final long nodes;
        private final Target guardTarget;

        private Selection(
            List<Branch> branches, ExtendedComposition fallback, Limits limits, long nodes,
            Target guardTarget) {
            this.branches = List.copyOf(branches);
            this.fallback = fallback;
            this.limits = limits;
            this.nodes = nodes;
            this.guardTarget = guardTarget;
        }
        public List<Branch> branches() {
            return branches;
        }
        public ExtendedComposition fallback() {
            return fallback;
        }
        public Limits limits() {
            return limits;
        }
        public long nodes() {
            return nodes;
        }
        public Target guardTarget() {
            return guardTarget;
        }
        public Selection withGuardTarget(Target target) {
            return new Selection(branches, fallback, limits, nodes, Objects.requireNonNull(target));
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
                throw new IllegalArgumentException(
                    "Guard exceeds the declared branch, node or depth limit");
            }
            branches.add(new Branch(guard, composition));
            nodes += guard.nodes;
            return this;
        }

        public Selection otherwise(ExtendedComposition composition) {
            return new Selection(branches, Objects.requireNonNull(composition), limits, nodes, null);
        }
    }

    public static Builder selection(Limits limits) {
        return new Builder(limits);
    }
}
