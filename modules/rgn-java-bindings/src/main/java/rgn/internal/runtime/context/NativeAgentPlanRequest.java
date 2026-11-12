// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.context;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.ref.Reference;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnNavigationStopConnector;
import rgn.internal.ffm.RgnNavigationStopSetupLimits;
import rgn.internal.ffm.RgnNavigationStopSetupReport;
import rgn.internal.runtime.navigation.NativeNavigationStop;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.movement.Observation;
import rgn.navigation.execution.NavigationStop;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnAgentWorldInput;
import rgn.internal.ffm.RgnAgentWorldBindings;
import rgn.internal.ffm.RgnSnapshotPoseHost;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSessionRevisions;
import rgn.internal.ffm.RgnState;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.profile.ProfileAccess;
import rgn.internal.runtime.session.NativeNavigationSession;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.context.SourceCompositionWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.movement.State;
import rgn.movement.HostMovementModel;
import rgn.navigation.NavigationPlan;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationSourceComposition.Domain;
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
    private List<HostMovementModel> profileRoots = List.of();
    private List<HostMovementModel> connectorRoots = List.of();
    // A plan pins its own snapshots even when the request adopts another profile
    // or connector later. O(1) refs per open, no repeated O(H) table copy; model
    // capsules and VM costs are separate. The request keeps existing world scopes.
    private record Inputs(NativeAgentPlanRequest request, List<HostMovementModel> context,
                          List<HostMovementModel> profile, List<HostMovementModel> connector) {}
    private Inputs inputs() {
        return new Inputs(this, context.modelRoots(), profileRoots, connectorRoots);
    }
    private boolean busy;
    private Optional<NavigationStop.SetupReport> stopSetup = Optional.empty();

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
            profileRoots = access.modelRoots();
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
            var bindings = RgnAgentWorldBindings.allocate(wire);
            RgnAgentWorldBindings.world(bindings, input);
            if (world.following().isPresent())
                RgnAgentWorldBindings.following(
                    bindings, OrientedFollowingWire.writeBinding(wire, staged, callbacks,
                                                                 world.following().orElseThrow()));
            if (world.snapshotPose().isPresent()) {
                var pose = RgnSnapshotPoseHost.allocate(wire);
                OrientedFollowingWire.writeSnapshotPose(pose, staged, callbacks,
                                                        world.snapshotPose().orElseThrow());
                RgnAgentWorldBindings.snapshotPose(bindings, pose);
            }
            var status = NativeStatus.decode(RgnNative.rgnAgentRequestBindWorld(
                handle,
                snapshot ? RgnNative.rgnAgentPlanningWorld() : RgnNative.rgnAgentCurrentWorld(),
                bindings));
            NativeNavigationContext.check(status, callbacks);
            // Fixed descriptors/roles: O(1) encoding and scopes. Old+new coexist for
            // the replaced role; the other world is retained. No scope history or
            // GC retirement. Payload covers setup records; Binding separately caps
            // callback buffers. Fixed JDK stub/arena/native controls are excluded.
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
    private AgentPlanRequest endpoint(State state, boolean goal, Domain domain) {
        Objects.requireNonNull(state);
        enter();
        try (var call = Arena.ofConfined()) {
            var wire = new Payload(call, limits.maximumWireBytes());
            var input = RgnState.allocate(wire);
            GeometryWire.write(input, state);
            int status;
            if (domain == null) {
                status = goal ? RgnNative.rgnAgentRequestGoal(handle, input)
                              : RgnNative.rgnAgentRequestFrom(handle, input);
            } else {
                int tag = SourceCompositionWire.domain(domain);
                status = goal ? RgnNative.rgnAgentRequestGoalDomain(handle, tag, input)
                              : RgnNative.rgnAgentRequestFromDomain(handle, tag, input);
            }
            NativeNavigationContext.check(NativeStatus.decode(status), callbacks);
            return this;
        } finally {
            leave();
        }
    }
    @Override
    public AgentPlanRequest from(State state) {
        return endpoint(state, false, null);
    }
    @Override
    public AgentPlanRequest goal(State state) {
        return endpoint(state, true, null);
    }
    @Override
    public AgentPlanRequest from(Domain domain, State state) {
        return endpoint(state, false, Objects.requireNonNull(domain));
    }
    @Override
    public AgentPlanRequest goal(Domain domain, State state) {
        return endpoint(state, true, Objects.requireNonNull(domain));
    }
    @Override
    public AgentPlanRequest afterStop(Optional<NavigationStop> proof, Observation observed,
                                      Optional<NavigationStop.Connector> connector,
                                      NavigationStop.SetupLimits setup) {
        Objects.requireNonNull(proof);
        Objects.requireNonNull(observed);
        Objects.requireNonNull(connector);
        Objects.requireNonNull(setup);
        enter();
        try (var borrowed =
                 proof.isEmpty() ? null : NativeNavigationStop.borrow(proof.orElseThrow());
             var profile = connector.isEmpty()
                               ? null
                               : ProfileAccess.borrow(connector.orElseThrow().profile());
             var call = Arena.ofConfined()) {
            var wire = new Payload(call, limits.maximumWireBytes());
            var input = RgnObservation.allocate(wire);
            ExecutionWire.write(input, observed);
            var caps = RgnNavigationStopSetupLimits.allocate(wire);
            RgnNavigationStopSetupLimits.work(caps, setup.maximumWork());
            RgnNavigationStopSetupLimits.maximumKeyBytes(caps, setup.maximumKeyBytes());
            var report = RgnNavigationStopSetupReport.allocate(wire);
            var model = MemorySegment.NULL;
            if (connector.isPresent()) {
                var selected = connector.orElseThrow();
                model = RgnNavigationStopConnector.allocate(wire);
                RgnNavigationStopConnector.profile(model, profile.handle());
                RgnNavigationStopConnector.duration(model, selected.duration());
                // K UTF-8 bytes: O(K) validation before encoding, no temporary
                // key array. The UTF-16 lower bound refuses before any scan;
                // aggregate wire and native key caps stay independent. JDK
                // encoder/VM controls and native lookup have separate costs.
                long remaining = limits.maximumWireBytes() - wire.used();
                if (selected.movement().length() > Math.min(setup.maximumKeyBytes(), remaining))
                    throw BindingFailures.inputLimit();
                long keyBytes = SteeringWire.keyBytes(selected.movement(), Long.MAX_VALUE);
                if (keyBytes > setup.maximumKeyBytes() || keyBytes > remaining)
                    throw BindingFailures.inputLimit();
                new SteeringWire(wire, limits.maximumWireBytes(), setup.maximumKeyBytes())
                    .writeProfileKey(RgnNavigationStopConnector.movement(model),
                                     selected.movement());
            }
            var status = NativeStatus.decode(RgnNative.rgnAgentRequestAfterStop(
                handle, borrowed == null ? MemorySegment.NULL : borrowed.handle(), input, model,
                caps, report));
            long used = status == Status.REENTRANT ? 0 : RgnNavigationStopSetupReport.work(report);
            stopSetup = Optional.of(new NavigationStop.SetupReport(status, used, wire.used()));
            if (status != Status.READY)
                throw new NavigationPlan.PlanningException(
                    new NavigationPlan.Report(status, used, 0, 0, 0), callbacks.failure());
            connectorRoots = profile == null ? List.of() : profile.modelRoots();
            return this;
        } catch (SteeringWire.Failure failure) {
            throw NativeNavigationContext.failure(failure.status, callbacks);
        } finally {
            leave();
        }
    }
    @Override
    public Optional<NavigationStop.SetupReport> stopSetupReport() {
        owner();
        return stopSetup;
    }
    @Override
    public NavigationPlan open(Revision revision, long maximumWork) {
        Objects.requireNonNull(revision);
        if (maximumWork < 0)
            throw new IllegalArgumentException("Negative planning work grant");
        enter();
        try (var search = context.borrowRegistries()) {
            // One diagnostic per open, retained by this plan's callback owner.
            // O(1) roots; no registry/table copy. Native/VM/host costs are separate.
            var planCallbacks =
                search == null
                    ? callbacks
                    : new HostCallbacks(callbacks, search.bindings().diagnostic()::failure);
            return NativePlan.open(false, inputs(), planCallbacks, search,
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
        try (var search = context.borrowRegistries()) {
            var planCallbacks =
                search == null
                    ? callbacks
                    : new HostCallbacks(callbacks, search.bindings().diagnostic()::failure);
            return NativeNavigationSession.open(
                inputs(), planCallbacks, search, changedStates, NativeNavigationSession::new,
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
            profileRoots = List.of();
            connectorRoots = List.of();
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
