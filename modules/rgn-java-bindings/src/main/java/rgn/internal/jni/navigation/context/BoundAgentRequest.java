// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.Supplier;
import rgn.internal.jni.navigation.execution.BoundStop;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.navigation.session.BoundSession;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.DestinationRanking;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.NavigationStop;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.mixed.MixedSession;
import rgn.support.Revision;
import rgn.support.Status;

/** Fluent public request over one captured native request; never an execution authority. */
public final class BoundAgentRequest implements AgentPlanRequest {
    private final NativeAgentRequest peer;
    private final Limits limits;
    private final RequestControls controls;
    private RequestWorld live, snapshot;
    private enum SessionView { GENERIC, GROUND, MIXED }
    private BoundAgentRequest(NativeAgentRequest peer, Limits limits, RequestControls controls) {
        this.peer = peer;
        this.limits = limits;
        this.controls = controls;
    }
    static <T> T call(Supplier<T> operation) {
        if (NativeRawQuery.ownerCallActive())
            throw failure(Status.REENTRANT, 0, null);
        try {
            return operation.get();
        } catch (WrongThreadException error) {
            throw failure(Status.WRONG_THREAD, 0, error);
        }
    }
    static PlanningException failure(Status status, long work, Throwable cause) {
        return new PlanningException(new NavigationPlan.Report(status, work, 0, 0, 0), cause);
    }
    public static BoundAgentRequest create(NativeContext context, long body, Limits limits) {
        Objects.requireNonNull(context);
        Objects.requireNonNull(limits);
        return call(() -> {
            var controls = NativeAgentRequest.controls();
            var built = context.agent(body, controls.peerBytes());
            if (built.request().isEmpty())
                throw failure(built.status(), 0, null);
            var request = built.request().orElseThrow();
            boolean published = false;
            try {
                var value = new BoundAgentRequest(request, limits, controls);
                published = true;
                return value;
            } finally {
                if (!published)
                    request.close();
            }
        });
    }
    private void input(long bytes) {
        peer.checkOpen();
        if (bytes > limits.maximumWireBytes())
            throw failure(Status.MEMORY_LIMIT, 0, null);
    }
    /** Internal composition uses the same native snapshot pending the global profile factory cutover. */
    public BoundAgentRequest usingProfile(NativeProfile profile) {
        return call(() -> {
            peer.usingProfile(Objects.requireNonNull(profile));
            return this;
        });
    }
    @Override
    public BoundAgentRequest usingProfile(NavigationProfile profile) {
        return call(() -> usingProfile(NativeProfile.nativeValue(profile)));
    }
    private BoundAgentRequest world(World world, boolean planning) {
        Objects.requireNonNull(world);
        return call(() -> {
            input(controls.worldBytes());
            var following = world.following().orElse(null);
            if (following != null && !RequestWorld.followingWithin(following, false, controls))
                throw failure(Status.MEMORY_LIMIT, 0, null);
            var captured = RequestWorld.create(world);
            if (planning) {
                peer.planning(captured);
                snapshot = captured;
            } else {
                peer.in(captured);
                live = captured;
            }
            // O(1) replacement of the exact captured instance, not a callback history.
            // Open plans/sessions retain their own native snapshots. VM/host storage is separate.
            return this;
        });
    }
    @Override
    public BoundAgentRequest in(World world) {
        return world(world, false);
    }
    @Override
    public BoundAgentRequest planning(World world) {
        return world(world, true);
    }
    private BoundAgentRequest endpoint(State state, Optional<Domain> domain, boolean goal) {
        Objects.requireNonNull(state);
        return call(() -> {
            input(controls.stateBytes());
            if (domain.isEmpty()) {
                if (goal)
                    peer.goal(state);
                else
                    peer.from(state);
            } else {
                var selected = switch (domain.orElseThrow()) {
                    case GROUND -> NativeAgentRequest.Domain.GROUND;
                    case VOLUME -> NativeAgentRequest.Domain.VOLUME;
                };
                if (goal)
                    peer.goal(selected, state);
                else
                    peer.from(selected, state);
            }
            return this;
        });
    }
    @Override
    public BoundAgentRequest from(State state) {
        return endpoint(state, Optional.empty(), false);
    }
    @Override
    public BoundAgentRequest goal(State state) {
        return endpoint(state, Optional.empty(), true);
    }
    @Override
    public BoundAgentRequest from(Domain domain, State state) {
        return endpoint(state, Optional.of(domain), false);
    }
    @Override
    public BoundAgentRequest goal(Domain domain, State state) {
        return endpoint(state, Optional.of(domain), true);
    }
    public BoundAgentRequest
    afterStopWithProfile(Optional<NavigationStop> proof, Observation observed,
                         Optional<NativeAgentRequest.ProfileConnector> connector,
                         NavigationStop.SetupLimits setup) {
        return configureStop(proof, observed, connector, setup, false);
    }
    private BoundAgentRequest configureStop(Optional<NavigationStop> proof, Observation observed,
                                            Optional<NativeAgentRequest.ProfileConnector> connector,
                                            NavigationStop.SetupLimits setup, boolean resume) {
        Objects.requireNonNull(proof);
        Objects.requireNonNull(observed);
        Objects.requireNonNull(connector);
        Objects.requireNonNull(setup);
        return call(() -> {
            var report = peer.configureStop(proof.map(BoundStop::nativeProof), observed, connector,
                                            setup, limits.maximumWireBytes(), resume);
            if (report.status() != Status.READY)
                throw failure(report.status(), report.work(), null);
            return this;
        });
    }
    @Override
    public BoundAgentRequest afterStop(Optional<NavigationStop> proof, Observation observed,
                                       Optional<NavigationStop.Connector> connector,
                                       NavigationStop.SetupLimits setup) {
        return call(() -> configureStop(proof, observed, profileConnector(connector), setup, false));
    }
    @Override
    public BoundAgentRequest resume(Optional<NavigationStop> proof, Observation observed,
                                    Optional<NavigationStop.Connector> connector,
                                    NavigationStop.SetupLimits setup) {
        return call(() -> configureStop(proof, observed, profileConnector(connector), setup, true));
    }
    private static Optional<NativeAgentRequest.ProfileConnector>
    profileConnector(Optional<NavigationStop.Connector> connector) {
        return Objects.requireNonNull(connector).map(value -> new NativeAgentRequest.ProfileConnector(
            NativeProfile.nativeValue(value.profile()), value.movement(), value.duration()));
    }
    @Override
    public Optional<NavigationStop.SetupReport> stopSetupReport() {
        return call(peer::stopSetupReport);
    }
    @Override
    public NavigationPlan open(Revision revision, long maximumWork) {
        return open(revision, maximumWork, 0);
    }
    public NavigationPlan open(Revision revision, long maximumWork, long consumedWork) {
        return open(revision, maximumWork, consumedWork, false);
    }
    public NavigationPlan openStandalone(Revision revision, long maximumWork, long consumedWork) {
        return open(revision, maximumWork, consumedWork, true);
    }
    private NavigationPlan open(Revision revision, long maximumWork, long consumedWork,
                                boolean standalone) {
        Objects.requireNonNull(revision);
        return call(() -> {
            input(controls.revisionBytes());
            var built =
                peer.open(revision, new NativePlan.Limits(maximumWork, limits.maximumPlanBytes(),
                                                          controls.planBytes(), consumedWork));
            return BoundPlan.adoptBuild(built, standalone);
        });
    }
    @Override
    public DestinationRanking rank(Revision revision, List<DestinationRanking.Candidate> candidates,
                                   long maximumWork) {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(candidates);
        if (maximumWork < 0)
            throw new IllegalArgumentException("Negative ranking work limit");
        return call(() -> {
            input(controls.revisionBytes());
            int count = candidates.size();
            if (count > (limits.maximumWireBytes() - controls.revisionBytes()) /
                            controls.destinationBytes())
                throw failure(Status.MEMORY_LIMIT, 0, null);
            if (count > maximumWork)
                throw failure(Status.WORK_LIMIT, 0, null);
            // O(C) snapshot for C inputs, including sequential lists. Native
            // checks the actual array before any native copy or host callback.
            var copied = candidates.toArray(DestinationRanking.Candidate[] ::new);
            return BoundDestinationRanking.adopt(peer.rank(revision, copied, maximumWork,
                                                           limits.maximumWireBytes(),
                                                           limits.maximumPlanBytes()));
        });
    }
    @Override
    public NavigationSession openSession(SessionRevisions revisions, long maximumWork) {
        return openSession(revisions, maximumWork, 0, SessionView.GENERIC, OptionalLong.empty());
    }
    public GroundSession openGroundSession(SessionRevisions revisions, long maximumWork,
                                           long consumedWork) {
        return (GroundSession)openSession(revisions, maximumWork, consumedWork, SessionView.GROUND,
                                          OptionalLong.empty());
    }
    public MixedSession openMixedSession(SessionRevisions revisions, long maximumWork,
                                         long consumedWork) {
        return (MixedSession)openSession(revisions, maximumWork, consumedWork, SessionView.MIXED,
                                         OptionalLong.empty());
    }
    public NavigationSession openSession(SessionRevisions revisions, long maximumWork,
                                         long consumedWork) {
        return openSession(revisions, maximumWork, consumedWork, SessionView.GENERIC,
                           OptionalLong.empty());
    }
    public GroundSession openStandaloneGroundSession(SessionRevisions revisions, long maximumWork,
                                                     long consumedWork, long changedStates) {
        return (GroundSession)openSession(revisions, maximumWork, consumedWork, SessionView.GROUND,
                                          OptionalLong.of(changedStates));
    }
    public NavigationSession openStandaloneSession(SessionRevisions revisions, long maximumWork,
                                                   long consumedWork, long changedStates) {
        return openSession(revisions, maximumWork, consumedWork, SessionView.GENERIC,
                           OptionalLong.of(changedStates));
    }
    private NavigationSession openSession(SessionRevisions revisions, long maximumWork,
                                          long consumedWork, SessionView view,
                                          OptionalLong standaloneChangedStates) {
        Objects.requireNonNull(revisions);
        return call(() -> {
            input(controls.sessionRevisionsBytes());
            var built = peer.openSession(
                new NativeSession.Revisions(revisions.source(), revisions.graph(),
                                            revisions.request()),
                new NativeSession.Limits(maximumWork, limits.maximumSessionBytes(),
                                         NativeSession.controls().handleBytes(), consumedWork));
            var report = built.report();
            if (built.session().isEmpty())
                throw failure(report.status(), report.work(), report.failure().orElse(null));
            var session = built.session().orElseThrow();
            boolean published = false;
            try {
                boolean standalone = standaloneChangedStates.isPresent();
                long changed = standaloneChangedStates.orElseGet(peer::changedStates);
                var value = switch (view) {
                    case GENERIC ->
                        BoundSession.adopt(session, live, snapshot, changed, standalone);
                    case GROUND ->
                        BoundSession.adoptGround(session, live, snapshot, changed, standalone);
                    case MIXED -> BoundSession.adoptMixed(session, live, snapshot, changed);
                };
                published = true;
                return value;
            } finally {
                if (!published)
                    session.close();
            }
        });
    }
    @Override
    public void close() {
        call(() -> {
            peer.close();
            live = null;
            snapshot = null;
            return null;
        });
    }
}
