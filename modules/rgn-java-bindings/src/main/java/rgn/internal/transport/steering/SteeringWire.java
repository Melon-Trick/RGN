// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.steering;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.lang.foreign.ValueLayout;
import java.nio.CharBuffer;
import java.nio.charset.StandardCharsets;
import java.util.ArrayDeque;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.function.Function;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringAngularVelocity;
import rgn.internal.ffm.RgnSteeringComposition;
import rgn.internal.ffm.RgnSteeringCondition;
import rgn.internal.ffm.RgnSteeringDirectedAcceleration;
import rgn.internal.ffm.RgnSteeringDirection;
import rgn.internal.ffm.RgnSteeringDisplacement;
import rgn.internal.ffm.RgnSteeringDrive;
import rgn.internal.ffm.RgnSteeringDriveValue;
import rgn.internal.ffm.RgnSteeringEllipse;
import rgn.internal.ffm.RgnSteeringEpoch;
import rgn.internal.ffm.RgnSteeringExtendedComposition;
import rgn.internal.ffm.RgnSteeringExtendedReport;
import rgn.internal.ffm.RgnSteeringFacing;
import rgn.internal.ffm.RgnSteeringFacingObservation;
import rgn.internal.ffm.RgnSteeringFacingSettings;
import rgn.internal.ffm.RgnSteeringFieldObservation;
import rgn.internal.ffm.RgnSteeringFrame;
import rgn.internal.ffm.RgnSteeringGuardNode;
import rgn.internal.ffm.RgnSteeringGuardSelection;
import rgn.internal.ffm.RgnSteeringInput;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnSteeringLead;
import rgn.internal.ffm.RgnSteeringNormalVelocity;
import rgn.internal.ffm.RgnSteeringOwnedTarget;
import rgn.internal.ffm.RgnSteeringPlaneCorrection;
import rgn.internal.ffm.RgnSteeringPredictionSettings;
import rgn.internal.ffm.RgnSteeringRadiusProgram;
import rgn.internal.ffm.RgnSteeringRangeSettings;
import rgn.internal.ffm.RgnSteeringReport;
import rgn.internal.ffm.RgnSteeringSelection;
import rgn.internal.ffm.RgnSteeringSpringRequest;
import rgn.internal.ffm.RgnSteeringSpringSettings;
import rgn.internal.ffm.RgnSteeringTarget;
import rgn.internal.ffm.RgnSteeringTargetMotion;
import rgn.internal.ffm.RgnSteeringTerm;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.motion.steering.Steering.Acceleration;
import rgn.motion.steering.Steering.AngularVelocityTarget;
import rgn.motion.steering.Steering.AttitudeTarget;
import rgn.motion.steering.Steering.Brake;
import rgn.motion.steering.Steering.Coast;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.Condition;
import rgn.motion.steering.Steering.DirectedAcceleration;
import rgn.motion.steering.Steering.Direction;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.Facing;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.Lead;
import rgn.motion.steering.Steering.Limits;
import rgn.motion.steering.Steering.Orbit;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.Report;
import rgn.motion.steering.Steering.Selection;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering.TargetMotion;
import rgn.motion.steering.Steering.Term;
import rgn.motion.steering.Steering.Velocity;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.modes.FieldSteering.Observed;
import rgn.support.Status;

public final class SteeringWire implements SegmentAllocator {
    public static final class Failure extends RuntimeException {
        public final Status status;
        public final Issue issue;

        public Failure(Status status, Issue issue) {
            this.status = status;
            this.issue = issue;
        }
    }

    private final SegmentAllocator arena;
    private final long maximumWireBytes;
    private final long maximumKeyBytes;
    private long used;
    private final boolean recipeKeys;

    public SteeringWire(SegmentAllocator arena, Limits limits) { this(arena, limits, false); }

    public SteeringWire(SegmentAllocator arena, Limits limits, boolean recipeKeys) {
        this(arena, limits.maximumWireBytes(), limits.maximumKeyBytes(), recipeKeys);
    }

    public SteeringWire(SegmentAllocator arena, long maximumWireBytes, long maximumKeyBytes) {
        this(arena, maximumWireBytes, maximumKeyBytes, false);
    }

    public SteeringWire(SegmentAllocator arena, long maximumWireBytes, long maximumKeyBytes,
                        boolean recipeKeys) {
        this.recipeKeys = recipeKeys;
        this.arena = arena;
        this.maximumWireBytes = maximumWireBytes;
        this.maximumKeyBytes = maximumKeyBytes;
    }

    public long used() { return used; }
    /** Charge copied value payload without allocating an unused native buffer.
     * Java object headers/boxing and allocator metadata remain separate. */
    public void chargeCopy(long bytes) {
        if (bytes < 0 || bytes > maximumWireBytes - used)
            throw new Failure(Status.MEMORY_LIMIT, Issue.NONE);
        used += bytes;
    }

    @Override
    public MemorySegment allocate(long bytes, long alignment) {
        if (bytes > maximumWireBytes - used) {
            throw new Failure(Status.MEMORY_LIMIT, Issue.NONE);
        }
        var memory = arena.allocate(bytes, alignment);
        used += bytes;
        return memory;
    }

    /** O(K) selected-key copy, charged as K wire payload units before allocation.
     * Native key storage is borrowed; Java strings/VM headers are separate from the logical cap.
     */
    public String readKey(MemorySegment input) {
        long bytes = RgnSteeringKey.bytes(input);
        if (bytes < 0 || bytes > maximumKeyBytes || bytes > Integer.MAX_VALUE ||
            bytes > maximumWireBytes - used)
            throw new Failure(Status.MEMORY_LIMIT, Issue.NONE);
        if (bytes == 0)
            return "";
        var data = RgnSteeringKey.data(input);
        if (data.equals(MemorySegment.NULL))
            throw new LinkageError("Missing native steering key data");
        used += bytes;
        return new String(data.reinterpret(bytes).toArray(ValueLayout.JAVA_BYTE),
                          StandardCharsets.UTF_8);
    }

    // O(K) UTF-8 length and encoding, O(K) arena bytes and O(1) codec state for
    // K UTF-16 units. Encode directly into bounded native storage.
    public void writeKey(MemorySegment output, String key, boolean required) {
        writeKey(output, key, required, maximumKeyBytes);
    }

    public void writeKey(MemorySegment output, String key, boolean required, long maximumKeyBytes) {
        if (key == null && !required) {
            return;
        }
        if (key == null || key.isEmpty() || key.length() > maximumKeyBytes) {
            throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
        }
        long bytes = keyBytes(key, maximumKeyBytes);
        var memory = allocate(bytes, 1);
        var encoder = StandardCharsets.UTF_8.newEncoder();
        var buffer = memory.asByteBuffer();
        if (!encoder.encode(CharBuffer.wrap(key), buffer, true).isUnderflow() ||
            !encoder.flush(buffer).isUnderflow()) {
            throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
        }
        RgnSteeringKey.data(output, memory);
        RgnSteeringKey.bytes(output, bytes);
    }

    /** Exact UTF-8 admission without allocation, shared by retained setup and wire. */
    public static long keyBytes(String key, long maximumKeyBytes) {
        if (key == null || key.isEmpty() || key.length() > maximumKeyBytes)
            throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
        long bytes = 0;
        for (int index = 0; index < key.length();) {
            int codePoint = key.codePointAt(index);
            int width = Character.charCount(codePoint);
            if (width == 1 && Character.isSurrogate(key.charAt(index))) {
                throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
            }
            bytes += codePoint < 0x80 ? 1 : codePoint < 0x800 ? 2 : width + 2;
            if (bytes > maximumKeyBytes || bytes > Integer.MAX_VALUE) {
                throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
            }
            index += width;
        }
        return bytes;
    }

    public void writeProfileKey(MemorySegment output, String key) {
        // The UTF-16 length is a lower bound on UTF-8 bytes. Refuse before
        // scanning the key if the remaining wire quota cannot hold it.
        if (key.length() > maximumWireBytes - used) {
            throw BindingFailures.inputLimit();
        }
        writeKey(output, key, true);
    }

    private MemorySegment scalar(double value) {
        var memory = allocate(ValueLayout.JAVA_DOUBLE);
        memory.set(ValueLayout.JAVA_DOUBLE, 0, value);
        return memory;
    }

    public MemorySegment optionalScalar(OptionalDouble value) {
        return value.isPresent() ? scalar(value.getAsDouble()) : MemorySegment.NULL;
    }

    public MemorySegment vector(Vec3 value) {
        var memory = RgnVec3.allocate(this);
        GeometryWire.write(memory, value);
        return memory;
    }

    public static void writeEpoch(MemorySegment output, Epoch epoch) {
        GeometryWire.write(RgnSteeringEpoch.frame(output), epoch.frame());
        RgnSteeringEpoch.time(output, epoch.time());
    }

    public static Epoch readEpoch(MemorySegment input) {
        return new Epoch(GeometryWire.revision(RgnSteeringEpoch.frame(input)),
                         RgnSteeringEpoch.time(input));
    }

    public static String readBuiltinKey(MemorySegment key) {
        // Copy the static native key so the decoded value does not borrow native memory.
        var bytes = RgnSteeringKey.data(key)
                        .reinterpret(RgnSteeringKey.bytes(key))
                        .toArray(ValueLayout.JAVA_BYTE);
        return new String(bytes, StandardCharsets.UTF_8);
    }

    public static PlaneCorrection readPlaneCorrection(MemorySegment input) {
        return new PlaneCorrection(readBuiltinKey(RgnSteeringPlaneCorrection.strategy(input)),
                                   GeometryWire.point(RgnSteeringPlaneCorrection.origin(input)),
                                   GeometryWire.point(RgnSteeringPlaneCorrection.normal(input)),
                                   RgnSteeringPlaneCorrection.signedDistance(input),
                                   readEpoch(RgnSteeringPlaneCorrection.epoch(input)));
    }

    public static Drive readVelocityDrive(MemorySegment input) {
        if (RgnSteeringDrive.kind(input) != RgnNative.rgnSteeringDriveVelocity()) {
            throw new IllegalStateException("Unexpected native velocity drive kind");
        }
        return new Drive(readBuiltinKey(RgnSteeringDrive.strategy(input)),
                         readEpoch(RgnSteeringDrive.epoch(input)),
                         new Velocity(GeometryWire.point(
                             RgnSteeringDriveValue.velocity(RgnSteeringDrive.value(input)))));
    }

    public MemorySegment epoch(Epoch value) {
        var output = RgnSteeringEpoch.allocate(this);
        writeEpoch(output, value);
        return output;
    }

    public MemorySegment predictionSettings(PredictionSettings value) {
        var output = RgnSteeringPredictionSettings.allocate(this);
        RgnSteeringPredictionSettings.maximumTime(output, value.maximumTime());
        RgnSteeringPredictionSettings.maximumAcceleration(
            output, optionalScalar(value.maximumAcceleration()));
        return output;
    }

    private void writeSpringSettings(MemorySegment output, SpringSettings value) {
        RgnSteeringSpringSettings.stiffness(output, value.stiffness());
        RgnSteeringSpringSettings.damping(output, value.damping());
        RgnSteeringSpringSettings.maximumInterval(output, value.maximumInterval());
        RgnSteeringSpringSettings.preferredDistance(output,
                                                    optionalScalar(value.preferredDistance()));
    }

    public MemorySegment springSettings(SpringSettings value) {
        var output = RgnSteeringSpringSettings.allocate(this);
        writeSpringSettings(output, value);
        return output;
    }

    public MemorySegment springRequest(SpringSettings value, MemorySegment composition,
                                       MemorySegment selection, MemorySegment guards) {
        var output = RgnSteeringSpringRequest.allocate(this);
        RgnSteeringSpringRequest.composition(output, composition);
        RgnSteeringSpringRequest.selection(output, selection);
        RgnSteeringSpringRequest.guards(output, guards);
        writeSpringSettings(RgnSteeringSpringRequest.settings(output), value);
        return output;
    }

    public MemorySegment lead(Lead value) {
        var output = RgnSteeringLead.allocate(this);
        GeometryWire.write(RgnSteeringLead.acceleration(output), value.acceleration());
        RgnSteeringLead.anticipation(output, value.anticipation());
        RgnSteeringLead.modelUntil(output, value.modelUntil());
        return output;
    }

    public MemorySegment frame(Frame value) {
        var output = RgnSteeringFrame.allocate(this);
        writeFrame(output, value);
        return output;
    }

    public static void writeFrame(MemorySegment output, Frame value) {
        GeometryWire.write(RgnSteeringFrame.origin(output), value.origin());
        GeometryWire.write(RgnSteeringFrame.forward(output), value.forward());
        GeometryWire.write(RgnSteeringFrame.upHint(output), value.upHint());
        GeometryWire.write(RgnSteeringFrame.linearVelocity(output), value.linearVelocity());
        GeometryWire.write(RgnSteeringFrame.angularVelocity(output), value.angularVelocity());
        writeEpoch(RgnSteeringFrame.epoch(output), value.epoch());
        GeometryWire.write(RgnSteeringFrame.observation(output), value.observation());
    }

    public MemorySegment target(Target value) {
        var output = RgnSteeringTarget.allocate(this);
        writeTarget(output, value);
        return output;
    }

    /** T terms: O(T + total UTF-8 key bytes) encoding under the existing wire cap.
     * The list must stay coherent for this synchronous call; native calculation is separate. */
    public MemorySegment terms(List<Term> values, int count) {
        var output = count == 0 ? MemorySegment.NULL : RgnSteeringTerm.allocateArray(count, this);
        int index = 0;
        for (var term : values) {
            if (index >= count)
                throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
            writeTerm(RgnSteeringTerm.asSlice(output, index++), term);
        }
        if (index != count)
            throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
        return output;
    }

    public MemorySegment input(Input input) {
        var output = RgnSteeringInput.allocate(this);
        writeInput(output, input);
        return output;
    }

    public void writeInput(MemorySegment output, Input input) {
        GeometryWire.write(RgnSteeringInput.observed(output), input.observed());
        GeometryWire.write(RgnSteeringInput.configuration(output), input.configuration());
        if (input.epoch() != null) {
            RgnSteeringInput.epoch(output, epoch(input.epoch()));
        }
        RgnSteeringInput.interval(output, input.interval());
        var settings = input.settings();
        RgnSteeringInput.maximumSpeed(output, settings.maximumSpeed());
        RgnSteeringInput.maximumAcceleration(output, settings.maximumAcceleration());
        RgnSteeringInput.arrivalRadius(output, settings.arrivalRadius());
        RgnSteeringInput.slowingRadius(output, settings.slowingRadius());
        if (settings.fleeDistance().isPresent()) {
            RgnSteeringInput.fleeDistance(output, scalar(settings.fleeDistance().getAsDouble()));
        }
        if (settings.prediction() != null) {
            RgnSteeringInput.prediction(output, predictionSettings(settings.prediction()));
        }
        if (settings.range() != null) {
            var range = RgnSteeringRangeSettings.allocate(this);
            RgnSteeringRangeSettings.minimumDistance(range, settings.range().minimumDistance());
            RgnSteeringRangeSettings.preferredDistance(range, settings.range().preferredDistance());
            RgnSteeringRangeSettings.maximumDistance(range, settings.range().maximumDistance());
            RgnSteeringRangeSettings.responseTime(range, settings.range().responseTime());
            RgnSteeringInput.range(output, range);
        }
        if (settings.tangentialSpeed().isPresent()) {
            RgnSteeringInput.tangentialSpeed(output,
                                             scalar(settings.tangentialSpeed().getAsDouble()));
        }
        if (settings.facing() != null) {
            var facing = RgnSteeringFacingSettings.allocate(this);
            RgnSteeringFacingSettings.responseTime(facing, settings.facing().responseTime());
            RgnSteeringFacingSettings.maximumSpeed(facing, settings.facing().maximumSpeed());
            RgnSteeringFacingSettings.maximumAcceleration(facing,
                                                          settings.facing().maximumAcceleration());
            RgnSteeringInput.facing(output, facing);
        }
        var limits = input.limits();
        RgnSteeringInput.maximumTerms(output, limits.maximumTerms());
        RgnSteeringInput.maximumKeyBytes(output, limits.maximumKeyBytes());
        RgnSteeringInput.maximumConversionBytes(output, limits.maximumConversionBytes());
        RgnSteeringInput.maximumScratchBytes(output, limits.maximumScratchBytes());
        RgnSteeringInput.work(output, limits.work());
    }

    private void writeTarget(MemorySegment output, Target target) {
        GeometryWire.write(RgnSteeringTarget.position(output), target.position());
        if (target.motion() == null) {
            return;
        }
        var motion = RgnSteeringTargetMotion.allocate(this);
        writeMotion(motion, target.motion());
        RgnSteeringTarget.motion(output, motion);
    }

    public static void writeOwnedTarget(MemorySegment output, Target target) {
        GeometryWire.write(RgnSteeringOwnedTarget.position(output), target.position());
        if (target.motion() != null) {
            RgnSteeringOwnedTarget.hasMotion(output, 1);
            writeMotion(RgnSteeringOwnedTarget.motion(output), target.motion());
        }
    }

    private static void writeMotion(MemorySegment motion, TargetMotion value) {
        GeometryWire.write(RgnSteeringTargetMotion.velocity(motion), value.velocity());
        GeometryWire.write(RgnSteeringTargetMotion.frame(motion), value.frame());
        GeometryWire.write(RgnSteeringTargetMotion.observation(motion), value.observation());
        RgnSteeringTargetMotion.sampledAt(motion, value.sampledAt());
        RgnSteeringTargetMotion.validUntil(motion, value.validUntil());
        RgnSteeringTargetMotion.timeModel(motion, switch (value.timeModel()) {
            case LINEAR -> RgnNative.rgnSteeringLinearTarget();
            case INSTANTANEOUS -> RgnNative.rgnSteeringInstantaneousTarget();
        });
    }

    public void writeTerm(MemorySegment output, Term term) {
        writeKey(RgnSteeringTerm.strategy(output), term.strategy(), true);
        writeTarget(RgnSteeringTerm.target(output), term.target());
        RgnSteeringTerm.weight(output, term.weight());
    }

    public MemorySegment composition(Composition value) {
        var output = RgnSteeringComposition.allocate(this);
        writeComposition(output, value);
        return output;
    }

    private void writeComposition(MemorySegment output, Composition value) {
        writeTarget(RgnSteeringComposition.target(output), value.target());
        writeKey(RgnSteeringComposition.radial(output), value.radial(), false);
        writeKey(RgnSteeringComposition.tangential(output), value.tangential(), false);
        if (value.tangentNormal() != null) {
            RgnSteeringComposition.tangentNormal(output, vector(value.tangentNormal()));
        }
        if (value.facing() != null) {
            RgnSteeringComposition.facing(output, facing(value.facing()));
        }
    }

    private MemorySegment facingObservation(FacingObservation value) {
        var output = RgnSteeringFacingObservation.allocate(this);
        GeometryWire.write(RgnSteeringFacingObservation.forward(output), value.forward());
        GeometryWire.write(RgnSteeringFacingObservation.angularVelocity(output),
                           value.angularVelocity());
        writeEpoch(RgnSteeringFacingObservation.epoch(output), value.epoch());
        if (value.upHint() != null) {
            RgnSteeringFacingObservation.upHint(output, vector(value.upHint()));
        }
        return output;
    }

    private MemorySegment facing(Facing value) {
        var output = RgnSteeringFacing.allocate(this);
        writeKey(RgnSteeringFacing.strategy(output), value.strategy(), !recipeKeys);
        if (value.observed() != null) {
            RgnSteeringFacing.observed(output, facingObservation(value.observed()));
        }
        if (value.planeNormal() != null) {
            RgnSteeringFacing.planeNormal(output, vector(value.planeNormal()));
        }
        if (value.reversalAxis() != null) {
            RgnSteeringFacing.reversalAxis(output, vector(value.reversalAxis()));
        }
        if (value.target() != null) {
            var target = RgnSteeringTarget.allocate(this);
            writeTarget(target, value.target());
            RgnSteeringFacing.target(output, target);
        }
        if (value.prediction() != null) {
            var prediction = RgnSteeringDisplacement.allocate(this);
            GeometryWire.write(RgnSteeringDisplacement.displacement(prediction),
                               value.prediction().displacement());
            RgnSteeringDisplacement.horizon(prediction, value.prediction().horizon());
            writeEpoch(RgnSteeringDisplacement.epoch(prediction), value.prediction().epoch());
            RgnSteeringFacing.prediction(output, prediction);
        }
        return output;
    }

    public MemorySegment selection(Selection selection) {
        var count = selection.branches().size();
        var conditions =
            count == 0 ? MemorySegment.NULL : RgnSteeringCondition.allocateArray(count, this);
        var choices = RgnSteeringExtendedComposition.allocateArray((long)count + 1, this);
        int index = 0;
        for (var branch : selection.branches()) {
            writeCondition(RgnSteeringCondition.asSlice(conditions, index), branch.condition());
            writeExtendedComposition(RgnSteeringExtendedComposition.asSlice(choices, index++),
                                     branch.composition());
        }
        writeExtendedComposition(RgnSteeringExtendedComposition.asSlice(choices, count),
                                 selection.fallback());
        var output = RgnSteeringSelection.allocate(this);
        RgnSteeringSelection.conditions(output, conditions);
        RgnSteeringSelection.choices(output, choices);
        RgnSteeringSelection.conditionCount(output, count);
        RgnSteeringSelection.choiceCount(output, (long)count + 1);
        RgnSteeringSelection.maximumConditions(output, selection.maximumConditions());
        return output;
    }

    public MemorySegment guardSelection(SteeringGuard.Selection selection, long work) {
        var nodes =
            guardNodes(selection.branches(), SteeringGuard.Branch::guard, selection.nodes(), work);
        var count = selection.branches().size();
        var choices = RgnSteeringExtendedComposition.allocateArray((long)count + 1, this);
        for (int choice = 0; choice < count; ++choice)
            writeExtendedComposition(RgnSteeringExtendedComposition.asSlice(choices, choice),
                                     selection.branches().get(choice).composition());
        writeExtendedComposition(RgnSteeringExtendedComposition.asSlice(choices, count),
                                 selection.fallback());
        var output = RgnSteeringGuardSelection.allocate(this);
        RgnSteeringGuardSelection.nodes(output, nodes);
        RgnSteeringGuardSelection.choices(output, choices);
        RgnSteeringGuardSelection.nodeCount(output, selection.nodes());
        RgnSteeringGuardSelection.choiceCount(output, (long)count + 1);
        RgnSteeringGuardSelection.maximumConditions(output, selection.limits().maximumConditions());
        RgnSteeringGuardSelection.maximumNodes(output, selection.limits().maximumNodes());
        RgnSteeringGuardSelection.maximumDepth(output, selection.limits().maximumDepth());
        return output;
    }

    /** Shared forest encoding: O(N) wire/time and O(D) pending sibling records.
     * Cached structural counts bound allocation before traversal; no guard is evaluated here.
     */
    public <T> MemorySegment guardNodes(List<T> branches, Function<T, SteeringGuard> expressionOf,
                                        long nodeCount, long work) {
        if (nodeCount > work)
            throw new Failure(Status.WORK_LIMIT, Issue.NONE);
        if (nodeCount > (maximumWireBytes - used) / RgnSteeringGuardNode.sizeof())
            throw new Failure(Status.MEMORY_LIMIT, Issue.NONE);
        var nodes = nodeCount == 0 ? MemorySegment.NULL
                                   : RgnSteeringGuardNode.allocateArray(nodeCount, this);
        var pending = new ArrayDeque<GuardVisit>();
        long root = 0;
        // O(N) conversion and wire bytes. Keep only unvisited siblings, at
        // most O(D) transient Java records for the declared depth D.
        for (var branch : branches) {
            var expression = expressionOf.apply(branch);
            pending.push(new GuardVisit(expression, root, root));
            while (!pending.isEmpty()) {
                var visit = pending.pop();
                var guard = visit.guard();
                var index = visit.index();
                var node = RgnSteeringGuardNode.asSlice(nodes, index);
                RgnSteeringGuardNode.parent(node, visit.parent());
                RgnSteeringGuardNode.end(node, index + guard.nodes());
                RgnSteeringGuardNode.kind(node, switch (guard.kind()) {
                    case PREDICATE -> RgnNative.rgnSteeringGuardPredicate();
                    case ALL -> RgnNative.rgnSteeringGuardAll();
                    case ANY -> RgnNative.rgnSteeringGuardAny();
                    case NOT -> RgnNative.rgnSteeringGuardNot();
                });
                if (guard.predicate() != null) {
                    writeCondition(RgnSteeringGuardNode.predicate(node), guard.predicate());
                } else {
                    if (guard.right() != null) {
                        pending.push(
                            new GuardVisit(guard.right(), index + 1 + guard.left().nodes(), index));
                    }
                    pending.push(new GuardVisit(guard.left(), index + 1, index));
                }
            }
            root += expression.nodes();
        }
        return nodes;
    }

    private record GuardVisit(SteeringGuard guard, long index, long parent) {}

    private static void writeCondition(MemorySegment output, Condition condition) {
        RgnSteeringCondition.support(output, switch (condition.support()) {
            case ANY -> RgnNative.rgnSteeringSupportAny();
            case PRESENT -> RgnNative.rgnSteeringSupportPresent();
            case ABSENT -> RgnNative.rgnSteeringSupportAbsent();
        });
        var maximumSpeed = condition.maximumSpeed();
        if (maximumSpeed.isPresent()) {
            RgnSteeringCondition.hasMaximumSpeed(output, 1);
            RgnSteeringCondition.maximumSpeed(output, maximumSpeed.getAsDouble());
        }
    }

    public MemorySegment extendedComposition(ExtendedComposition value) {
        var output = RgnSteeringExtendedComposition.allocate(this);
        writeExtendedComposition(output, value);
        return output;
    }

    public void writeExtendedComposition(MemorySegment output, ExtendedComposition value) {
        writeComposition(RgnSteeringExtendedComposition.axes(output), value.axes());
        writeKey(RgnSteeringExtendedComposition.linear(output), value.linear(), false);
        if (value.normal() != null) {
            var input = value.normal();
            var normal = RgnSteeringPlaneCorrection.allocate(this);
            writeKey(RgnSteeringPlaneCorrection.strategy(normal), input.strategy(), !recipeKeys);
            GeometryWire.write(RgnSteeringPlaneCorrection.origin(normal), input.origin());
            GeometryWire.write(RgnSteeringPlaneCorrection.normal(normal), input.normal());
            RgnSteeringPlaneCorrection.signedDistance(normal, input.signedDistance());
            writeEpoch(RgnSteeringPlaneCorrection.epoch(normal), input.epoch());
            RgnSteeringExtendedComposition.normal(output, normal);
        }
        if (value.drive() != null) {
            RgnSteeringExtendedComposition.drive(output, drive(value.drive()));
        }
        RgnSteeringExtendedComposition.terminalSpeedLimit(
            output, optionalScalar(value.terminalSpeedLimit()));
        if (value.normalVelocity() != null) {
            var input = value.normalVelocity();
            var normal = RgnSteeringNormalVelocity.allocate(this);
            GeometryWire.write(RgnSteeringNormalVelocity.normal(normal), input.normal());
            RgnSteeringNormalVelocity.signedSpeed(normal, input.signedSpeed());
            writeEpoch(RgnSteeringNormalVelocity.epoch(normal), input.epoch());
            RgnSteeringExtendedComposition.normalVelocity(output, normal);
        }
        if (value.orbit() != null) {
            writeOrbit(output, value.orbit());
        }
        if (value.lead() != null) {
            RgnSteeringExtendedComposition.lead(output, lead(value.lead()));
        }
        switch (value.facingTarget()) {
        case AttitudeTarget attitude ->
            RgnSteeringExtendedComposition.attitudeTarget(
                output, facingObservation(attitude.observation()));
        case AngularVelocityTarget angular -> {
            var rate = RgnSteeringAngularVelocity.allocate(this);
            GeometryWire.write(RgnSteeringAngularVelocity.velocity(rate), angular.velocity());
            writeEpoch(RgnSteeringAngularVelocity.epoch(rate), angular.epoch());
            RgnSteeringExtendedComposition.angularVelocityTarget(output, rate);
        }
        case null -> {
        }
        }
        RgnSteeringExtendedComposition.planeResponseTime(
            output, optionalScalar(value.settings().planeResponseTime()));
        RgnSteeringExtendedComposition.rendezvousResponseTime(
            output, optionalScalar(value.settings().rendezvousResponseTime()));
    }

    private MemorySegment drive(Drive value) {
        var output = RgnSteeringDrive.allocate(this);
        writeKey(RgnSteeringDrive.strategy(output), value.strategy(), !recipeKeys);
        writeEpoch(RgnSteeringDrive.epoch(output), value.epoch());
        var payload = RgnSteeringDrive.value(output);
        RgnSteeringDrive.kind(output, switch (value.target()) {
            case Direction direction -> {
                var selected = RgnSteeringDriveValue.direction(payload);
                GeometryWire.write(RgnSteeringDirection.direction(selected), direction.direction());
                RgnSteeringDirection.speed(selected, direction.speed());
                yield RgnNative.rgnSteeringDriveDirection();
            }
            case Velocity velocity -> {
                GeometryWire.write(RgnSteeringDriveValue.velocity(payload), velocity.velocity());
                yield RgnNative.rgnSteeringDriveVelocity();
            }
            case DirectedAcceleration acceleration -> {
                var selected = RgnSteeringDriveValue.directedAcceleration(payload);
                GeometryWire.write(RgnSteeringDirectedAcceleration.direction(selected),
                                   acceleration.direction());
                RgnSteeringDirectedAcceleration.magnitude(selected, acceleration.magnitude());
                yield RgnNative.rgnSteeringDriveDirectedAcceleration();
            }
            case Acceleration acceleration -> {
                GeometryWire.write(RgnSteeringDriveValue.acceleration(payload),
                                   acceleration.acceleration());
                yield RgnNative.rgnSteeringDriveAcceleration();
            }
            case Brake brake -> {
                RgnSteeringDriveValue.deceleration(payload, brake.deceleration());
                yield RgnNative.rgnSteeringDriveBrake();
            }
            case Coast coast -> RgnNative.rgnSteeringDriveCoast();
        });
        return output;
    }

    private void writeOrbit(MemorySegment output, Orbit value) {
        if (value.planeNormal() != null) {
            RgnSteeringExtendedComposition.linearPlaneNormal(output, vector(value.planeNormal()));
        }
        if (value.radius() != null) {
            var radius = RgnSteeringRadiusProgram.allocate(this);
            writeEpoch(RgnSteeringRadiusProgram.begin(radius), value.radius().begin());
            RgnSteeringRadiusProgram.endTime(radius, value.radius().endTime());
            RgnSteeringRadiusProgram.initialRadius(radius, value.radius().initialRadius());
            RgnSteeringRadiusProgram.finalRadius(radius, value.radius().finalRadius());
            RgnSteeringExtendedComposition.radiusProgram(output, radius);
        }
        if (value.ellipse() != null) {
            var ellipse = RgnSteeringEllipse.allocate(this);
            GeometryWire.write(RgnSteeringEllipse.firstAxis(ellipse), value.ellipse().firstAxis());
            RgnSteeringEllipse.firstRadius(ellipse, value.ellipse().firstRadius());
            RgnSteeringEllipse.secondRadius(ellipse, value.ellipse().secondRadius());
            RgnSteeringExtendedComposition.ellipse(output, ellipse);
        }
        if (value.frame() != null) {
            RgnSteeringExtendedComposition.orbitFrame(output, frame(value.frame()));
        }
    }

    public static Report report(Status status, MemorySegment report, long wireBytes) {
        var configuration = GeometryWire.revision(RgnSteeringReport.configuration(report));
        return new Report(
            status, issue(RgnSteeringReport.issue(report)),
            RgnSteeringReport.hasVelocity(report) == 0
                ? Optional.empty()
                : Optional.of(GeometryWire.point(RgnSteeringReport.velocity(report))),
            RgnSteeringReport.hasAngularVelocity(report) == 0
                ? Optional.empty()
                : Optional.of(GeometryWire.point(RgnSteeringReport.angularVelocity(report))),
            configuration.identity() == 0 ? Optional.empty() : Optional.of(configuration),
            RgnSteeringReport.hasEpoch(report) == 0
                ? Optional.empty()
                : Optional.of(readEpoch(RgnSteeringReport.epoch(report))),
            RgnSteeringReport.work(report), wireBytes,
            RgnSteeringReport.conversionPeakBytes(report),
            RgnSteeringReport.scratchPeakBytes(report));
    }
    private static final Issue[] issues = new Issue[Issue.values().length];
    private static final int[] issueCodes = new int[Issue.values().length];
    static {
        issues[RgnNative.rgnSteeringNoIssue()] = Issue.NONE;
        issues[RgnNative.rgnSteeringInvalidInput()] = Issue.INVALID_INPUT;
        issues[RgnNative.rgnSteeringInvalidSettings()] = Issue.INVALID_SETTINGS;
        issues[RgnNative.rgnSteeringUnknownStrategy()] = Issue.UNKNOWN_STRATEGY;
        issues[RgnNative.rgnSteeringTermLimit()] = Issue.TERM_LIMIT;
        issues[RgnNative.rgnSteeringMissingTargetMotion()] = Issue.MISSING_TARGET_MOTION;
        issues[RgnNative.rgnSteeringStaleTarget()] = Issue.STALE_TARGET;
        issues[RgnNative.rgnSteeringIncompatibleFrame()] = Issue.INCOMPATIBLE_FRAME;
        issues[RgnNative.rgnSteeringIncompatibleInterval()] = Issue.INCOMPATIBLE_INTERVAL;
        issues[RgnNative.rgnSteeringUndefinedDirection()] = Issue.UNDEFINED_DIRECTION;
        issues[RgnNative.rgnSteeringMissingPlane()] = Issue.MISSING_PLANE;
        issues[RgnNative.rgnSteeringMissingFacingObservation()] = Issue.MISSING_FACING_OBSERVATION;
        issues[RgnNative.rgnSteeringStaleFacing()] = Issue.STALE_FACING;
        issues[RgnNative.rgnSteeringIncompatibleAxis()] = Issue.INCOMPATIBLE_AXIS;
        issues[RgnNative.rgnSteeringMissingDisplacement()] = Issue.MISSING_DISPLACEMENT;
        issues[RgnNative.rgnSteeringStaleDisplacement()] = Issue.STALE_DISPLACEMENT;
        issues[RgnNative.rgnSteeringPredictionHorizonExceeded()] =
            Issue.PREDICTION_HORIZON_EXCEEDED;
        issues[RgnNative.rgnSteeringOtherIssue()] = Issue.OTHER;
        issues[RgnNative.rgnSteeringNoInterception()] = Issue.NO_INTERCEPTION;
        issues[RgnNative.rgnSteeringTrailSampleLimit()] = Issue.TRAIL_SAMPLE_LIMIT;
        issues[RgnNative.rgnSteeringDiscontinuousTrail()] = Issue.DISCONTINUOUS_TRAIL;
        issues[RgnNative.rgnSteeringInsufficientTrail()] = Issue.INSUFFICIENT_TRAIL;
        issues[RgnNative.rgnSteeringMissingRegionCandidate()] = Issue.MISSING_REGION_CANDIDATE;
        issues[RgnNative.rgnSteeringMissingFieldSample()] = Issue.MISSING_FIELD_SAMPLE;
        for (int code = 0; code < issues.length; ++code) {
            if (issues[code] == null)
                throw new LinkageError("Incomplete RGN steering issue catalogue");
            issueCodes[issues[code].ordinal()] = code;
        }
    }

    /** O(1) decode and no per-call allocation; O(I) retained slots for I closed issues. */
    public static Issue issue(int code) {
        return code >= 0 && code < issues.length ? issues[code] : Issue.OTHER;
    }

    /** O(1) inverse of the same owned ABI catalogue, never an assumed enum ordinal. */
    public static int issue(Issue issue) { return issueCodes[issue.ordinal()]; }

    public static ExtendedReport readExtended(Status status, MemorySegment output, long wireBytes) {
        return new ExtendedReport(
            SteeringWire.report(status, RgnSteeringExtendedReport.preference(output), wireBytes),
            RgnSteeringExtendedReport.passiveTranslation(output) != 0,
            RgnSteeringExtendedReport.hasTerminalSpeedLimit(output) == 0
                ? OptionalDouble.empty()
                : OptionalDouble.of(RgnSteeringExtendedReport.terminalSpeedLimit(output)));
    }
    public static ExtendedReport composeRecipe(MemorySegment recipe, Input input,
                                               ExtendedComposition observations,
                                               SpringSettings spring) {
        Objects.requireNonNull(observations);
        return withWire(input, (wire, request) -> {
            var output = RgnSteeringExtendedReport.allocate(wire);
            var status = NativeStatus.decode(RgnNative.rgnSteeringRecipeCompose(
                recipe, request, wire.extendedComposition(observations),
                spring == null ? MemorySegment.NULL : wire.springSettings(spring), output));
            return readExtended(status, output, wire.used());
        }, failure -> new ExtendedReport(failure, false, OptionalDouble.empty()), true);
    }
    public interface WireCall<T> {
        T run(SteeringWire wire, MemorySegment input);
    }

    public static <T> T withWire(Input input, WireCall<T> operation,
                                 Function<Report, T> onFailure) {
        return withWire(input, operation, onFailure, false);
    }

    public static <T> T withWire(Input input, WireCall<T> operation, Function<Report, T> onFailure,
                                 boolean recipeKeys) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, input.limits(), recipeKeys);
            try {
                return operation.run(wire, wire.input(input));
            } catch (SteeringWire.Failure failure) {
                return onFailure.apply(refusal(failure.status, failure.issue, wire.used()));
            }
        }
    }

    public static Report refusal(Status status, Issue issue, long wireBytes) {
        return new Report(status, issue, Optional.empty(), Optional.empty(), Optional.empty(),
                          Optional.empty(), 0, wireBytes, 0, 0);
    }
    public static void writeFieldObservation(MemorySegment output, Observed input) {
        MovementWire.write(RgnSteeringFieldObservation.body(output), input.body());
        SteeringWire.writeEpoch(RgnSteeringFieldObservation.epoch(output),
                                input.epoch().steering());
        GeometryWire.write(RgnSteeringFieldObservation.field(output), input.epoch().guide());
    }
}
