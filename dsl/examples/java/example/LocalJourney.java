// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package example;

import rgn.dsl.LocalHost;
import rgn.dsl.Rgn;
import rgn.dsl.Trip;
import rgn.dsl.navigation.Frame;
import rgn.mission.MissionValue;
import rgn.mission.RobotJourney;

public final class LocalJourney {
    private LocalJourney() {}

    public static Trip start(LocalHost host, MissionValue destination) {
        try (var engine = Rgn.runtime().host(host).build().orThrow();
             var robot = engine.robot(host.body()).build().orThrow()) {
            return robot.travelTo(destination).start().orThrow();
        }
    }

    public static RobotJourney.Step onFrame(Trip trip, Frame frame) {
        return trip.tick(frame);
    }
}
