// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import rgn.internal.jni.navigation.context.BoundContext;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.mission.MissionAction.Id;
import rgn.mission.MissionAction.Resource;
import rgn.mission.Robot.Builder;
import rgn.mission.Robot.Limits;
import rgn.mission.Robot.Open;
import rgn.mission.RobotHost;
import rgn.mission.StateMachine;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.profile.NavigationProfile;

/** Java declaration assembled once by the native Robot builder. */
public final class NativeRobotBuilder implements Builder {
    private final long owner;
    private final long body;
    private StateMachine mission;
    private NavigationProfile profile;
    private NavigationContext context;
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

    @Override
    public Open open(Limits limits, long work, long startNanos) {
        Objects.requireNonNull(limits);
        if (work < 0)
            throw new IllegalArgumentException("Negative Robot opening work");
        if (context != null && !(context instanceof BoundContext))
            throw new IllegalArgumentException("An RGN JNI navigation context is required");
        var nativeContext = context == null ? null : ((BoundContext)context).nativeValue();
        var nativeProfile = profile == null ? null : NativeProfile.nativeValue(profile);
        return NativeRobot.open(owner, body, mission, nativeProfile, nativeContext, host, movement,
                                actions, limits, work, startNanos);
    }
}
