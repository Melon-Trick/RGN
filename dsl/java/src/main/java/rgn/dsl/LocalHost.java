// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl;

import java.util.Objects;
import java.util.Optional;
import rgn.dsl.navigation.Frame;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;
import rgn.mission.Robot;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.profile.NavigationProfile;

/** One mission lifetime. The application owns the context and profile through settlement. */
public final class LocalHost {
    public static final class ReentrantCallException extends IllegalStateException {
        private static final long serialVersionUID = 1L;
        private ReentrantCallException() {
            super("A LocalHost callback cannot enter the same owner");
        }
    }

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
    private boolean busy;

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

    void checkAccess() {
        if (Thread.currentThread() != thread)
            throw new WrongThreadException("LocalHost requires its owner thread");
        if (busy)
            throw new ReentrantCallException();
    }

    boolean valid() {
        checkAccess();
        return owner != 0 && body != 0;
    }

    Result<Trip> start(MissionValue destination) {
        checkAccess();
        if (leased || journey != null || settled)
            return Result.failure(MissionStatus.REFUSED, Optional.empty());
        busy = true;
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
            busy = false;
        }
        return recover();
    }

    public Result<Trip> recover() {
        checkAccess();
        if (leased || journey == null)
            return Result.failure(MissionStatus.REFUSED, Optional.empty());
        var result = Result.ready(new Trip(this, journey));
        leased = true;
        return result;
    }

    RobotJourney.Step tick(Frame frame) {
        // O(1) admission with no allocation on success. Keep the guard active
        // across sensor and driver callbacks, including error translation.
        busy = true;
        try {
            return journey.tick(frame.nowNanos(), frame.observation(), frame.step(), frame.work(),
                                frame.avoidance());
        } finally {
            busy = false;
        }
    }

    void release() {
        busy = true;
        try {
            if (journey.finished()) {
                journey.close();
                journey = null;
                settled = true;
            }
            leased = false;
        } finally {
            busy = false;
        }
    }
}
