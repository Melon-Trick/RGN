// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.Function;
import java.util.function.Predicate;
import rgn.GroundHost.AnchorValidator;
import rgn.GroundHost.Validator;
import rgn.GroundProfileHandle.NamedMove;
import rgn.GroundProfileHandle.SetupLimits;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.Limits;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Settings;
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
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSampledMove;
import rgn.internal.ffm.RgnSampledEdge;
import rgn.internal.ffm.RgnSampledNode;
import rgn.internal.ffm.RgnSampledStep;
import rgn.internal.ffm.RgnSmoothingReport;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnValidateGroundAnchor;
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
        if (RgnNative.rgnAbiVersion() != RgnNative.rgnAbiCurrent()) {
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
        AUTHORITY_UNRESOLVED(RgnNative.rgnAuthorityUnresolved()),
        CANCELLED(RgnNative.rgnCancelled());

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
        private final Optional<MovementRequest.Report> movementRequestReport;
        private final Optional<NavigationSections.Report> sectionRequestReport;

        PlanningException(Report report, Throwable cause) {
            this(report, cause, null);
        }

        PlanningException(Report report, Throwable cause,
                          MovementRequest.Report movementRequestReport) {
            this(report, cause, movementRequestReport, null);
        }

        PlanningException(Report report, Throwable cause,
                          MovementRequest.Report movementRequestReport,
                          NavigationSections.Report sectionRequestReport) {
            super("RGN planning: " + report.status(), cause);
            this.sectionRequestReport = Optional.ofNullable(sectionRequestReport);
            this.movementRequestReport = Optional.ofNullable(movementRequestReport);
            this.report = report;
        }

        public Optional<NavigationSections.Report> sectionRequestReport() {
            return sectionRequestReport;
        }

        public Optional<MovementRequest.Report> movementRequestReport() {
            return movementRequestReport;
        }

        public Report report() {
            return report;
        }
    }

    public Plan open(GroundRequest request, GroundHost host) {
        return openGround(request, host, null, null, null);
    }

    /** Resolve a named catalogue and explicit selection once for multiple Ground attempts. */
    public GroundProfileHandle resolveProfile(Revision profile, Revision catalogueRevision, List<NamedMove> catalogue,
                                              List<String> selection, Settings settings, Limits limits,
                                              SetupLimits setup, NavigationOptions options) {
        return GroundProfileHandle.resolve(profile, catalogueRevision, List.copyOf(catalogue),
            List.copyOf(selection), settings, limits, setup, Objects.requireNonNull(options));
    }

    /** Verify distinct requested anchors before building the source, including a zero-phase plan. */
    public Plan open(GroundRequest request, GroundHost host, AnchorValidator anchors) {
        return openGround(request, host, Objects.requireNonNull(anchors), null, null);
    }

    public Plan openWithSmoothing(GroundRequest request, GroundHost host, PlanSmoothing.Settings smoothing) {
        return openGround(request, host, null, new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public Plan openWithSmoothing(GroundRequest request, GroundHost host, AnchorValidator anchors,
                                  PlanSmoothing.Settings smoothing) {
        return openGround(request, host, Objects.requireNonNull(anchors),
            new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public Plan openWithOptions(GroundRequest request, GroundHost host, NavigationOptions options) {
        return openGround(request, host, null, Objects.requireNonNull(options), null);
    }

    public Plan openWithOptions(GroundRequest request, GroundHost host, AnchorValidator anchors,
                                NavigationOptions options) {
        return openGround(request, host, Objects.requireNonNull(anchors), Objects.requireNonNull(options), null);
    }

    public Plan openWithOrientedFollowing(GroundRequest request, GroundHost host,
                                          OrientedFollowing.Options options) {
        return openGround(request, host, null, null, Objects.requireNonNull(options));
    }

    public Plan openWithOrientedFollowing(GroundRequest request, GroundHost host, AnchorValidator anchors,
                                          OrientedFollowing.Options options) {
        return openGround(request, host, Objects.requireNonNull(anchors), null, Objects.requireNonNull(options));
    }

    private Plan openGround(GroundRequest request, GroundHost host, AnchorValidator anchors,
                            NavigationOptions options, OrientedFollowing.Options oriented) {
        Objects.requireNonNull(host);
        var geometry = GroundWire.geometry(request);
        return openNative(false, (call, lifetime, callback, result, report) -> {
            var callbacks = callback.groundHost(call, host, lifetime);
            var input = GroundWire.input(call, request);
            var triangles = geometry.triangles(call);
            var moves = geometry.moves(call);
            if (oriented != null) {
                if (oriented.avoidance() != null) {
                    return RgnNative.rgnGroundPlanWithAvoidingFollowing(input, triangles, geometry.triangleCount(), moves,
                        geometry.moveCount(), callbacks, anchors == null ? MemorySegment.NULL : callback.anchor(anchors, call),
                        OrientedFollowing.write(call, lifetime, callback, oriented), result, report);
                }
                return RgnNative.rgnGroundPlanWithOrientedFollowing(input, triangles, geometry.triangleCount(), moves,
                    geometry.moveCount(), callbacks, anchors == null ? MemorySegment.NULL : callback.anchor(anchors, call),
                    OrientedFollowing.write(call, lifetime, callback, oriented), result, report);
            }
            if (options != null) {
                return RgnNative.rgnGroundPlanWithOptions(input, triangles, geometry.triangleCount(), moves,
                    geometry.moveCount(), callbacks, anchors == null ? MemorySegment.NULL : callback.anchor(anchors, call),
                    NavigationOptions.write(call, options), result, report);
            }
            if (anchors != null) {
                return RgnNative.rgnGroundPlanChecked(input, triangles, geometry.triangleCount(), moves,
                    geometry.moveCount(), callbacks, callback.anchor(anchors, call), result, report);
            }
            return RgnNative.rgnGroundPlan(input, triangles, geometry.triangleCount(), moves,
                geometry.moveCount(), callbacks, result, report);
        });
    }

    /** Open a revisable Ground source with separate snapshot and current-world callbacks. */
    public GroundSession openSession(GroundSession.Input input, GroundHost snapshot, Validator live) {
        return openSession(input, NavigationSession.Strategy.LPA_STAR, snapshot, live);
    }

    public GroundSession openSession(GroundSession.Input input, NavigationSession.Strategy strategy,
                                     GroundHost snapshot, Validator live) {
        return GroundSession.open(input, strategy, snapshot, live, null, null);
    }

    public GroundSession openSessionWithSmoothing(GroundSession.Input input, NavigationSession.Strategy strategy,
                                                   GroundHost snapshot, Validator live, PlanSmoothing.Settings smoothing) {
        return GroundSession.open(input, strategy, snapshot, live,
            new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public GroundSession openSessionWithOptions(GroundSession.Input input, NavigationSession.Strategy strategy,
                                                 GroundHost snapshot, Validator live, NavigationOptions options) {
        return GroundSession.open(input, strategy, snapshot, live, Objects.requireNonNull(options), null);
    }

    public GroundSession openSessionWithOrientedFollowing(GroundSession.Input input, NavigationSession.Strategy strategy,
                                                           GroundHost snapshot, Validator live,
                                                           OrientedFollowing.Options options) {
        return GroundSession.open(input, strategy, snapshot, live, null, Objects.requireNonNull(options));
    }

    /** Search host-declared sampled actions without constructing or sampling a mesh. */
    public Plan open(SampledSearchRequest request, Validator validator) {
        Objects.requireNonNull(validator);
        var nodes = request.nodes();
        var moves = request.moves();
        int nodeCount = nodes.size();
        int moveCount = moves.size();
        if (request.start() < 0 || request.start() >= nodeCount || request.goal() < 0 || request.goal() >= nodeCount) {
            throw new PlanningException(new Report(Status.INVALID, 0, 0, 0, 0), null);
        }
        var limits = request.limits().sequence();
        long wireBytes = RgnSampledNode.sizeof() * nodeCount + RgnSampledMove.sizeof() * moveCount;
        if (wireBytes > limits.inputBytes() || nodeCount > request.limits().sourceStates()
            || moveCount > limits.movementChoices()) {
            throw inputLimit();
        }
        long remaining = limits.inputBytes() - wireBytes;
        long edgeCount = 0;
        for (var node : nodes) {
            long count = node.edges().size();
            if (count > remaining / RgnSampledEdge.sizeof()) {
                throw inputLimit();
            }
            remaining -= count * RgnSampledEdge.sizeof();
            edgeCount += count;
        }
        long stepCount = sampledStepCount(moves, remaining);
        long totalEdges = edgeCount;
        return openNative(false, (call, lifetime, callback, result, report) -> {
            var input = GroundWire.input(call, request);
            var callbacks = callback.groundHost(call, validator, lifetime);
            var nodeData = RgnSampledNode.allocateArray(nodeCount, call);
            var edgeData = RgnSampledEdge.allocateArray(totalEdges, call);
            var moveData = RgnSampledMove.allocateArray(moveCount, call);
            var stepData = RgnSampledStep.allocateArray(stepCount, call);
            writeSampledGraph(nodes, nodeData, nodeCount, edgeData, totalEdges);
            writeSampled(moves, moveData, moveCount, stepData, stepCount);
            return RgnNative.rgnOpenSampledSearch(input, nodeData, nodeCount, request.start(), request.goal(),
                edgeData, totalEdges, moveData, moveCount, stepData, stepCount, callbacks, result, report);
        });
    }

    // O(V+E) to write the contiguous node ranges and edges, with O(1) scratch.
    private static void writeSampledGraph(List<SampledSearchRequest.Node> nodes, MemorySegment nodeData,
                                          int nodeCount, MemorySegment edgeData, long edgeCount) {
        int index = 0;
        long offset = 0;
        for (var node : nodes) {
            var encoded = RgnSampledNode.asSlice(nodeData, index++);
            GroundWire.write(RgnSampledNode.state(encoded), node.state());
            long first = offset;
            for (var edge : node.edges()) {
                var encodedEdge = RgnSampledEdge.asSlice(edgeData, offset++);
                RgnSampledEdge.target(encodedEdge, edge.target());
                RgnSampledEdge.moveIndex(encodedEdge, edge.moveIndex());
            }
            RgnSampledNode.firstEdge(encoded, first);
            RgnSampledNode.edgeCount(encoded, offset - first);
        }
        GroundWire.requireSize(index, nodeCount);
        GroundWire.requireSize(offset, edgeCount);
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
            GroundWire.requireSize(index, phaseCount);
            var encodedMoves = GroundWire.moves(call, moves, moveCount);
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
            GroundWire.requireSize(offset - first, count);
            GroundWire.write(RgnSampledMove.asSlice(models, index++), move, first, count);
        }
        GroundWire.requireSize(index, modelCount);
        GroundWire.requireSize(offset, stepCount);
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

    private Plan openNative(GroundHost host, OpenGround prepare) {
        Objects.requireNonNull(host);
        return openNative(false, (call, lifetime, callback, handle, report) -> {
            return prepare.open(call, callback.groundHost(call, host, lifetime), handle, report);
        });
    }

    static Plan openNative(boolean retainNoPath, OpenNative prepare) {
        return openNative(retainNoPath, new HostCallbacks(), prepare);
    }

    static Plan openNative(boolean retainNoPath, HostCallbacks callback, OpenNative prepare) {
        callback.failure = null;
        var lifetime = Arena.ofConfined();
        var handle = MemorySegment.NULL;
        boolean transferred = false;
        try (var call = Arena.ofConfined()) {
            var result = lifetime.allocate(ADDRESS);
            var reportBuffer = RgnPlanReport.allocate(lifetime);
            int status;
            try {
                status = prepare.open(call, lifetime, callback, result, reportBuffer);
            } finally {
                handle = result.get(ADDRESS, 0);
            }
            var code = Status.fromWire(status);
            var report = readReport(code, reportBuffer);
            if (code != Status.READY && code != Status.PLANNING
                && !(retainNoPath && code == Status.NO_PATH && !handle.equals(MemorySegment.NULL))) {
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

        /** Cancel preparation before admission, leaving this handle open for inspection. */
        public Report cancel() {
            requireOpen();
            if (executionArena != null) {
                throw new IllegalStateException("RGN plan has transferred to execution");
            }
            enterNative();
            try {
                var status = Status.fromWire(RgnNative.rgnPlanCancel(handle, reportBuffer));
                if (status != Status.READY) {
                    throw new PlanningException(new Report(status, 0, 0, 0, 0), null);
                }
                report = readReport(Status.fromWire(RgnPlanReport.status(reportBuffer)), reportBuffer);
                return report;
            } finally {
                leaveNative();
            }
        }

        /** Current sequence version for an explicit host permission. */
        public Optional<Revision> smoothingRevision() {
            requireOpen();
            try (var call = Arena.ofConfined()) {
                var version = RgnRevision.allocate(call);
                var status = Status.fromWire(RgnNative.rgnPlanSmoothingRevision(handle, version));
                return switch (status) {
                    case READY -> Optional.of(GroundWire.revision(version));
                    case ABSENT, UNSUPPORTED, REFUSED -> Optional.empty();
                    default -> throw new PlanningException(new Report(status, 0, 0, 0, 0), null);
                };
            }
        }

        /** Prepare and publish the configured passes before transferring the plan to execution. */
        public PlanSmoothing.Report smooth(PlanSmoothing.Input input) {
            return smooth(input, OptionalLong.empty(), null);
        }

        /** Bind the configured HOST pass for this transaction. */
        public PlanSmoothing.Report smooth(PlanSmoothing.Input input, SmoothingPass.Strategy strategy) {
            return smooth(input, OptionalLong.empty(), Objects.requireNonNull(strategy));
        }

        PlanSmoothing.Report smooth(PlanSmoothing.Input input, OptionalLong episode, SmoothingPass.Strategy strategy) {
            Objects.requireNonNull(input);
            enterNative();
            try (var call = Arena.ofConfined()) {
                var output = RgnSmoothingReport.allocate(call);
                var wire = PlanSmoothing.write(call, input);
                int code;
                if (strategy == null) {
                    code = episode.isPresent() ? RgnNative.rgnSessionSmooth(handle, episode.getAsLong(), wire, output)
                        : RgnNative.rgnPlanSmooth(handle, wire, output);
                } else {
                    var callback = SmoothingPass.callback(call, callbacks, strategy);
                    code = episode.isPresent()
                        ? RgnNative.rgnSessionSmoothWithHost(handle, episode.getAsLong(), wire, callback, MemorySegment.NULL, output)
                        : RgnNative.rgnPlanSmoothWithHost(handle, wire, callback, MemorySegment.NULL, output);
                }
                var status = Status.fromWire(code);
                if (RgnSmoothingReport.hasPlanReport(output) != 0) {
                    var planReport = RgnSmoothingReport.plan(output);
                    report = readReport(Status.fromWire(RgnPlanReport.status(planReport)), planReport);
                }
                if (callbacks.failure != null) {
                    throw new IllegalStateException("RGN smoothing callback failed", callbacks.failure);
                }
                return PlanSmoothing.read(status, output);
            } finally {
                leaveNative();
            }
        }

        /** Transfer this prepared plan to its single execution authority. */
        public GroundExecution admit(Revision execution) {
            Objects.requireNonNull(execution);
            return installExecution(result -> {
                result.admit(execution);
                return result;
            }, ignored -> true);
        }

        GroundExecution adoptExecution(MemorySegment admitted) {
            return installExecution(result -> {
                result.readNativeReport(admitted);
                return result;
            }, ignored -> true);
        }

        public Optional<PathFollowing.Guide> followingGuide() {
            return PathFollowing.guide(this);
        }

        public PathFollowing.Admission follow(PathFollowing.Request request) {
            Objects.requireNonNull(request);
            return installExecution(execution -> PathFollowing.admit(this, execution, request),
                PathFollowing.Admission::committed);
        }

        private <T> T installExecution(Function<GroundExecution, T> initialize, Predicate<T> committed) {
            requireOpen();
            if (report.status() != Status.READY || executionArena != null) {
                throw new IllegalStateException("A prepared, untransferred RGN plan is required");
            }
            enterNative();
            Arena buffers = null;
            try {
                buffers = Arena.ofConfined();
                var result = initialize.apply(new GroundExecution(this, handle, buffers));
                if (committed.test(result)) {
                    executionArena = buffers;
                }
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

        MemorySegment handle() {
            return handle;
        }

        Arena lifetime() {
            return lifetime;
        }

        HostCallbacks callbacks() {
            return callbacks;
        }
    }

    private static Report readReport(Status code, MemorySegment buffer) {
        if (RgnPlanReport.status(buffer) != code.wire) {
            return new Report(code, 0, 0, 0, 0);
        }
        return GroundWire.report(buffer);
    }

    static final class HostCallbacks {
        private Throwable failure;

        Throwable takeFailure() {
            var result = failure;
            failure = null;
            return result;
        }

        MemorySegment groundHost(Arena call, Validator validator, Arena lifetime) {
            var host = RgnGroundHost.allocate(call);
            RgnGroundHost.validate(host, validator(validator, lifetime));
            return host;
        }

        MemorySegment groundHost(Arena call, GroundHost host, Arena lifetime) {
            var output = groundHost(call, host::validate, lifetime);
            RgnGroundHost.sample(output, sampler(host, lifetime));
            return output;
        }

        MemorySegment anchor(AnchorValidator validator, Arena call) {
            return RgnValidateGroundAnchor.allocate((user, body, state, available, work) -> {
                try {
                    var result = validator.validate(body, GroundWire.state(state.reinterpret(RgnState.sizeof())),
                        available);
                    return outcome(result.status(), result.work(), available, work);
                } catch (Throwable error) {
                    return failed(error);
                }
            }, call);
        }

        MemorySegment sampler(GroundHost host, Arena lifetime) {
            return sampler(host::sample, lifetime);
        }

        MemorySegment sampler(GroundHost.Sampler host, Arena lifetime) {
            return RgnGroundSample.allocate(
                (user, polygon, point, output, available, work) ->
                    sample(host, polygon, point, output, available, work), lifetime);
        }

        MemorySegment validator(Validator validator, Arena lifetime) {
            return RgnValidatePhase.allocate(
                (user, body, phase, bounds, available, work) ->
                    validate(validator, body, phase, bounds, available, work), lifetime);
        }

        int failed(Throwable error) {
            failure = error;
            return Status.CALLBACK_FAILURE.wire;
        }

        private int sample(GroundHost.Sampler host, int polygon, MemorySegment point,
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

        private int validate(Validator validator, long body, MemorySegment phase,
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
