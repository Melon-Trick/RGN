// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.Objects;
import rgn.GroundHost.AnchorValidator;
import rgn.GroundHost.Validator;
import rgn.GroundProfileHandle.Attempt;
import rgn.GroundProfileHandle.AttemptLimits;
import rgn.GroundProfileHandle.NamedMove;
import rgn.GroundProfileHandle.SetupLimits;
import rgn.GroundRequest.Limits;
import rgn.GroundRequest.Settings;
import rgn.internal.ffm.RgnDeclaredPhase;
import rgn.internal.ffm.RgnGroundProfileSource;
import rgn.internal.ffm.RgnMove;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSampledEdge;
import rgn.internal.ffm.RgnSampledMove;
import rgn.internal.ffm.RgnSampledNode;
import rgn.internal.ffm.RgnSampledStep;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.profile.ProfileAccess;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.navigation.NavigationOptionsWire;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.SampledMovement;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** Host-owned Ground planning. Calls must run on the plan's creating thread. */
public final class GroundPlanner {
    private GroundPlanner() {}

    /** Load the platform library from an explicit location. Enable native access at launch. */
    public static GroundPlanner load(Path path) throws IOException {
        NativeLibrary.load(path);
        return new GroundPlanner();
    }

    public NavigationPlan open(GroundRequest request, GroundHost host) {
        return openGround(request, host, null, null, null);
    }

    /** Resolve a named catalogue and explicit selection once for multiple Ground attempts. */
    public GroundProfileHandle resolveProfile(Revision profile, Revision catalogueRevision,
        List<NamedMove> catalogue, List<String> selection, Settings settings, Limits limits,
        SetupLimits setup, NavigationOptions options) {
        return GroundProfileHandle.resolve(profile, catalogueRevision, List.copyOf(catalogue),
            List.copyOf(selection), settings, limits, setup, Objects.requireNonNull(options));
    }

    /** Verify distinct requested anchors before building the source, including a zero-phase plan. */
    public NavigationPlan open(GroundRequest request, GroundHost host, AnchorValidator anchors) {
        return openGround(request, host, Objects.requireNonNull(anchors), null, null);
    }

    public NavigationPlan openWithSmoothing(
        GroundRequest request, GroundHost host, PlanSmoothing.Settings smoothing) {
        return openGround(request, host, null,
            new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public NavigationPlan openWithSmoothing(GroundRequest request, GroundHost host,
        AnchorValidator anchors, PlanSmoothing.Settings smoothing) {
        return openGround(request, host, Objects.requireNonNull(anchors),
            new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public NavigationPlan openWithOptions(
        GroundRequest request, GroundHost host, NavigationOptions options) {
        return openGround(request, host, null, Objects.requireNonNull(options), null);
    }

    public NavigationPlan openWithOptions(GroundRequest request, GroundHost host,
        AnchorValidator anchors, NavigationOptions options) {
        return openGround(
            request, host, Objects.requireNonNull(anchors), Objects.requireNonNull(options), null);
    }

    public NavigationPlan openWithOrientedFollowing(
        GroundRequest request, GroundHost host, OrientedFollowing.Options options) {
        return openGround(request, host, null, null, Objects.requireNonNull(options));
    }

    public NavigationPlan openWithOrientedFollowing(GroundRequest request, GroundHost host,
        AnchorValidator anchors, OrientedFollowing.Options options) {
        return openGround(
            request, host, Objects.requireNonNull(anchors), null, Objects.requireNonNull(options));
    }

    private NavigationPlan openGround(GroundRequest request, GroundHost host,
        AnchorValidator anchors, NavigationOptions options, OrientedFollowing.Options oriented) {
        Objects.requireNonNull(host);
        var geometry = GroundWire.geometry(request);
        return NativePlan.open(false, (call, lifetime, callback, result, report) -> {
            var callbacks = callback.groundHost(call, host, lifetime);
            var input = GroundWire.input(call, request);
            var triangles = geometry.triangles(call);
            var moves = geometry.moves(call);
            if (oriented != null) {
                if (oriented.avoidance() != null) {
                    return RgnNative.rgnGroundPlanWithAvoidingFollowing(input, triangles,
                        geometry.triangleCount(), moves, geometry.moveCount(), callbacks,
                        anchors == null ? MemorySegment.NULL : callback.anchor(anchors, call),
                        OrientedFollowingWire.write(call, lifetime, callback, oriented), result,
                        report);
                }
                return RgnNative.rgnGroundPlanWithOrientedFollowing(input, triangles,
                    geometry.triangleCount(), moves, geometry.moveCount(), callbacks,
                    anchors == null ? MemorySegment.NULL : callback.anchor(anchors, call),
                    OrientedFollowingWire.write(call, lifetime, callback, oriented), result,
                    report);
            }
            if (options != null) {
                return RgnNative.rgnGroundPlanWithOptions(input, triangles,
                    geometry.triangleCount(), moves, geometry.moveCount(), callbacks,
                    anchors == null ? MemorySegment.NULL : callback.anchor(anchors, call),
                    NavigationOptionsWire.write(call, options), result, report);
            }
            if (anchors != null) {
                return RgnNative.rgnGroundPlanChecked(input, triangles, geometry.triangleCount(),
                    moves, geometry.moveCount(), callbacks, callback.anchor(anchors, call), result,
                    report);
            }
            return RgnNative.rgnGroundPlan(input, triangles, geometry.triangleCount(), moves,
                geometry.moveCount(), callbacks, result, report);
        });
    }

    /** Open a revisable Ground source with separate snapshot and current-world callbacks. */
    public GroundSession openSession(
        GroundSession.Input input, GroundHost snapshot, Validator live) {
        return openSession(input, IncrementalStrategy.LPA_STAR, snapshot, live);
    }

    public GroundSession openSession(GroundSession.Input input, IncrementalStrategy strategy,
        GroundHost snapshot, Validator live) {
        return GroundSession.open(input, strategy, snapshot, live, null, null);
    }

    public GroundSession openSessionWithSmoothing(GroundSession.Input input,
        IncrementalStrategy strategy, GroundHost snapshot, Validator live,
        PlanSmoothing.Settings smoothing) {
        return GroundSession.open(input, strategy, snapshot, live,
            new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public GroundSession openSessionWithOptions(GroundSession.Input input,
        IncrementalStrategy strategy, GroundHost snapshot, Validator live,
        NavigationOptions options) {
        return GroundSession.open(
            input, strategy, snapshot, live, Objects.requireNonNull(options), null);
    }

    public GroundSession openSessionWithOrientedFollowing(GroundSession.Input input,
        IncrementalStrategy strategy, GroundHost snapshot, Validator live,
        OrientedFollowing.Options options) {
        return GroundSession.open(
            input, strategy, snapshot, live, null, Objects.requireNonNull(options));
    }

    /** Search host-declared sampled actions without constructing or sampling a mesh. */
    public NavigationPlan open(SampledSearchRequest request, Validator validator) {
        Objects.requireNonNull(validator);
        var nodes = request.nodes();
        var moves = request.moves();
        int nodeCount = nodes.size();
        int moveCount = moves.size();
        if (request.start() < 0 || request.start() >= nodeCount || request.goal() < 0
            || request.goal() >= nodeCount) {
            throw new PlanningException(new Report(Status.INVALID, 0, 0, 0, 0), null);
        }
        var limits = request.limits().sequence();
        long wireBytes = RgnSampledNode.sizeof() * nodeCount + RgnSampledMove.sizeof() * moveCount;
        if (wireBytes > limits.inputBytes() || nodeCount > request.limits().sourceStates()
            || moveCount > limits.movementChoices()) {
            throw BindingFailures.inputLimit();
        }
        long remaining = limits.inputBytes() - wireBytes;
        long edgeCount = 0;
        for (var node : nodes) {
            long count = node.edges().size();
            if (count > remaining / RgnSampledEdge.sizeof()) {
                throw BindingFailures.inputLimit();
            }
            remaining -= count * RgnSampledEdge.sizeof();
            edgeCount += count;
        }
        long stepCount = sampledStepCount(moves, remaining);
        long totalEdges = edgeCount;
        return NativePlan.open(false, (call, lifetime, callback, result, report) -> {
            var input = GroundWire.input(call, request);
            var callbacks = callback.groundHost(call, validator, lifetime);
            var nodeData = RgnSampledNode.allocateArray(nodeCount, call);
            var edgeData = RgnSampledEdge.allocateArray(totalEdges, call);
            var moveData = RgnSampledMove.allocateArray(moveCount, call);
            var stepData = RgnSampledStep.allocateArray(stepCount, call);
            writeSampledGraph(nodes, nodeData, nodeCount, edgeData, totalEdges);
            writeSampled(moves, moveData, moveCount, stepData, stepCount);
            return RgnNative.rgnOpenSampledSearch(input, nodeData, nodeCount, request.start(),
                request.goal(), edgeData, totalEdges, moveData, moveCount, stepData, stepCount,
                callbacks, result, report);
        });
    }

    // O(V+E) to write the contiguous node ranges and edges, with O(1) scratch.
    private static void writeSampledGraph(List<SampledSearchRequest.Node> nodes,
        MemorySegment nodeData, int nodeCount, MemorySegment edgeData, long edgeCount) {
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
    public NavigationPlan prepare(GroundSequenceRequest request, GroundHost host) {
        var moves = request.moves();
        var sampled = request.sampledMoves();
        var phases = request.phases();
        int moveCount = moves.size();
        int sampledCount = sampled.size();
        int phaseCount = phases.size();
        var limits = request.limits();
        long wireBytes = RgnMove.sizeof() * moveCount + RgnDeclaredPhase.sizeof() * phaseCount
            + RgnSampledMove.sizeof() * sampledCount;
        if (wireBytes > limits.inputBytes()
            || (long) moveCount + sampledCount > limits.movementChoices()
            || phaseCount > limits.sequencePhases()) {
            throw BindingFailures.inputLimit();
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
                return RgnNative.rgnPrepareGroundSequence(input, encodedMoves, moveCount, phaseData,
                    phaseCount, callbacks, result, report);
            }
            var sampledData = RgnSampledMove.allocateArray(sampledCount, call);
            var stepData = RgnSampledStep.allocateArray(stepCount, call);
            writeSampled(sampled, sampledData, sampledCount, stepData, stepCount);
            return RgnNative.rgnPrepareGroundSequenceWithSamples(input, encodedMoves, moveCount,
                sampledData, sampledCount, stepData, stepCount, phaseData, phaseCount, callbacks,
                result, report);
        });
    }

    private static long sampledStepCount(List<SampledMovement> sampled, long availableBytes) {
        long count = 0;
        for (var move : sampled) {
            int steps = move.steps().size();
            if (move.maximumBytes() > availableBytes) {
                throw BindingFailures.inputLimit();
            }
            availableBytes -= move.maximumBytes();
            if (steps > availableBytes / RgnSampledStep.sizeof()) {
                throw BindingFailures.inputLimit();
            }
            availableBytes -= steps * RgnSampledStep.sizeof();
            count += steps;
        }
        return count;
    }

    // S ticks and M models are copied in O(S+M) into two arena-owned buffers.
    // O(1) local state. Native ownership starts with its separately bounded copy.
    private static void writeSampled(List<SampledMovement> sampled, MemorySegment models,
        int modelCount, MemorySegment steps, long stepCount) {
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

    private NavigationPlan openNative(GroundHost host, OpenGround prepare) {
        Objects.requireNonNull(host);
        return NativePlan.open(false, (call, lifetime, callback, handle, report) -> {
            return prepare.open(call, callback.groundHost(call, host, lifetime), handle, report);
        });
    }

    /** Open a typed resolved profile; its configuration is pinned through preparation. */
    public static NavigationPlan openResolvedProfile(NavigationProfile profile, Attempt attempt,
        GroundSource source, AttemptLimits limits, GroundHost host, AnchorValidator anchors,
        OrientedFollowing.Binding following) {
        try (var access = ProfileAccess.borrow(profile)) {
            Objects.requireNonNull(host);
            var triangles = attempt.mesh().triangles();
            var geometry = new GroundWire.Geometry(triangles, List.of(), triangles.size(), 0);
            if (geometry.wireBytes() > limits.inputBytes()) {
                throw BindingFailures.inputLimit();
            }
            return NativePlan.open(false, (call, lifetime, callbacks, result, report) -> {
                var routing = RgnGroundProfileSource.allocate(call);
                GroundProfileWire.writeSource(routing, source);
                var input = GroundProfileWire.request(call, attempt, limits);
                var surfaces = geometry.triangles(call);
                var ground = callbacks.groundHost(call, host, lifetime);
                var anchor = anchors == null ? MemorySegment.NULL : callbacks.anchor(anchors, call);
                return following == null
                    ? RgnNative.rgnNavigationProfileOpenGround(access.handle(), routing, input,
                          surfaces, geometry.triangleCount(), ground, anchor, result, report)
                    : RgnNative.rgnNavigationProfileOpenGroundWithOrientation(access.handle(),
                          routing, input, surfaces, geometry.triangleCount(), ground, anchor,
                          OrientedFollowingWire.writeBinding(call, lifetime, callbacks, following),
                          result, report);
            });
        }
    }

    public static GroundSession openResolvedProfileSession(NavigationProfile profile,
        Attempt attempt, GroundSource source, AttemptLimits limits, SessionRevisions revisions,
        GroundHost snapshot, Validator live, OrientedFollowing.SessionBinding following) {
        try (var access = ProfileAccess.borrow(profile)) {
            return GroundSession.openResolved(access.handle(), attempt, source, limits, revisions,
                snapshot, live, access.changedStates(), following);
        }
    }
}
