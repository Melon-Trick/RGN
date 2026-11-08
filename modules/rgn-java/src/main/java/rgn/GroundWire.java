// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.OptionalLong;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.Report;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Triangle;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest.SampledMove;
import rgn.GroundSequenceRequest.SampledStep;
import rgn.GroundSequenceRequest.Limits;
import rgn.GroundSequenceRequest.Settings;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnDeclaredPhase;
import rgn.internal.ffm.RgnGroundInput;
import rgn.internal.ffm.RgnMove;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnPlanReport;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSampledMove;
import rgn.internal.ffm.RgnSampledStep;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnTriangle;
import rgn.internal.ffm.RgnVec3;

final class GroundWire {
    private GroundWire() {}

    static Geometry geometry(GroundRequest request) {
        var triangles = request.mesh().triangles();
        var moves = request.moves();
        var geometry = new Geometry(triangles, moves, triangles.size(), moves.size());
        if (geometry.wireBytes() > request.limits().inputBytes()
            || geometry.moveCount() > request.limits().movementChoices()) {
            throw GroundPlanner.inputLimit();
        }
        return geometry;
    }

    record Geometry(List<Triangle> triangles, List<Move> moves, int triangleCount, int moveCount) {
        long wireBytes() {
            return RgnTriangle.sizeof() * triangleCount + RgnMove.sizeof() * moveCount;
        }

        MemorySegment triangles(Arena call) {
            var output = RgnTriangle.allocateArray(triangleCount, call);
            int index = 0;
            for (var triangle : triangles) {
                write(RgnTriangle.asSlice(output, index++), triangle);
            }
            requireSize(index, triangleCount);
            return output;
        }

        MemorySegment moves(Arena call) {
            return GroundWire.moves(call, moves, moveCount);
        }
    }

    static MemorySegment moves(Arena call, List<Move> moves, int count) {
        var output = RgnMove.allocateArray(count, call);
        int index = 0;
        for (var move : moves) {
            write(RgnMove.asSlice(output, index++), move);
        }
        requireSize(index, count);
        return output;
    }

    static void requireSize(long actual, long expected) {
        if (actual != expected) {
            throw new IllegalArgumentException("Ground input lists changed during open");
        }
    }

    static void write(MemorySegment output, Vec3 value) {
        RgnVec3.x(output, value.x());
        RgnVec3.y(output, value.y());
        RgnVec3.z(output, value.z());
    }

    static void write(MemorySegment output, Revision value) {
        RgnRevision.identity(output, value.identity());
        RgnRevision.revision(output, value.revision());
    }

    static Revision revision(MemorySegment value) {
        return new Revision(RgnRevision.identity(value), RgnRevision.revision(value));
    }

    static void write(MemorySegment output, State value) {
        write(RgnState.position(output), value.position());
        write(RgnState.velocity(output), value.velocity());
        RgnState.hasSupport(output, value.support().isPresent() ? 1 : 0);
        RgnState.support(output, value.support().orElse(0));
        RgnState.hostState(output, value.hostState());
    }

    static void write(MemorySegment output, Triangle value) {
        write(RgnTriangle.a(output), value.a());
        write(RgnTriangle.b(output), value.b());
        write(RgnTriangle.c(output), value.c());
    }

    static void write(MemorySegment output, Move value) {
        write(RgnMove.model(output), value.model());
        RgnMove.speed(output, value.speed());
        RgnMove.acceleration(output, value.acceleration());
        RgnMove.range(output, value.range());
        RgnMove.maximumDuration(output, value.maximumDuration());
        RgnMove.generationDistance(output, value.generationDistance());
        RgnMove.duration(output, value.duration());
        RgnMove.costPerSecond(output, value.costPerSecond());
        RgnMove.fixedCost(output, value.fixedCost());
        RgnMove.priority(output, value.priority());
        RgnMove.metric(output, value.metric().wire);
        RgnMove.contact(output, value.contact().wire);
        RgnMove.endpoints(output, value.endpoints().wire);
    }

    static void write(MemorySegment output, GroundSequenceRequest.Phase value) {
        write(RgnDeclaredPhase.terminal(output), value.endpoint());
        RgnDeclaredPhase.duration(output, value.duration());
        RgnDeclaredPhase.moveIndex(output, value.moveIndex());
    }

    static void write(MemorySegment output, SampledMove value, long firstStep, long stepCount) {
        write(RgnSampledMove.model(output), value.model());
        write(RgnSampledMove.initial(output), value.initial());
        RgnSampledMove.firstStep(output, firstStep);
        RgnSampledMove.stepCount(output, stepCount);
        RgnSampledMove.maximumBytes(output, value.maximumBytes());
        RgnSampledMove.cost(output, value.cost());
        RgnSampledMove.priority(output, value.priority());
        RgnSampledMove.contact(output, value.contact().wire);
    }

    static void write(MemorySegment output, SampledStep value) {
        write(RgnSampledStep.terminal(output), value.terminal());
        write(RgnSampledStep.sweep(output), value.sweep());
    }

    static void write(MemorySegment output, Bounds value) {
        write(RgnBounds.minimum(output), value.minimum());
        write(RgnBounds.maximum(output), value.maximum());
    }

    static MemorySegment input(Arena arena, GroundSequenceRequest request) {
        return sequenceInput(arena, request.world(), request.request(), request.gravity(), request.start(),
            request.goal(), request.body(), request.settings(), request.limits());
    }

    static MemorySegment input(Arena arena, SampledSearchRequest request) {
        var limits = request.limits();
        var output = sequenceInput(arena, request.world(), request.request(), request.gravity(),
            request.nodes().get(request.start()).state(), request.nodes().get(request.goal()).state(),
            request.body(), request.settings(), limits.sequence());
        RgnGroundInput.strategy(output, request.strategy().wire);
        RgnGroundInput.sourceStates(output, limits.sourceStates());
        RgnGroundInput.sourceBytes(output, limits.sourceBytes());
        RgnGroundInput.searchStates(output, limits.searchStates());
        RgnGroundInput.queueEntries(output, limits.queueEntries());
        RgnGroundInput.searchBytes(output, limits.searchBytes());
        RgnGroundInput.pathBytes(output, limits.pathBytes());
        return output;
    }

    private static MemorySegment sequenceInput(Arena arena, Revision world, Revision request, Vec3 gravity,
                                               State start, State goal, long body, Settings settings, Limits limits) {
        var output = RgnGroundInput.allocate(arena);
        write(RgnGroundInput.world(output), world);
        write(RgnGroundInput.request(output), request);
        write(RgnGroundInput.gravity(output), gravity);
        write(RgnGroundInput.initial(output), start);
        write(RgnGroundInput.terminal(output), goal);
        RgnGroundInput.body(output, body);
        RgnGroundInput.positionError(output, settings.positionError());
        RgnGroundInput.velocityError(output, settings.velocityError());
        RgnGroundInput.timeError(output, settings.timeError());
        RgnGroundInput.maximumStep(output, settings.maximumStep());
        RgnGroundInput.work(output, limits.work());
        RgnGroundInput.inputBytes(output, limits.inputBytes());
        RgnGroundInput.checkBytes(output, limits.checkBytes());
        RgnGroundInput.sequencePhases(output, limits.sequencePhases());
        RgnGroundInput.sequenceScratchBytes(output, limits.sequenceScratchBytes());
        RgnGroundInput.sequenceBytes(output, limits.sequenceBytes());
        RgnGroundInput.samplingBytes(output, limits.samplingBytes());
        RgnGroundInput.movementChoices(output, limits.movementChoices());
        return output;
    }

    static MemorySegment input(Arena arena, GroundRequest request) {
        var output = RgnGroundInput.allocate(arena);
        writeInput(output, request);
        return output;
    }

    static void writeInput(MemorySegment output, GroundRequest request) {
        var mesh = request.mesh();
        var settings = request.settings();
        var limits = request.limits();
        write(RgnGroundInput.world(output), request.world());
        write(RgnGroundInput.request(output), request.request());
        writeMesh(output, mesh);
        write(RgnGroundInput.gravity(output), request.gravity());
        write(RgnGroundInput.initial(output), request.start());
        write(RgnGroundInput.terminal(output), request.goal());
        RgnGroundInput.body(output, request.body());
        RgnGroundInput.strategy(output, settings.strategy().wire);
        RgnGroundInput.edgeSpacing(output, settings.edgeSpacing());
        RgnGroundInput.projectionDistance(output, settings.projectionDistance());
        RgnGroundInput.positionError(output, settings.positionError());
        RgnGroundInput.velocityError(output, settings.velocityError());
        RgnGroundInput.timeError(output, settings.timeError());
        RgnGroundInput.maximumStep(output, settings.maximumStep());
        RgnGroundInput.work(output, limits.work());
        RgnGroundInput.inputBytes(output, limits.inputBytes());
        RgnGroundInput.meshTemporaryBytes(output, limits.meshTemporaryBytes());
        RgnGroundInput.meshRetainedBytes(output, limits.meshRetainedBytes());
        RgnGroundInput.meshCells(output, limits.meshCells());
        RgnGroundInput.sourceStates(output, limits.sourceStates());
        RgnGroundInput.sourceBytes(output, limits.sourceBytes());
        RgnGroundInput.searchStates(output, limits.searchStates());
        RgnGroundInput.queueEntries(output, limits.queueEntries());
        RgnGroundInput.searchBytes(output, limits.searchBytes());
        RgnGroundInput.pathBytes(output, limits.pathBytes());
        RgnGroundInput.checkBytes(output, limits.checkBytes());
        RgnGroundInput.sequencePhases(output, limits.sequencePhases());
        RgnGroundInput.sequenceScratchBytes(output, limits.sequenceScratchBytes());
        RgnGroundInput.sequenceBytes(output, limits.sequenceBytes());
        RgnGroundInput.samplingBytes(output, limits.samplingBytes());
        RgnGroundInput.movementChoices(output, limits.movementChoices());
    }

    static void writeMesh(MemorySegment output, GroundRequest.Mesh mesh) {
        write(RgnGroundInput.origin(output), mesh.origin());
        write(RgnGroundInput.localBounds(output), mesh.localBounds());
        RgnGroundInput.up(output, mesh.up().wire);
        RgnGroundInput.cellSize(output, mesh.cellSize());
        RgnGroundInput.cellHeight(output, mesh.cellHeight());
        RgnGroundInput.bodyHeight(output, mesh.bodyHeight());
        RgnGroundInput.bodyRadius(output, mesh.bodyRadius());
        RgnGroundInput.climb(output, mesh.climb());
        RgnGroundInput.inputError(output, mesh.inputError());
        RgnGroundInput.slopeDegrees(output, mesh.slopeDegrees());
        RgnGroundInput.contourErrorCells(output, mesh.contourErrorCells());
        RgnGroundInput.edgeLengthCells(output, mesh.edgeLengthCells());
        RgnGroundInput.minimumRegionCells(output, mesh.minimumRegionCells());
        RgnGroundInput.mergeRegionCells(output, mesh.mergeRegionCells());
        RgnGroundInput.verticesPerPolygon(output, mesh.verticesPerPolygon());
    }

    static Vec3 point(MemorySegment value) {
        return new Vec3(RgnVec3.x(value), RgnVec3.y(value), RgnVec3.z(value));
    }

    static Bounds bounds(MemorySegment value) {
        return new Bounds(point(RgnBounds.minimum(value)), point(RgnBounds.maximum(value)));
    }

    static State state(MemorySegment value) {
        var support = RgnState.hasSupport(value) == 0 ? OptionalLong.empty()
            : OptionalLong.of(RgnState.support(value));
        return new State(point(RgnState.position(value)), point(RgnState.velocity(value)),
            support, RgnState.hostState(value));
    }

    private static final Contact[] CONTACTS = Contact.values();

    private static Contact contact(int code) {
        for (var contact : CONTACTS) {
            if (contact.wire == code) {
                return contact;
            }
        }
        throw new LinkageError("Unknown RGN contact " + code);
    }

    static Phase phase(MemorySegment value) {
        return new Phase(state(RgnPhase.initial(value)), state(RgnPhase.terminal(value)),
            revision(RgnPhase.model(value)),
            RgnPhase.duration(value), RgnPhase.cost(value), contact(RgnPhase.contact(value)));
    }

    static Report report(MemorySegment value) {
        return new Report(Status.fromWire(RgnPlanReport.status(value)), RgnPlanReport.work(value),
            RgnPlanReport.phases(value), RgnPlanReport.cost(value), RgnPlanReport.duration(value));
    }
}
