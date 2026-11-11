// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.steering;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Objects;
import java.util.function.Function;
import java.util.ArrayList;
import java.util.ArrayDeque;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.internal.ffm.RgnAcquireSteeringData;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringExtendedComposition;
import rgn.internal.ffm.RgnSteeringDataSource;
import rgn.internal.ffm.RgnSteeringSelectionReport;
import rgn.internal.ffm.RgnSteeringProgramInfo;
import rgn.internal.ffm.RgnSteeringRecipeInfo;
import rgn.internal.ffm.RgnSteeringGuardNode;
import rgn.internal.ffm.RgnSteeringCondition;
import rgn.internal.transport.NativeStatus;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.SteeringProgram.Acquisition;
import rgn.motion.steering.SteeringProgram.Evaluation;
import rgn.motion.steering.SteeringProgram.ObservationSource;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringChoice;
import rgn.motion.steering.Steering.Condition;
import rgn.motion.steering.Steering.SupportCondition;
import rgn.support.Status;

/** Synchronous observation transport. No selection or native pointer escapes to user code. */
public final class SteeringProgramWire {
    private final SteeringWire wire;
    private final ObservationSource source;
    private Throwable failure;
    private MemorySegment descriptor;

    public SteeringProgramWire(SteeringWire wire, ObservationSource source) {
        this.wire = wire;
        this.source = source;
    }
    private static final class Scope implements Acquisition {
        private final Thread owner = Thread.currentThread();
        private final long branch, available;
        private SteeringRecipe.Axes recipe;
        private final SteeringWire wire;
        private final MemorySegment metadata;
        private SteeringWire.Failure metadataFailure;
        private long used;
        private boolean active = true, exhausted;
        private Scope(long branch, long available, MemorySegment metadata, SteeringWire wire) {
            this.branch = branch;
            this.available = available;
            this.metadata = metadata;
            this.wire = wire;
        }
        private void requireActive() {
            if (Thread.currentThread() != owner || !active)
                throw new IllegalStateException(
                    "Steering acquisition scope has ended or belongs to another thread");
        }
        @Override
        public long branch() {
            requireActive();
            return branch;
        }
        @Override
        public SteeringRecipe.Axes recipe() {
            requireActive();
            if (metadataFailure != null)
                throw metadataFailure;
            try {
                if (recipe == null)
                    recipe = readRecipe(metadata, wire::readKey);
                return recipe;
            } catch (SteeringWire.Failure refused) {
                metadataFailure = refused;
                throw refused;
            }
        }
        @Override
        public long remainingWork() {
            requireActive();
            return exhausted ? 0 : available - used;
        }
        @Override
        public boolean consume(long credits) {
            requireActive();
            if (credits < 0 || exhausted || credits > available - used) {
                exhausted = true;
                return false;
            }
            used += credits;
            return true;
        }
        // UINT64_MAX exceeds the incoming signed Java grant, even when the source
        // ignores consume(false). Native WorkBudget latches exhaustion itself.
        private long spent() {
            return exhausted ? -1L : used;
        }
    }

    public int acquire(MemorySegment user, long branch, MemorySegment metadata, long remaining,
                       MemorySegment spent, MemorySegment issue, MemorySegment output) {
        try {
            // Establish fixed output views before host work. No view allocation is
            // needed to record its debit in finally, including a host allocation failure.
            return acquireScoped(branch, remaining,
                                 metadata.reinterpret(RgnSteeringRecipeInfo.sizeof()),
                                 spent.reinterpret(ValueLayout.JAVA_LONG.byteSize()),
                                 issue.reinterpret(ValueLayout.JAVA_INT.byteSize()),
                                 output.reinterpret(RgnSteeringExtendedComposition.sizeof()));
        } catch (Throwable thrown) {
            // Includes failures establishing/finalizing the views, not only user code.
            // C initializes spent/issue/output before calling us. Never unwind an upcall.
            failure = thrown;
            return NativeStatus.encode(thrown instanceof OutOfMemoryError
                                           ? Status.ALLOCATION_FAILURE
                                           : Status.CALLBACK_FAILURE);
        }
    }

    private int acquireScoped(long branch, long remaining, MemorySegment metadata,
                              MemorySegment spent, MemorySegment issue, MemorySegment output) {
        Scope scope = null;
        try {
            scope = new Scope(branch, remaining, metadata, wire);
            var acquired = Objects.requireNonNull(source.acquire(scope),
                                                  "Missing steering observation result");
            if (scope.metadataFailure != null)
                throw scope.metadataFailure;
            issue.set(ValueLayout.JAVA_INT, 0, SteeringWire.issue(acquired.issue()));
            if (acquired.status() == Status.READY) {
                if (acquired.composition() == null) {
                    issue.set(ValueLayout.JAVA_INT, 0, SteeringWire.issue(Issue.INVALID_INPUT));
                    return NativeStatus.encode(Status.INVALID);
                }
                // O(selected payload) wire/time; inactive branches are never encoded.
                // Buffers belong to the outer wire arena, not to this callback scope.
                wire.writeExtendedComposition(output, acquired.composition());
            }
            return NativeStatus.encode(acquired.status());
        } catch (SteeringWire.Failure refused) {
            issue.set(ValueLayout.JAVA_INT, 0, SteeringWire.issue(refused.issue));
            return NativeStatus.encode(refused.status);
        } catch (Throwable thrown) {
            failure = thrown;
            if (scope != null && scope.metadataFailure != null) {
                issue.set(ValueLayout.JAVA_INT, 0, SteeringWire.issue(scope.metadataFailure.issue));
                return NativeStatus.encode(scope.metadataFailure.status);
            }
            issue.set(ValueLayout.JAVA_INT, 0, SteeringWire.issue(Issue.NONE));
            return NativeStatus.encode(thrown instanceof OutOfMemoryError
                                           ? Status.ALLOCATION_FAILURE
                                           : Status.CALLBACK_FAILURE);
        } finally {
            if (scope != null)
                scope.active = false;
            spent.set(ValueLayout.JAVA_LONG, 0, scope == null ? 0 : scope.spent());
        }
    }

    /** One call arena/wire; keep this instance and all output buffers until the downcall returns. */
    public static SteeringProgramWire open(Arena call, SteeringWire wire,
                                           ObservationSource source) {
        var codec = new SteeringProgramWire(wire, Objects.requireNonNull(source));
        codec.descriptor = RgnSteeringDataSource.allocate(wire);
        RgnSteeringDataSource.acquire(codec.descriptor,
                                      RgnAcquireSteeringData.allocate(codec::acquire, call));
        return codec;
    }
    public MemorySegment descriptor() {
        return descriptor;
    }
    public Optional<Throwable> callbackFailure() {
        return Optional.ofNullable(failure);
    }
    public static Evaluation compose(MemorySegment program, Input input, ObservationSource source,
                                     SpringSettings spring) {
        return compose(program, input, source, spring, MemorySegment.NULL);
    }
    public static Evaluation compose(MemorySegment program, Input input, ObservationSource source,
                                     SpringSettings spring, MemorySegment registry) {
        Objects.requireNonNull(source);
        return SteeringWire.withWire(
            input,
            (wire, request)
                -> {
                try (var callbacks = Arena.ofConfined()) {
                    var acquisition = open(callbacks, wire, source);
                    var output = RgnSteeringSelectionReport.allocate(wire);
                    var parameters =
                        spring == null ? MemorySegment.NULL : wire.springSettings(spring);
                    var status = NativeStatus.decode(
                        registry.address() == 0
                            ? RgnNative.rgnSteeringProgramComposeSource(
                                  program, request, acquisition.descriptor(), parameters, output)
                            : RgnNative.rgnSteeringRegistryComposeProgram(
                                  registry, program, request, acquisition.descriptor(), parameters,
                                  output));
                    return new Evaluation(
                        SteeringWire.readExtended(
                            status, RgnSteeringSelectionReport.selected(output), wire.used()),
                        RgnSteeringSelectionReport.hasBranch(output) == 0
                            ? OptionalLong.empty()
                            : OptionalLong.of(RgnSteeringSelectionReport.branch(output)),
                        acquisition.callbackFailure());
                }
            },
            refused
            -> new Evaluation(new ExtendedReport(refused, false, OptionalDouble.empty()),
                              OptionalLong.empty(), Optional.empty()),
            true);
    }
    public static Evaluation refusal(Status status, Issue issue, long wireBytes) {
        return new Evaluation(new ExtendedReport(SteeringWire.refusal(status, issue, wireBytes),
                                                 false, OptionalDouble.empty()),
                              OptionalLong.empty(), Optional.empty());
    }
    /** Shared report budget. Records reserve both byte units and copy credits before traversal. */
    public interface InspectionBudget {
        void records(long count, long width);
        String key(MemorySegment value);
    }
    public static SteeringRecipe.Axes readRecipe(MemorySegment input, InspectionBudget budget) {
        return readRecipe(input, budget::key);
    }
    private static SteeringRecipe.Axes readRecipe(MemorySegment input,
                                                  Function<MemorySegment, String> reader) {
        int normal = RgnSteeringRecipeInfo.normalVelocity(input);
        if (normal < 0 || normal > 1 || RgnSteeringRecipeInfo.reserved(input) != 0)
            throw new LinkageError("Invalid native recipe flags");
        return new SteeringRecipe.Axes(key(RgnSteeringRecipeInfo.radial(input), reader),
                                       key(RgnSteeringRecipeInfo.tangential(input), reader),
                                       key(RgnSteeringRecipeInfo.linear(input), reader),
                                       key(RgnSteeringRecipeInfo.normal(input), reader),
                                       key(RgnSteeringRecipeInfo.facing(input), reader),
                                       key(RgnSteeringRecipeInfo.drive(input), reader),
                                       normal != 0);
    }
    private static Optional<String> key(MemorySegment input,
                                        Function<MemorySegment, String> reader) {
        var value = reader.apply(input);
        return value.isEmpty() ? Optional.empty() : Optional.of(value);
    }
    private static void inspected(int code) {
        var status = NativeStatus.decode(code);
        if (status != Status.READY)
            throw new LinkageError("Native program inspection failed: " + status);
    }
    private static final class GuardFrame {
        final long index, end;
        final int kind;
        SteeringGuard first, second;
        GuardFrame(long index, long end, int kind) {
            this.index = index;
            this.end = end;
            this.kind = kind;
        }
        void accept(SteeringGuard child) {
            if (first == null)
                first = child;
            else if (second == null)
                second = child;
            else
                throw new LinkageError("Native guard has too many children");
        }
        SteeringGuard finish() {
            if (kind == RgnNative.rgnSteeringGuardNot() && first != null && second == null)
                return SteeringGuard.not(first);
            if (first != null && second != null) {
                if (kind == RgnNative.rgnSteeringGuardAll())
                    return SteeringGuard.all(first, second);
                if (kind == RgnNative.rgnSteeringGuardAny())
                    return SteeringGuard.any(first, second);
            }
            throw new LinkageError("Invalid native guard operator");
        }
    }
    /** Data inspection, never guard evaluation: O(N+C+K) time and snapshot for N
     * nodes/C choices/K key bytes, O(D) temporary frames. Budget before allocation;
     * VM/refcount/allocator/native retirement costs remain outside the wire units.
     */
    public static SteeringChoice.Program inspect(MemorySegment program, Arena call,
                                                 InspectionBudget budget) {
        budget.records(1, RgnSteeringProgramInfo.sizeof());
        var info = RgnSteeringProgramInfo.allocate(call);
        inspected(RgnNative.rgnSteeringProgramInspect(program, info));
        long count = RgnSteeringProgramInfo.choices(info), nodes =
                                                               RgnSteeringProgramInfo.nodes(info);
        if (count < 1 || count > Integer.MAX_VALUE || nodes < 0 || nodes > Integer.MAX_VALUE ||
            RgnSteeringProgramInfo.conditions(info) != count - 1)
            throw new LinkageError("Invalid native program cardinality");
        budget.records(count, RgnSteeringRecipeInfo.sizeof());
        budget.records(nodes, RgnSteeringGuardNode.sizeof());
        var roots = new ArrayList<SteeringGuard>();
        var pending = new ArrayDeque<GuardFrame>();
        var node = RgnSteeringGuardNode.allocate(call);
        for (long index = 0; index < nodes; ++index) {
            inspected(RgnNative.rgnSteeringProgramGuard(program, index, node));
            long end = RgnSteeringGuardNode.end(node);
            long parent = RgnSteeringGuardNode.parent(node);
            if (end <= index || end > nodes ||
                parent != (pending.isEmpty() ? index : pending.peek().index) ||
                (!pending.isEmpty() && end > pending.peek().end))
                throw new LinkageError("Invalid native guard boundaries");
            int kind = RgnSteeringGuardNode.kind(node);
            if (kind != RgnNative.rgnSteeringGuardPredicate()) {
                if (end == index + 1 || (kind != RgnNative.rgnSteeringGuardAll() &&
                                         kind != RgnNative.rgnSteeringGuardAny() &&
                                         kind != RgnNative.rgnSteeringGuardNot()))
                    throw new LinkageError("Invalid native guard kind");
                pending.push(new GuardFrame(index, end, kind));
                continue;
            }
            if (end != index + 1)
                throw new LinkageError("Invalid native guard leaf");
            var fields = RgnSteeringGuardNode.predicate(node);
            int support = RgnSteeringCondition.support(fields);
            var condition =
                support == RgnNative.rgnSteeringSupportAny()       ? SupportCondition.ANY
                : support == RgnNative.rgnSteeringSupportPresent() ? SupportCondition.PRESENT
                : support == RgnNative.rgnSteeringSupportAbsent()  ? SupportCondition.ABSENT
                                                                   : null;
            int maximum = RgnSteeringCondition.hasMaximumSpeed(fields);
            if (condition == null || maximum < 0 || maximum > 1)
                throw new LinkageError("Invalid native guard predicate");
            var current = SteeringGuard.test(new Condition(
                condition, maximum == 0
                               ? OptionalDouble.empty()
                               : OptionalDouble.of(RgnSteeringCondition.maximumSpeed(fields))));
            for (;;) {
                if (pending.isEmpty()) {
                    roots.add(current);
                    break;
                }
                var frame = pending.peek();
                frame.accept(current);
                if (index + 1 < frame.end)
                    break;
                if (index + 1 != frame.end)
                    throw new LinkageError("Incomplete native guard");
                pending.pop();
                current = frame.finish();
            }
        }
        if (!pending.isEmpty() || roots.size() != count - 1)
            throw new LinkageError("Invalid native guard forest");
        var recipes = RgnSteeringRecipeInfo.allocate(call);
        var branches = new ArrayList<SteeringProgram.Branch>(roots.size());
        SteeringRecipe.Axes fallback = null;
        for (int index = 0; index < count; ++index) {
            inspected(RgnNative.rgnSteeringProgramChoice(program, index, recipes));
            var axes = readRecipe(recipes, budget);
            if ((long)index + 1 == count)
                fallback = axes;
            else
                branches.add(new SteeringProgram.Branch(roots.get(index), axes));
        }
        return new SteeringChoice.Program(new SteeringProgram.Snapshot(branches, fallback, nodes));
    }
}
