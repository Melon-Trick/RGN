// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementWorld;
import rgn.movement.preparation.PreparedMovement;
import rgn.support.Status;

/** Public candidate contract over the sole NativePrepared owner, never an execution authority. */
public final class BoundPrepared implements PreparedMovement {
    private final NativePrepared peer;
    private final PreparedControls controls;
    private BoundPrepared(NativePrepared peer, PreparedControls controls) {
        this.peer = peer;
        this.controls = controls;
    }
    private static Report refused(Status status, long required) {
        return new Report(status, MovementStatus.UNAVAILABLE, MovementRefusal.NONE,
                          Optional.empty(), Optional.empty(), new Statistics(0, 0), required, 0);
    }
    private static Report copied(Report value, long bytes) {
        return new Report(value.status(), value.detail(), value.refusal(), value.candidate(),
                          value.bodyCheck(), value.statistics(), value.handleBytes(), bytes);
    }
    public static Result prepare(Request request, MovementWorld world) {
        Objects.requireNonNull(request);
        Objects.requireNonNull(world);
        if (NativeRawQuery.ownerCallActive())
            return new Result(refused(Status.REENTRANT, 0), Optional.empty(), Optional.empty());
        var controls = NativePrepared.controls();
        var limits = request.limits();
        // O(1) logical input/result admission before world/model callbacks or owner
        // publication. This is neither VM allocation accounting nor native PMR.
        if (limits.maximumHandleBytes() < controls.peerBytes() ||
            limits.maximumWireBytes() < controls.inputBytes() ||
            limits.maximumCallbackWireBytes() < controls.callbackBytes())
            return new Result(refused(Status.MEMORY_LIMIT, controls.peerBytes()), Optional.empty(),
                              Optional.empty());
        var built =
            NativePrepared.prepare(request.model(), request.movement(), request.checks(),
                                   new NativePrepared.Limits(limits.maximumHandleBytes(),
                                                             limits.scratchBytes(), limits.work()),
                                   world);
        boolean published = false;
        try {
            var value = built.prepared().map(
                v -> (PreparedMovement) new BoundPrepared((NativePrepared)v, controls));
            var result =
                new Result(copied(built.report(), controls.inputBytes()), value, built.cause());
            published = true;
            return result;
        } finally {
            if (!published)
                built.prepared().ifPresent(PreparedMovement::close);
        }
    }
    private void checkOpen() {
        rejectReentrance();
        peer.checkOpen();
    }
    private static void rejectReentrance() {
        if (NativeRawQuery.ownerCallActive())
            throw new PreparedException(Status.REENTRANT);
    }
    @Override
    public Report inspect(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative result quota");
        checkOpen();
        if (maximumWireBytes < controls.reportBytes())
            throw new PreparedException(Status.MEMORY_LIMIT);
        return copied(peer.inspect(maximumWireBytes), controls.reportBytes());
    }
    @Override
    public Sampling sample(double elapsed, SamplingLimits limits) {
        Objects.requireNonNull(limits);
        checkOpen();
        if (limits.maximumWireBytes() < controls.samplingBytes())
            return new Sampling(Status.MEMORY_LIMIT, MovementStatus.UNAVAILABLE, Optional.empty(),
                                new Statistics(0, 0), 0, Optional.empty());
        var result = peer.sample(elapsed, limits);
        return new Sampling(result.status(), result.detail(), result.sample(), result.statistics(),
                            controls.samplingBytes(), result.cause());
    }
    @Override
    public void close() {
        rejectReentrance();
        peer.close();
    }
}
