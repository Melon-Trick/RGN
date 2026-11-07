// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.GroundHost.Validation;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundSequenceRequest.SampledMove;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnDeclaredPhase;
import rgn.internal.ffm.RgnGroundHost;
import rgn.internal.ffm.RgnGroundSample;
import rgn.internal.ffm.RgnMove;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnPlanReport;
import rgn.internal.ffm.RgnSampledMove;
import rgn.internal.ffm.RgnSampledStep;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnTriangle;
import rgn.internal.ffm.RgnValidatePhase;
import rgn.internal.ffm.RgnVec3;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Host-owned Ground planning. Calls must run on the plan's creating thread. */
public final class GroundPlanner {
    private static Path library;

    private GroundPlanner() {}

    /** Load the platform library from an explicit location. Enable native access at launch. */
    public static GroundPlanner load(Path path) throws IOException {
        loadLibrary(path);
        return new GroundPlanner();
    }

    static synchronized void loadLibrary(Path path) throws IOException {
        var resolved = path.toRealPath();
        if (library == null) {
            System.load(resolved.toString());
            library = resolved;
        } else if (!library.equals(resolved)) {
            throw new IllegalStateException("Another RGN native library is already loaded");
        }
        if (RgnNative.rgnAbiVersion() != 1) {
            throw new LinkageError("Unsupported RGN native ABI");
        }
    }

    public enum Status {
        READY(RgnNative.rgnReady()),
        PLANNING(RgnNative.rgnPlanning()),
        NO_PATH(RgnNative.rgnNoPath()),
        INVALID(RgnNative.rgnInvalid()),
        UNSUPPORTED(RgnNative.rgnUnsupported()),
        WORK_LIMIT(RgnNative.rgnWorkLimit()),
        MEMORY_LIMIT(RgnNative.rgnMemoryLimit()),
        STALE(RgnNative.rgnStale()),
        CALLBACK_FAILURE(RgnNative.rgnCallbackFailure()),
        ALLOCATION_FAILURE(RgnNative.rgnAllocationFailure()),
        NATIVE_FAILURE(RgnNative.rgnNativeFailure()),
        WRONG_THREAD(RgnNative.rgnWrongThread()),
        REENTRANT(RgnNative.rgnReentrant()),
        REFUSED(RgnNative.rgnRefused()),
        ABSENT(RgnNative.rgnAbsent()),
        COLLISION(RgnNative.rgnCollision()),
        MISSING_DATA(RgnNative.rgnMissingData()),
        NUMERIC_RANGE(RgnNative.rgnNumericRange()),
        AUTHORITY_UNRESOLVED(RgnNative.rgnAuthorityUnresolved());

        private static final Status[] WIRE = new Status[values().length];
        final int wire;

        Status(int wire) {
            this.wire = wire;
        }

        static {
            for (var status : values()) {
                WIRE[status.wire] = status;
            }
        }

        static Status fromWire(int code) {
            if (code < 0 || code >= WIRE.length || WIRE[code] == null) {
                throw new LinkageError("Unknown RGN native status " + code);
            }
            return WIRE[code];
        }
    }

    public record Report(Status status, long work, long phases, double cost, double duration) {}
    public record Phase(State initial, State terminal, Revision model, double duration,
                        double cost, Contact contact) {}

    public static final class PlanningException extends IllegalStateException {
        private final Report report;

        private PlanningException(Report report, Throwable cause) {
            super("RGN planning: " + report.status(), cause);
            this.report = report;
        }

        public Report report() {
            return report;
        }
    }

    public Plan open(GroundRequest request, GroundHost host) {
        var triangles = request.mesh().triangles();
        var moves = request.moves();
        int triangleCount = triangles.size();
        int moveCount = moves.size();
        long wireBytes = RgnTriangle.sizeof() * triangleCount + RgnMove.sizeof() * moveCount;
        if (wireBytes > request.limits().inputBytes() || moveCount > request.limits().movementChoices()) {
            throw new PlanningException(new Report(Status.MEMORY_LIMIT, 0, 0, 0, 0), null);
        }
        return openNative(host, (call, callbacks, result, report) -> {
            var input = GroundWire.input(call, request);
            var triangleData = RgnTriangle.allocateArray(triangleCount, call);
            int index = 0;
            for (var triangle : triangles) {
                GroundWire.write(RgnTriangle.asSlice(triangleData, index++), triangle);
            }
            requireSize(index, triangleCount);
            return RgnNative.rgnGroundPlan(input, triangleData, triangleCount, moveData(call, moves, moveCount),
                moveCount, callbacks, result, report);
        });
    }

    /** Prepare a host-described sequence without running route search or sampling a mesh. */
    public Plan prepare(GroundSequenceRequest request, GroundHost host) {
        var moves = request.moves();
        var sampled = request.sampledMoves();
        var phases = request.phases();
        int moveCount = moves.size();
        int sampledCount = sampled.size();
        int phaseCount = phases.size();
        var limits = request.limits();
        long wireBytes = RgnMove.sizeof() * moveCount + RgnDeclaredPhase.sizeof() * phaseCount
            + RgnSampledMove.sizeof() * sampledCount;
        if (wireBytes > limits.inputBytes() || (long) moveCount + sampledCount > limits.movementChoices()
            || phaseCount > limits.sequencePhases()) {
            throw inputLimit();
        }
        long stepCount = sampledStepCount(sampled, limits.inputBytes() - wireBytes);
        return openNative(host, (call, callbacks, result, report) -> {
            var input = GroundWire.input(call, request);
            var phaseData = RgnDeclaredPhase.allocateArray(phaseCount, call);
            int index = 0;
            for (var phase : phases) {
                GroundWire.write(RgnDeclaredPhase.asSlice(phaseData, index++), phase);
            }
            requireSize(index, phaseCount);
            var encodedMoves = moveData(call, moves, moveCount);
            if (sampledCount == 0) {
                return RgnNative.rgnPrepareGroundSequence(input, encodedMoves, moveCount,
                    phaseData, phaseCount, callbacks, result, report);
            }
            var sampledData = RgnSampledMove.allocateArray(sampledCount, call);
            var stepData = RgnSampledStep.allocateArray(stepCount, call);
            writeSampled(sampled, sampledData, sampledCount, stepData, stepCount);
            return RgnNative.rgnPrepareGroundSequenceWithSamples(input, encodedMoves, moveCount,
                sampledData, sampledCount, stepData, stepCount, phaseData, phaseCount, callbacks, result, report);
        });
    }

    static PlanningException inputLimit() {
        return new PlanningException(new Report(Status.MEMORY_LIMIT, 0, 0, 0, 0), null);
    }

    private static long sampledStepCount(List<SampledMove> sampled, long availableBytes) {
        long count = 0;
        for (var move : sampled) {
            int steps = move.steps().size();
            if (move.maximumBytes() > availableBytes) {
                throw inputLimit();
            }
            availableBytes -= move.maximumBytes();
            if (steps > availableBytes / RgnSampledStep.sizeof()) {
                throw inputLimit();
            }
            availableBytes -= steps * RgnSampledStep.sizeof();
            count += steps;
        }
        return count;
    }

    // S ticks and M models are copied in O(S+M) into two arena-owned buffers.
    // O(1) local state. Native ownership starts with its separately bounded copy.
    private static void writeSampled(List<SampledMove> sampled, MemorySegment models, int modelCount,
                                     MemorySegment steps, long stepCount) {
        long offset = 0;
        int index = 0;
        for (var move : sampled) {
            long first = offset;
            int count = move.steps().size();
            for (var step : move.steps()) {
                GroundWire.write(RgnSampledStep.asSlice(steps, offset++), step);
            }
            requireSize(offset - first, count);
            GroundWire.write(RgnSampledMove.asSlice(models, index++), move, first, count);
        }
        requireSize(index, modelCount);
        requireSize(offset, stepCount);
    }

    private static MemorySegment moveData(Arena call, List<Move> moves, int count) {
        var output = RgnMove.allocateArray(count, call);
        int index = 0;
        for (var move : moves) {
            GroundWire.write(RgnMove.asSlice(output, index++), move);
        }
        requireSize(index, count);
        return output;
    }

    @FunctionalInterface
    private interface OpenGround {
        int open(Arena call, MemorySegment callbacks, MemorySegment handle, MemorySegment report);
    }

    @FunctionalInterface
    interface OpenNative {
        int open(Arena call, Arena lifetime, HostCallbacks callbacks, MemorySegment handle,
                 MemorySegment report);
    }

    @FunctionalInterface
    interface PhaseValidator {
        Validation validate(long body, Phase phase, Bounds bounds, long availableWork);
    }

    private Plan openNative(GroundHost host, OpenGround prepare) {
        Objects.requireNonNull(host);
        return openNative(host::validate, (call, lifetime, callback, handle, report) -> {
            var callbacks = RgnGroundHost.allocate(call);
            RgnGroundHost.sample(callbacks, RgnGroundSample.allocate(
                (user, polygon, point, output, available, work) ->
                    callback.sample(host, polygon, point, output, available, work), lifetime));
            RgnGroundHost.validate(callbacks, callback.validator(lifetime));
            return prepare.open(call, callbacks, handle, report);
        });
    }

    static Plan openNative(PhaseValidator validate, OpenNative prepare) {
        var callback = new HostCallbacks(validate);
        var lifetime = Arena.ofConfined();
        var handle = MemorySegment.NULL;
        boolean transferred = false;
        try (var call = Arena.ofConfined()) {
            var result = lifetime.allocate(ADDRESS);
            var reportBuffer = RgnPlanReport.allocate(lifetime);
            int status = prepare.open(call, lifetime, callback, result, reportBuffer);
            handle = result.get(ADDRESS, 0);
            var code = Status.fromWire(status);
            var report = readReport(code, reportBuffer);
            if (code != Status.READY && code != Status.PLANNING) {
                throw new PlanningException(report, callback.failure);
            }
            if (handle.equals(MemorySegment.NULL)) {
                throw new LinkageError("RGN returned no plan handle");
            }
            var plan = new Plan(handle, lifetime, callback, reportBuffer, report);
            transferred = true;
            return plan;
        } finally {
            if (!transferred) {
                if (!handle.equals(MemorySegment.NULL)) {
                    RgnNative.rgnPlanDestroy(handle);
                }
                lifetime.close();
            }
        }
    }

    private static void requireSize(long actual, long expected) {
        if (actual != expected) {
            throw new IllegalArgumentException("Ground input lists changed during open");
        }
    }

    public static final class Plan implements AutoCloseable {
        private final MemorySegment handle;
        private final Arena lifetime;
        private final HostCallbacks callbacks;
        private final MemorySegment reportBuffer;
        private final MemorySegment phaseBuffer;
        private final Thread owner = Thread.currentThread();
        private Report report;
        private Arena executionArena;
        private boolean busy;

        private Plan(MemorySegment handle, Arena lifetime, HostCallbacks callbacks,
                     MemorySegment reportBuffer, Report report) {
            this.handle = handle;
            this.lifetime = lifetime;
            this.callbacks = callbacks;
            this.reportBuffer = reportBuffer;
            phaseBuffer = RgnPhase.allocate(lifetime);
            this.report = report;
        }

        public Report report() {
            requireOpen();
            return report;
        }

        public Report advance(long maximumExpansions) {
            requireOpen();
            if (executionArena != null) {
                throw new IllegalStateException("RGN plan has transferred to execution");
            }
            if (maximumExpansions < 0) {
                throw new IllegalArgumentException("Negative expansion limit");
            }
            enterNative();
            try {
                var code = Status.fromWire(RgnNative.rgnPlanAdvance(handle, maximumExpansions,
                    reportBuffer));
                report = readReport(code, reportBuffer);
                if (callbacks.failure != null) {
                    throw new PlanningException(report, callbacks.failure);
                }
                return report;
            } finally {
                leaveNative();
            }
        }

        /** Transfer this prepared plan to its single execution authority. */
        public GroundExecution admit(Revision execution) {
            requireOpen();
            Objects.requireNonNull(execution);
            if (report.status() != Status.READY || executionArena != null) {
                throw new IllegalStateException("A prepared, untransferred RGN plan is required");
            }
            enterNative();
            Arena buffers = null;
            try {
                buffers = Arena.ofConfined();
                var result = new GroundExecution(this, handle, buffers);
                result.admit(execution);
                executionArena = buffers;
                return result;
            } finally {
                if (buffers != null && executionArena == null) {
                    buffers.close();
                }
                leaveNative();
            }
        }

        public Optional<Phase> phase(long index) {
            requireOpen();
            if (index < 0) {
                throw new IndexOutOfBoundsException(index);
            }
            var code = Status.fromWire(RgnNative.rgnPlanPhase(handle, index, phaseBuffer));
            return switch (code) {
                case READY -> Optional.of(GroundWire.phase(phaseBuffer));
                case ABSENT -> Optional.empty();
                default -> throw new PlanningException(new Report(code, 0, 0, 0, 0), null);
            };
        }

        @Override
        public void close() {
            requireOwner();
            if (!lifetime.scope().isAlive()) {
                return;
            }
            requireOpen();
            var code = Status.fromWire(RgnNative.rgnPlanDestroy(handle));
            if (code != Status.READY) {
                throw new PlanningException(new Report(code, 0, 0, 0, 0), null);
            }
            if (executionArena != null) {
                executionArena.close();
            }
            lifetime.close();
        }

        private void requireOwner() {
            if (Thread.currentThread() != owner) {
                throw new WrongThreadException("RGN plan belongs to another thread");
            }
        }

        void requireOpen() {
            requireOwner();
            if (!lifetime.scope().isAlive() || busy) {
                throw new IllegalStateException("RGN plan is closed or inside a callback");
            }
        }

        void enterNative() {
            requireOpen();
            callbacks.failure = null;
            busy = true;
        }

        void leaveNative() {
            busy = false;
        }

        Throwable callbackFailure() {
            return callbacks.failure;
        }
    }

    private static Report readReport(Status code, MemorySegment buffer) {
        if (RgnPlanReport.status(buffer) != code.wire) {
            return new Report(code, 0, 0, 0, 0);
        }
        return GroundWire.report(buffer);
    }

    static final class HostCallbacks {
        private final PhaseValidator validator;
        private Throwable failure;

        private HostCallbacks(PhaseValidator validator) {
            this.validator = validator;
        }

        MemorySegment validator(Arena lifetime) {
            return RgnValidatePhase.allocate(this::validate, lifetime);
        }

        int failed(Throwable error) {
            failure = error;
            return Status.CALLBACK_FAILURE.wire;
        }

        private int sample(GroundHost host, int polygon, MemorySegment point,
                           MemorySegment output, long available, MemorySegment work) {
            try {
                var result = host.sample(polygon, GroundWire.point(point.reinterpret(RgnVec3.sizeof())),
                    available);
                if (result.status() == Status.READY) {
                    GroundWire.write(output.reinterpret(RgnState.sizeof()), result.state());
                }
                return outcome(result.status(), result.work(), available, work);
            } catch (Throwable error) {
                return failed(error);
            }
        }

        private int validate(MemorySegment user, long body, MemorySegment phase,
                             MemorySegment bounds, long available, MemorySegment work) {
            try {
                var result = validator.validate(body, GroundWire.phase(phase.reinterpret(RgnPhase.sizeof())),
                    GroundWire.bounds(bounds.reinterpret(RgnBounds.sizeof())), available);
                return outcome(result.status(), result.work(), available, work);
            } catch (Throwable error) {
                return failed(error);
            }
        }

        static int outcome(Status status, long used, long available, MemorySegment work) {
            if (used < 0 || used > available) {
                return Status.WORK_LIMIT.wire;
            }
            work.reinterpret(JAVA_LONG.byteSize()).set(JAVA_LONG, 0, used);
            return status.wire;
        }
    }
}
