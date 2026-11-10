// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.context;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.ref.Reference;
import java.util.Objects;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnAgentWorldInput;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSessionRevisions;
import rgn.internal.ffm.RgnState;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.profile.ProfileAccess;
import rgn.internal.runtime.session.NativeNavigationSession;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;

/** Native request owner; only its two current world callback scopes are retained. */
public final class NativeAgentPlanRequest implements AgentPlanRequest {
    private final Thread owner = Thread.currentThread();
    private final NativeNavigationContext context;
    private final Limits limits;
    private final HostCallbacks callbacks;
    private MemorySegment handle;
    private Arena current, planning;
    private long changedStates;
    private boolean busy;

    NativeAgentPlanRequest(NativeNavigationContext context, MemorySegment handle, Limits limits) {
        this.context = context;
        this.handle = handle;
        this.limits = limits;
        callbacks = new HostCallbacks(context.callbacks());
    }
    private void owner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("RGN request belongs to another thread");
    }
    private void enter() {
        owner();
        if (handle.equals(MemorySegment.NULL))
            throw new IllegalStateException("RGN request is closed");
        if (busy)
            throw NativeNavigationContext.failure(Status.REENTRANT, callbacks);
        context.requireOpen();
        callbacks.clearFailure();
        busy = true;
    }
    private void leave() {
        Reference.reachabilityFence(this);
        busy = false;
    }
    @Override
    public AgentPlanRequest usingProfile(NavigationProfile profile) {
        Objects.requireNonNull(profile);
        enter();
        try (var access = ProfileAccess.borrow(profile)) {
            NativeNavigationContext.check(
                NativeStatus.decode(RgnNative.rgnAgentRequestUsingProfile(handle, access.handle())),
                callbacks);
            changedStates = access.changedStates();
            return this;
        } finally {
            leave();
        }
    }
    private AgentPlanRequest world(World world, boolean snapshot) {
        Objects.requireNonNull(world);
        enter();
        Arena staged = null;
        try (var call = Arena.ofConfined()) {
            var wire = new Payload(call, limits.maximumWireBytes());
            var input = RgnAgentWorldInput.allocate(wire);
            staged = Arena.ofConfined();
            var validator = callbacks.validator(world.validator(), staged);
            ContextWire.world(input, world, validator);
            var status =
                NativeStatus.decode(snapshot ? RgnNative.rgnAgentRequestPlanning(handle, input)
                                             : RgnNative.rgnAgentRequestIn(handle, input));
            NativeNavigationContext.check(status, callbacks);
            // O(1) scopes, at most old+new during publication. No history list or GC
            // retirement. Fixed JDK stub/arena metadata is outside the wire payload.
            var previous = snapshot ? planning : current;
            if (snapshot)
                planning = staged;
            else
                current = staged;
            staged = null;
            if (previous != null)
                previous.close();
            return this;
        } finally {
            if (staged != null)
                staged.close();
            leave();
        }
    }
    @Override
    public AgentPlanRequest in(World world) {
        return world(world, false);
    }
    @Override
    public AgentPlanRequest planning(World world) {
        return world(world, true);
    }
    private AgentPlanRequest endpoint(State state, boolean goal) {
        Objects.requireNonNull(state);
        enter();
        try (var call = Arena.ofConfined()) {
            var wire = new Payload(call, limits.maximumWireBytes());
            var input = RgnState.allocate(wire);
            GeometryWire.write(input, state);
            NativeNavigationContext.check(
                NativeStatus.decode(goal ? RgnNative.rgnAgentRequestGoal(handle, input)
                                         : RgnNative.rgnAgentRequestFrom(handle, input)),
                callbacks);
            return this;
        } finally {
            leave();
        }
    }
    @Override
    public AgentPlanRequest from(State state) {
        return endpoint(state, false);
    }
    @Override
    public AgentPlanRequest goal(State state) {
        return endpoint(state, true);
    }
    @Override
    public NavigationPlan open(Revision revision, long maximumWork) {
        Objects.requireNonNull(revision);
        if (maximumWork < 0)
            throw new IllegalArgumentException("Negative planning work grant");
        enter();
        try {
            return NativePlan.open(false, this, callbacks,
                                   (call, lifetime, callback, output, report) -> {
                                       var wire = new Payload(call, limits.maximumWireBytes());
                                       var request = RgnRevision.allocate(wire);
                                       GeometryWire.write(request, revision);
                                       return RgnNative.rgnAgentRequestOpen(
                                           handle, request, maximumWork, output, report);
                                   });
        } finally {
            leave();
        }
    }
    @Override
    public NavigationSession openSession(SessionRevisions revisions, long maximumWork) {
        Objects.requireNonNull(revisions);
        if (maximumWork < 0)
            throw new IllegalArgumentException("Negative planning work grant");
        enter();
        try {
            return NativeNavigationSession.open(
                this, callbacks, changedStates, NativeNavigationSession::new,
                (call, lifetime, snapshot, callback, output, report) -> {
                    var wire = new Payload(call, limits.maximumWireBytes());
                    var versions = RgnSessionRevisions.allocate(wire);
                    GeometryWire.write(RgnSessionRevisions.source(versions), revisions.source());
                    GeometryWire.write(RgnSessionRevisions.graph(versions), revisions.graph());
                    var request = RgnRevision.allocate(wire);
                    GeometryWire.write(request, revisions.request());
                    return RgnNative.rgnAgentRequestOpenSession(handle, versions, request,
                                                                maximumWork, output, report);
                });
        } finally {
            leave();
        }
    }
    @Override
    public void close() {
        owner();
        if (handle.equals(MemorySegment.NULL))
            return;
        enter();
        try {
            NativeNavigationContext.check(
                NativeStatus.decode(RgnNative.rgnAgentRequestDestroy(handle)), callbacks);
            handle = MemorySegment.NULL;
            if (current != null) {
                current.close();
                current = null;
            }
            if (planning != null) {
                planning.close();
                planning = null;
            }
        } finally {
            leave();
        }
    }
}
