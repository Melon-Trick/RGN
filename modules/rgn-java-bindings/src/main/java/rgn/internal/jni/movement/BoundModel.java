// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel;
import rgn.movement.MovementStatus;
import rgn.movement.SampledMovement;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.support.Revision;
import rgn.support.Status;

/** Public model ownership/report policy over the sole native model, never a trace interpreter. */
public sealed class BoundModel
    extends NativeOwner.View implements MovementModel permits BoundModel.Hosted {
    private final NativeModel peer;
    private final Info facts;
    private final boolean ownsCallbacks;
    private boolean retired;
    private BoundModel(NativeModel peer, Info facts, boolean ownsCallbacks) {
        super(peer);
        this.peer = peer;
        this.facts = facts;
        this.ownsCallbacks = ownsCallbacks;
    }
    private static final class Hosted extends BoundModel implements HostMovementModel {
        private final long bytes;
        Hosted(NativeModel peer, Info facts, long bytes) {
            super(peer, facts, true);
            this.bytes = bytes;
        }
        @Override
        public long retainedBytes() {
            return bytes;
        }
    }
    private static boolean reentrant() { return NativeRawQuery.ownerCallActive(); }
    private static PlanningException refusal(Status status) {
        return new PlanningException(new NavigationPlan.Report(status, 0, 0, 0, 0), null);
    }
    /** Resolver-only Java owner reference; readPeer/native entry still checks the
     * actual owner's role, thread, closed/engaged state before any C++ access. */
    NativeModel ownerValue() { return peer; }
    public NativeModel nativeValue() {
        enter();
        leave();
        if (reentrant())
            throw refusal(Status.REENTRANT);
        return peer;
    }
    private static Build failed(Status status, long required) {
        return new Build(
            status, new Info(new Revision(0, 0), MovementStatus.UNAVAILABLE, 0, 0, required, 0),
            Optional.empty());
    }
    /** Adopt a catalogue capture without sharing/cloning its already-owned model.
     * O(1) public report/proxy state; native payload, quota and lifetime stay on
     * the same peer. A failed Java publication retires that captured peer. */
    public static Build adopt(Build built) {
        Objects.requireNonNull(built);
        boolean published = false;
        try {
            var result = new Build(built.status(), built.info(), built.model().map(value -> {
                if (!(value instanceof NativeModel peer))
                    throw new IllegalArgumentException("Adopt an unwrapped JNI model capture");
                peer.checkOpen();
                return (MovementModel) new BoundModel(peer, built.info(), false);
            }));
            published = true;
            return result;
        } finally {
            if (!published)
                built.model().ifPresent(MovementModel::close);
        }
    }
    public static Build sampled(Revision world, long body, SampledMovement trace, Limits limits) {
        Objects.requireNonNull(world);
        Objects.requireNonNull(trace);
        Objects.requireNonNull(limits);
        if (reentrant())
            return failed(Status.REENTRANT, 0);
        var controls = NativeModel.controls();
        if (limits.maximumHandleBytes() < controls.peerBytes())
            return failed(Status.MEMORY_LIMIT, controls.peerBytes());
        long footprint, totalBytes;
        try {
            // N fixed steps: O(1) preflight metadata, O(1) auxiliary state.
            // The native converter/trace owner perform O(N) conversion/copy under
            // their independent caps. Host list metadata and VM/allocator costs excluded.
            footprint =
                Math.addExact(controls.sampledBytes(),
                              Math.multiplyExact((long)trace.steps().size(), controls.stepBytes()));
            totalBytes = Math.addExact(controls.peerBytes(), trace.maximumBytes());
        } catch (ArithmeticException overflow) {
            return failed(Status.MEMORY_LIMIT, controls.peerBytes());
        }
        if (footprint > limits.maximumWireBytes())
            return failed(Status.MEMORY_LIMIT, controls.peerBytes());
        var built = NativeModel.sampled(
            world, body, trace,
            new NativeModel.CreationLimits(totalBytes, limits.maximumHandleBytes(),
                                           limits.conversionBytes(), limits.work()));
        boolean published = false;
        try {
            var info = built.info();
            var facts = new Info(info.model(), info.detail(), info.work(),
                                 info.conversionPeakBytes(), info.handleBytes(), footprint);
            var result =
                new Build(built.status(), facts,
                          built.model().map(
                              v -> (MovementModel) new BoundModel((NativeModel)v, facts, false)));
            published = true;
            return result;
        } finally {
            if (!published)
                built.model().ifPresent(MovementModel::close);
        }
    }
    public static HostMovementModel hosted(Revision revision, boolean passive, long maximumBytes,
                                           HostMovementModel.Callbacks callbacks,
                                           HostMovementModel.Capabilities capabilities) {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(callbacks);
        Objects.requireNonNull(capabilities);
        if (maximumBytes < 0)
            throw new IllegalArgumentException("Negative native model cap");
        if (reentrant())
            throw refusal(Status.REENTRANT);
        var model = NativeModel.hosted(revision, passive, maximumBytes, callbacks, capabilities);
        boolean published = false;
        try {
            var result = new Hosted((NativeModel)model, model.info(), model.retainedBytes());
            published = true;
            return result;
        } finally {
            if (!published)
                model.close();
        }
    }
    @Override
    public final Info info() {
        return facts;
    }
    @Override
    public final void close() {
        if (retired) {
            peer.close();
            return;
        }
        var owner = nativeValue();
        if (ownsCallbacks && owner.captured())
            throw refusal(Status.AUTHORITY_UNRESOLVED);
        owner.close();
        retired = true;
    }
}
