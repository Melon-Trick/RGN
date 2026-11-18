// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.execution.NativeStop;
import rgn.internal.jni.navigation.execution.BoundStop;
import rgn.navigation.execution.NavigationStop;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementWorld;
import rgn.movement.MovementModel;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.context.DestinationRanking.Candidate;
import rgn.support.Revision;
import rgn.support.Status;

/** Existing C++ AgentPlanRequest setters capture immediately, never defer Java facades to open.
 * This request is reusable; the public profile DSL/seal and session terminals remain separate. */
public final class NativeAgentRequest extends NativeOwner {
    private long changedStates;
    public static RequestControls controls() { return controlsValue(); }
    public record ProfileConnector(NativeProfile profile, String movement, double duration) {
        public ProfileConnector {
            Objects.requireNonNull(profile);
            Objects.requireNonNull(movement);
        }
    }
    public enum Domain { GROUND, VOLUME }
    public record Build(Status status, long handleBytes, Optional<NativeAgentRequest> request) {}
    public record StopConnector(MovementModel model, double duration) {
        public StopConnector { Objects.requireNonNull(model); }
    }
    private NativeAgentRequest(long handle) { super(handle); }
    public NativeAgentRequest usingProfile(NativeProfile profile) {
        Objects.requireNonNull(profile);
        long handle = enter();
        try {
            changedStates = profileValue(handle, profile);
            return this;
        } finally {
            leave();
        }
    }
    public long changedStates() {
        checkOpen();
        return changedStates;
    }
    public NavigationStop.SetupReport configureStop(Optional<NativeStop> proof,
                                                    Observation observed,
                                                    Optional<ProfileConnector> connector,
                                                    NavigationStop.SetupLimits limits,
                                                    long maximumInputBytes, boolean resume) {
        Objects.requireNonNull(proof);
        Objects.requireNonNull(observed);
        Objects.requireNonNull(connector);
        Objects.requireNonNull(limits);
        if (maximumInputBytes < 0)
            throw new IllegalArgumentException("Negative stop input cap");
        long handle = enter();
        try {
            return configureStopValue(handle, proof, observed, connector, limits,
                                      maximumInputBytes, resume);
        } finally {
            leave();
        }
    }
    public Optional<NavigationStop.SetupReport> stopSetupReport() {
        long handle = enter();
        try {
            return stopSetupValue(handle);
        } finally {
            leave();
        }
    }
    public NativeAgentRequest in(MovementWorld world) {
        Objects.requireNonNull(world);
        long handle = enter();
        try {
            worldValue(handle, world);
            return this;
        } finally {
            leave();
        }
    }
    public NativeAgentRequest planning(MovementWorld snapshot) {
        Objects.requireNonNull(snapshot);
        long handle = enter();
        try {
            planningValue(handle, snapshot);
            return this;
        } finally {
            leave();
        }
    }
    public NativeAgentRequest from(State state) { return endpoint(state, Optional.empty(), false); }
    /** Use the same sealed public proof; no native owner is created for this adaptation. */
    public NativeAgentRequest afterStop(NavigationStop proof, Observation observed,
                                        Optional<StopConnector> connector) {
        return afterStop(Optional.of(BoundStop.nativeProof(proof)), observed, connector);
    }
    /** Captures native proof/model immediately. Missing proof and physical constraints
     * are diagnosed by the existing C++ terminal, never replaced with an inferred stop. */
    public NativeAgentRequest afterStop(Optional<NativeStop> proof, Observation observed,
                                        Optional<StopConnector> connector) {
        Objects.requireNonNull(proof);
        Objects.requireNonNull(observed);
        Objects.requireNonNull(connector);
        long handle = enter();
        try {
            afterStopValue(handle, proof, observed, connector);
            return this;
        } finally {
            leave();
        }
    }
    public NativeAgentRequest from(Domain domain, State state) {
        return endpoint(state, Optional.of(Objects.requireNonNull(domain)), false);
    }
    public NativeAgentRequest goal(State state) { return endpoint(state, Optional.empty(), true); }
    public NativeAgentRequest goal(Domain domain, State state) {
        return endpoint(state, Optional.of(Objects.requireNonNull(domain)), true);
    }
    private NativeAgentRequest endpoint(State state, Optional<Domain> domain, boolean goal) {
        Objects.requireNonNull(state);
        long handle = enter();
        try {
            endpointValue(handle, state, domain, goal);
            return this;
        } finally {
            leave();
        }
    }
    public NativePlan.Build open(Revision revision, NativePlan.Limits limits) {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return openValue(handle, revision, limits);
        } finally {
            leave();
        }
    }
    public NativeSession.Build openSession(NativeSession.Revisions revisions,
                                           NativeSession.Limits limits) {
        Objects.requireNonNull(revisions);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return sessionValue(handle, revisions, limits);
        } finally {
            leave();
        }
    }
    NativeDestinationRanking.Build rank(Revision revision, Candidate[] candidates, long maximumWork,
                                        long maximumWireBytes, long maximumBytes) {
        long handle = enter();
        try {
            return rankValue(handle, revision, candidates, maximumWork, maximumWireBytes,
                             maximumBytes);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native RequestControls controlsValue();
    private static native long profileValue(long handle, NativeProfile profile);
    private static native Optional<NavigationStop.SetupReport> stopSetupValue(long handle);
    private static native NavigationStop.SetupReport
    configureStopValue(long handle, Optional<NativeStop> proof, Observation observed,
                       Optional<ProfileConnector> connector, NavigationStop.SetupLimits limits,
                       long maximumInputBytes, boolean resume);
    private static native void worldValue(long handle, MovementWorld world);
    private static native void planningValue(long handle, MovementWorld snapshot);
    private static native void afterStopValue(long handle, Optional<NativeStop> proof,
                                              Observation observed,
                                              Optional<StopConnector> connector);
    private static native NativeSession.Build
    sessionValue(long handle, NativeSession.Revisions revisions, NativeSession.Limits limits);
    private static native void endpointValue(long handle, State state, Optional<Domain> domain,
                                             boolean goal);
    private static native NativePlan.Build openValue(long handle, Revision revision,
                                                     NativePlan.Limits limits);
    private static native NativeDestinationRanking.Build
    rankValue(long handle, Revision revision, Candidate[] candidates, long maximumWork,
              long maximumWireBytes, long maximumBytes);
    private static native void destroyValue(long handle);
}
