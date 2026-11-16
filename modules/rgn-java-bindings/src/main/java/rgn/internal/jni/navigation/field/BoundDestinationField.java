// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.field;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.navigation.context.BoundSampling;
import rgn.internal.jni.navigation.context.RequestWorld;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.support.NativeOwner;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.modes.FieldSteering.Observed;
import rgn.movement.CubicMovement;
import rgn.movement.MovementDescription;
import rgn.movement.MovementWorld;
import rgn.navigation.context.AgentPlanRequest.World;
import rgn.navigation.field.DestinationField;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSampling;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeHost.Classification;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeRequest;
import rgn.navigation.volume.VolumeRequest.Move;
import rgn.support.Revision;
import rgn.support.Status;

/** A confined alias of the native physical field. */
public final class BoundDestinationField extends NativeOwner implements DestinationField {
    private record
        Layout(long ground, long triangle, long move, long volume, long variant, long volumeMove,
               long revision, long table, long lookup, long state, long observation, long follow) {}
    private static final Layout LAYOUT = layout();
    private final Report report;

    private BoundDestinationField(long handle, Report report) {
        super(handle);
        this.report = report;
    }

    public static DestinationField.Build ground(GroundRequest request, Revisions revisions,
                                                GroundHost host, long maximumWireBytes) {
        requireWireLimit(host, maximumWireBytes);
        int triangles = request.mesh().triangles().size();
        int moves = request.moves().size();
        long arrays = triangles * LAYOUT.triangle() + moves * LAYOUT.move();
        var limits = request.limits();
        if (triangles < 0 || moves < 0)
            return rejected(Status.INVALID);
        if (arrays > limits.inputBytes() || moves > limits.movementChoices() ||
            LAYOUT.ground() > maximumWireBytes || arrays > maximumWireBytes - LAYOUT.ground())
            return rejected(Status.MEMORY_LIMIT);
        if ((long)triangles + moves > limits.work())
            return rejected(Status.WORK_LIMIT);
        if (NativeRawQuery.ownerCallActive())
            return rejected(Status.REENTRANT);
        Objects.requireNonNull(request.settings().strategy());
        var sampler = BoundSampling.field(request.world(), host::sample);
        var world = RequestWorld.create(new World(request.world(), request.gravity(), host));
        return groundValue(request, revisions, triangles, moves, sampler, world,
                           LAYOUT.ground() + arrays);
    }

    public static DestinationField.Build volume(VolumeRequest request, Revisions revisions,
                                                VolumeHost host, long maximumWireBytes) {
        requireWireLimit(host, maximumWireBytes);
        int variants = request.variants().size();
        int moves = request.moves().size();
        long arrays = variants * LAYOUT.variant() + moves * LAYOUT.volumeMove();
        var limits = request.limits().preparation();
        if (variants < 0 || moves < 0)
            return rejected(Status.INVALID);
        if (arrays > limits.inputBytes() || moves > limits.movementChoices() ||
            LAYOUT.volume() > maximumWireBytes || arrays > maximumWireBytes - LAYOUT.volume())
            return rejected(Status.MEMORY_LIMIT);
        if ((long)variants + moves > limits.work())
            return rejected(Status.WORK_LIMIT);
        if (NativeRawQuery.ownerCallActive())
            return rejected(Status.REENTRANT);
        Objects.requireNonNull(request.settings().strategy());
        var world = RequestWorld.create(new World(request.world(), request.gravity(), host));
        Classifier classifier =
            (bounds, available) -> classification(host.classify(bounds, available), available);
        return volumeValue(request, revisions, variants, moves, classifier, world,
                           LAYOUT.volume() + arrays);
    }

    private static void requireWireLimit(Object host, long maximumWireBytes) {
        Objects.requireNonNull(host);
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Field wire limit must be nonnegative");
    }

    private static Classification classification(Classification result, long available) {
        if (result.status() == Status.READY)
            Objects.requireNonNull(result.region());
        if (result.work() < 0 || result.work() > available)
            return new Classification(Status.WORK_LIMIT, null, 0);
        return switch (result.status()) {
            case READY, STALE, MISSING_DATA, UNSUPPORTED, WORK_LIMIT -> result;
            default -> new Classification(Status.CALLBACK_FAILURE, null, result.work());
        };
    }

    private static MovementDescription description(CubicMovement movement) {
        return MovementValues.description(movement, OptionalDouble.empty(), false,
                                          Optional.empty());
    }

    private static MovementDescription volumeDescription(Move move) {
        return MovementValues.description(move.movement(),
                                          OptionalDouble.of(move.maximumControlAcceleration()),
                                          false, Optional.empty());
    }

    private static DestinationField.Build rejected(Status status) {
        return new DestinationField.Build(status, Optional.empty(), Optional.empty(), 0,
                                          Optional.empty());
    }

    @Override
    public Report report() {
        checkOpen();
        return report;
    }

    @Override
    public DestinationField share() {
        long address = enter();
        try {
            requireIdle();
            return shareValue(address, report);
        } finally {
            leave();
        }
    }

    @Override
    public Inspection statistics(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative table inspection quota");
        long address = enter();
        try {
            long width = LAYOUT.table();
            if (width > maximumWireBytes)
                return new Inspection(Status.MEMORY_LIMIT, Optional.empty(), 0);
            if (NativeRawQuery.ownerCallActive())
                return new Inspection(Status.REENTRANT, Optional.empty(), width);
            return new Inspection(Status.READY, Optional.of(statisticsValue(address)), width);
        } finally {
            leave();
        }
    }

    @Override
    public Lookup lookup(long state, Revision expectedGraph, ReadLimits limits) {
        long address = enter();
        try {
            long revision = LAYOUT.revision();
            long cap = limits.maximumWireBytes();
            if (cap < revision)
                return new Lookup(Status.MEMORY_LIMIT, Optional.empty(), 0, 0);
            Objects.requireNonNull(expectedGraph);
            if (cap - revision < LAYOUT.lookup())
                return new Lookup(Status.MEMORY_LIMIT, Optional.empty(), 0, revision);
            long width = revision + LAYOUT.lookup();
            if (NativeRawQuery.ownerCallActive())
                return new Lookup(Status.REENTRANT, Optional.empty(), 0, width);
            return lookupValue(address, state, expectedGraph, limits.work(), width);
        } finally {
            leave();
        }
    }

    @Override
    public StateResult state(long state, ReadLimits limits) {
        long address = enter();
        try {
            long width = LAYOUT.state();
            if (limits.maximumWireBytes() < width)
                return new StateResult(Status.MEMORY_LIMIT, Optional.empty(), 0, 0, 0);
            if (NativeRawQuery.ownerCallActive())
                return new StateResult(Status.REENTRANT, Optional.empty(), 0, 0, width);
            return stateValue(address, state, limits.work(), limits.scratchBytes(), width);
        } finally {
            leave();
        }
    }

    @Override
    public Outcome<Drive> follow(long state, Observed location, Observed current, double speed,
                                 ReadLimits limits) {
        long address = enter();
        try {
            long observation = LAYOUT.observation();
            long cap = limits.maximumWireBytes();
            long width = 2 * observation + LAYOUT.follow();
            if (cap < width) {
                long visited = cap < observation       ? 0
                               : cap < 2 * observation ? observation
                                                       : 2 * observation;
                return new Outcome<>(Status.MEMORY_LIMIT, Issue.NONE, Optional.empty(), 0, visited,
                                     0);
            }
            if (NativeRawQuery.ownerCallActive())
                return new Outcome<>(Status.REENTRANT, Issue.NONE, Optional.empty(), 0, width, 0);
            return followValue(address, state, location, current, speed, limits.work(),
                               limits.scratchBytes(), width);
        } finally {
            leave();
        }
    }

    private static void requireIdle() {
        if (NativeRawQuery.ownerCallActive())
            throw new IllegalStateException("Reentrant destination field ownership change");
    }

    @Override
    protected void destroy(long handle) {
        requireIdle();
        closeValue(handle);
    }

    private static native Layout layout();
    private static native DestinationField.Build groundValue(GroundRequest request,
                                                             Revisions revisions, int triangles,
                                                             int moves, GroundSampling sampler,
                                                             MovementWorld world, long wireBytes);
    private static native DestinationField.Build volumeValue(VolumeRequest request,
                                                             Revisions revisions, int variants,
                                                             int moves, Classifier classifier,
                                                             MovementWorld world, long wireBytes);
    private static native BoundDestinationField shareValue(long handle, Report report);
    private static native Statistics statisticsValue(long handle);
    private static native Lookup lookupValue(long handle, long state, Revision revision, long work,
                                             long wireBytes);
    private static native StateResult stateValue(long handle, long state, long work, long scratch,
                                                 long wireBytes);
    private static native Outcome<Drive> followValue(long handle, long state, Observed location,
                                                     Observed current, double speed, long work,
                                                     long scratch, long wireBytes);
    private static native void closeValue(long handle);
}
