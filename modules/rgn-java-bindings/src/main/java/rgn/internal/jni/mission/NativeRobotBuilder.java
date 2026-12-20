// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.context.BoundContext;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.BoundSearchRegistry;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.navigation.search.SearchRegistry;
import rgn.mission.MissionAction.Id;
import rgn.mission.MissionAction.Resource;
import rgn.mission.MissionValue;
import rgn.mission.Robot.Builder;
import rgn.mission.Robot.Limits;
import rgn.mission.Robot.Open;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.mission.RobotTrace;
import rgn.mission.StateMachine;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.profile.NavigationProfile;

/** Java declaration assembled once by the native Robot builder. */
public final class NativeRobotBuilder implements Builder {
    record Regional(NativeRegistries searches) {}

    private final long owner;
    private final long body;
    private StateMachine mission;
    private NavigationProfile profile;
    private NavigationContext context;
    private boolean regional;
    private SearchRegistry searches;
    private RobotHost host;
    private long movement;
    private Id[] actions = {};

    public NativeRobotBuilder(long owner, long body) {
        this.owner = owner;
        this.body = body;
    }

    @Override
    public Builder mission(StateMachine value) {
        mission = Objects.requireNonNull(value);
        return this;
    }
    @Override
    public Builder usingProfile(NavigationProfile value) {
        profile = Objects.requireNonNull(value);
        return this;
    }
    @Override
    public Builder in(NavigationContext value) {
        context = Objects.requireNonNull(value);
        return this;
    }
    @Override
    public Builder regional() {
        regional = true;
        searches = null;
        return this;
    }
    @Override
    public Builder regional(SearchRegistry value) {
        regional = true;
        searches = Objects.requireNonNull(value);
        return this;
    }
    private Regional selection() {
        if (!regional)
            return null;
        return new Regional(searches == null ? null : BoundSearchRegistry.nativeValue(searches));
    }
    @Override
    public Builder host(RobotHost value) {
        host = Objects.requireNonNull(value);
        return this;
    }
    @Override
    public Builder navigationActions(Resource resource, Id... allowed) {
        movement = resource.value();
        actions = Objects.requireNonNull(allowed);
        return this;
    }

    private NativeContext context(long work) {
        if (work < 0)
            throw new IllegalArgumentException("Negative Robot opening work");
        if (context != null && !(context instanceof BoundContext))
            throw new IllegalArgumentException("An RGN JNI navigation context is required");
        return context == null ? null : ((BoundContext)context).nativeValue();
    }

    @Override
    public Open open(Limits limits, long work, long startNanos) {
        Objects.requireNonNull(limits);
        var nativeContext = context(work);
        var nativeProfile = profile == null ? null : NativeProfile.nativeValue(profile);
        return NativeRobot.open(owner, body, mission, nativeProfile, nativeContext, selection(), host, movement,
                                actions, limits, work, startNanos);
    }

    @Override
    public RobotJourney.Open navigateTo(MissionValue destination, RobotJourney.Limits limits,
                                        long work, long startNanos,
                                        Optional<RobotJourney.Actuation> actuation) {
        requireJourney(destination, limits);
        return NativeJourney.open(owner, body, profile == null ? null : NativeProfile.nativeValue(profile),
                                  context(work), selection(), host, destination, limits, work, startNanos,
                                  actuation.orElse(null));
    }

    @Override
    public RobotTrace.Report replayTo(MissionValue destination, RobotJourney.Limits limits,
                                      long work, long startNanos, RobotTrace.Replay input) {
        requireJourney(destination, limits);
        return NativeTrace.replay(owner, body, profile == null ? null : NativeProfile.nativeValue(profile),
                                  context(work), selection(), host, destination, limits, work,
                                  startNanos, Objects.requireNonNull(input));
    }

    private void requireJourney(MissionValue destination, RobotJourney.Limits limits) {
        Objects.requireNonNull(destination);
        Objects.requireNonNull(limits);
        if (mission != null || actions.length != 0)
            throw new IllegalStateException("A standard journey supplies its own mission and actions");
    }
}
