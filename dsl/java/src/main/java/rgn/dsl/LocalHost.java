// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl;

import java.util.Objects;
import java.util.Optional;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;
import rgn.mission.Robot;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.profile.NavigationProfile;

/** One mission lifetime. The application owns the context and profile through settlement. */
public final class LocalHost {
    private final Thread thread = Thread.currentThread();
    private final long owner;
    private final long body;
    private final NavigationProfile profile;
    private final NavigationContext world;
    private final RobotHost sensors;
    private final RobotJourney.Actuation driver;
    private final RobotJourney.Limits limits;
    private final long startupWork;
    private final long startNanos;
    private RobotJourney journey;
    private boolean leased;
    private boolean settled;

    public LocalHost(long owner, long body, NavigationProfile profile, NavigationContext world,
                     RobotHost sensors, RobotJourney.Actuation driver, RobotJourney.Limits limits,
                     long startupWork, long startNanos) {
        this.owner = owner;
        this.body = body;
        this.profile = Objects.requireNonNull(profile);
        this.world = Objects.requireNonNull(world);
        this.sensors = Objects.requireNonNull(sensors);
        this.driver = Objects.requireNonNull(driver);
        this.limits = Objects.requireNonNull(limits);
        this.startupWork = startupWork;
        this.startNanos = startNanos;
    }

    public long body() { return body; }

    void checkThread() {
        if (Thread.currentThread() != thread)
            throw new IllegalStateException("LocalHost requires its owner thread");
    }

    boolean valid() {
        checkThread();
        return owner != 0 && body != 0;
    }

    Result<Trip> start(MissionValue destination) {
        checkThread();
        if (leased || journey != null || settled)
            return Result.failure(MissionStatus.REFUSED, Optional.empty());
        leased = true;
        try {
            var opened = Robot.builder(owner, body)
                             .usingProfile(profile)
                             .in(world)
                             .host(sensors)
                             .navigateTo(destination, limits, startupWork, startNanos,
                                         Optional.of(driver));
            if (opened.journey().isEmpty())
                return Result.failure(opened.status(), opened.cause());
            journey = opened.journey().orElseThrow();
        } finally {
            leased = false;
        }
        return recover();
    }

    public Result<Trip> recover() {
        checkThread();
        if (leased || journey == null)
            return Result.failure(MissionStatus.REFUSED, Optional.empty());
        var result = Result.ready(new Trip(this, journey));
        leased = true;
        return result;
    }

    void release() {
        if (journey.finished()) {
            journey.close();
            journey = null;
            settled = true;
        }
        leased = false;
    }
}
