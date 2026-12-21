// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl;

import java.util.Objects;
import java.util.Optional;
import rgn.dsl.navigation.Frame;
import rgn.mission.MissionStatus;
import rgn.mission.Robot.Navigation;
import rgn.mission.RobotJourney;
import rgn.navigation.execution.NavigationStop;

/** Exclusive local journey lease. Keep the host reachable until finished. */
public final class Trip implements AutoCloseable {
    private final LocalHost host;
    private RobotJourney journey;
    private boolean ticking;

    Trip(LocalHost host, RobotJourney journey) {
        this.host = host;
        this.journey = journey;
    }

    private RobotJourney active() {
        host.checkThread();
        if (journey == null || ticking)
            throw new IllegalStateException(ticking ? "Reentrant trip call" : "Closed trip");
        return journey;
    }

    public RobotJourney.Step tick(Frame frame) {
        Objects.requireNonNull(frame);
        var current = active();
        ticking = true;
        try {
            // O(1) forwarding. Return the native step directly, including any callback failure.
            return current.tick(frame.nowNanos(), frame.observation(), frame.step(), frame.work(),
                                frame.avoidance());
        } finally {
            ticking = false;
        }
    }

    public boolean finished() { return active().finished(); }
    public RobotJourney.Phase phase() { return active().phase(); }
    public MissionStatus failure() { return active().failure(); }
    public Optional<Navigation> navigation() { return active().navigation(); }
    public void cancel() { active().cancel(); }

    /** Capture the native stop proof under the supplied quotas. The caller owns the result. */
    public Optional<NavigationStop> stopped(NavigationStop.Limits limits) {
        return active().stopped(Objects.requireNonNull(limits));
    }

    /** Release the lease. The host retains any unfinished journey for recover(). */
    @Override public void close() {
        host.checkThread();
        if (journey == null)
            return;
        active();
        host.release();
        journey = null;
    }
}
