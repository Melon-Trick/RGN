// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.preparation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.internal.ffm.RgnMovementWorldHost;
import rgn.internal.ffm.RgnMovementPreparationInput;
import rgn.internal.ffm.RgnMovementPreparationReport;
import rgn.internal.ffm.RgnMovementSamplingReport;
import rgn.internal.ffm.RgnMovementCheck;
import rgn.internal.ffm.RgnSnapshotPoseHost;
import rgn.internal.ffm.RgnReadMovementWorld;
import rgn.internal.ffm.RgnValidateMovement;
import rgn.internal.ffm.RgnHostMovementCandidate;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.movement.TrajectoryCall;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.movement.MovementWorld;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.movement.preparation.PreparedMovement;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Status;

/** Fixed value conversion and host adapters. No motion or validation algorithm. */
public final class PreparedMovementWire {
    private PreparedMovementWire() {}
    public static MemorySegment input(Payload wire, PreparedMovement.Request request,
                                      MemorySegment model) {
        var output = RgnMovementPreparationInput.allocate(wire);
        RgnMovementPreparationInput.model(output, model);
        MovementWire.writeRequest(RgnMovementPreparationInput.request(output), request.movement());
        RgnMovementPreparationInput.positionError(output, request.checks().positionError());
        RgnMovementPreparationInput.velocityError(output, request.checks().velocityError());
        var limits = request.limits();
        RgnMovementPreparationInput.work(output, limits.work());
        RgnMovementPreparationInput.scratchBytes(output, limits.scratchBytes());
        RgnMovementPreparationInput.maximumHandleBytes(output, limits.maximumHandleBytes());
        return output;
    }
    public static MemorySegment world(Payload wire, Arena lifetime, HostCallbacks callbacks,
                                      MovementWorld world, PoseSampler pose,
                                      long maximumCallbackWireBytes) {
        var output = RgnMovementWorldHost.allocate(wire);
        RgnMovementWorldHost.read(output, RgnReadMovementWorld.allocate((user, source, gravity) -> {
            callbacks.enterCallback();
            try {
                if (maximumCallbackWireBytes < RgnRevision.sizeof() + RgnVec3.sizeof())
                    throw new SearchException(Status.MEMORY_LIMIT);
                var value = world.metadata();
                // O(1) borrowed stack outputs, no retained metadata slot/growth.
                // The host/VM owns its records; no native pointer escapes this stub.
                GeometryWire.write(source.reinterpret(RgnRevision.sizeof()), value.source());
                GeometryWire.write(gravity.reinterpret(RgnVec3.sizeof()), value.gravity());
                return NativeStatus.encode(Status.READY);
            } catch (SearchException error) {
                callbacks.failed(error);
                return NativeStatus.encode(error.status());
            } catch (Throwable error) {
                return callbacks.failed(error);
            } finally {
                callbacks.leaveCallback();
            }
        }, lifetime));
        RgnMovementWorldHost.validate(
            output, RgnValidateMovement.allocate((user, token, candidate, check) -> {
                callbacks.enterCallback();
                try (var call = new TrajectoryCall(token, maximumCallbackWireBytes)) {
                    var copied = MovementWire.candidate(
                        call.view(candidate, RgnHostMovementCandidate.sizeof()));
                    var result = world.validate(copied, call.view());
                    MovementWire.writeCheck(call.view(check, RgnMovementCheck.sizeof()), result);
                    return call.finish(NativeStatus.encode(Status.READY));
                } catch (SearchException error) {
                    callbacks.failed(error);
                    return NativeStatus.encode(error.status());
                } catch (Throwable error) {
                    return callbacks.failed(error);
                } finally {
                    callbacks.leaveCallback();
                }
            }, lifetime));
        if (pose != null) {
            var descriptor = RgnSnapshotPoseHost.allocate(wire);
            OrientedFollowingWire.writeSnapshotPose(descriptor, lifetime, callbacks, pose);
            RgnMovementWorldHost.pose(output, descriptor);
        }
        return output;
    }
    private static boolean flag(int value) {
        if (value != 0 && value != 1)
            throw new LinkageError("Invalid candidate presence");
        return value != 0;
    }
    public static PreparedMovement.Report report(Status status, MemorySegment value,
                                                 long wireBytes) {
        boolean present = flag(RgnMovementPreparationReport.hasCandidate(value));
        if (present != (status == Status.READY))
            throw new LinkageError("Invalid preparation result");
        return new PreparedMovement.Report(
            status, MovementWire.movementStatus(RgnMovementPreparationReport.detail(value)),
            MovementWire.movementRefusal(RgnMovementPreparationReport.refusal(value)),
            present
                ? Optional.of(MovementWire.candidate(RgnMovementPreparationReport.candidate(value)))
                : Optional.empty(),
            MovementWire.bodyCheck(RgnMovementPreparationReport.bodyCheck(value)),
            new PreparedMovement.Statistics(RgnMovementPreparationReport.work(value),
                                            RgnMovementPreparationReport.peakBytes(value)),
            RgnMovementPreparationReport.handleBytes(value), wireBytes);
    }
    public static PreparedMovement.Sampling sampling(Status status, MemorySegment value,
                                                     long wireBytes, Throwable cause) {
        boolean present = flag(RgnMovementSamplingReport.hasSample(value));
        if (present != (status == Status.READY))
            throw new LinkageError("Invalid sampling result");
        return new PreparedMovement.Sampling(
            status, MovementWire.movementStatus(RgnMovementSamplingReport.detail(value)),
            present ? Optional.of(MovementWire.sample(RgnMovementSamplingReport.sample(value)))
                    : Optional.empty(),
            new PreparedMovement.Statistics(RgnMovementSamplingReport.work(value),
                                            RgnMovementSamplingReport.peakBytes(value)),
            wireBytes, Optional.ofNullable(cause));
    }
}
