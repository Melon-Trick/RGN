// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.function.Supplier;
import rgn.mission.MissionAction.Ticket;
import rgn.movement.State;
import rgn.navigation.execution.NavigationStop;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRoute;
import rgn.support.Revision;
import rgn.support.Status;

/** Host inputs for a single Robot action across regional windows. */
public final class RobotRegional {
    private RobotRegional() {}

    public sealed interface Detail permits Declared, Geometry, Source {}
    public record Declared(RegionalRefinement.Provider provider) implements Detail {
        public Declared { Objects.requireNonNull(provider); }
    }
    public record Geometry(RegionalGeometry.Provider provider) implements Detail {
        public Geometry { Objects.requireNonNull(provider); }
    }
    public record Source(RegionalRefinement.SourceProvider provider) implements Detail {
        public Source { Objects.requireNonNull(provider); }
    }

    /** Load bytes cover both windows together. Robot credits span all restarts. */
    public record Limits(long maximumEdgesPerExpansion, long maximumCallbackBytes,
                         long maximumTransferBytes, long maximumLookupBytes, long maximumLoadBytes,
                         long maximumMissingRetries, long maximumRestarts) {
        public Limits {
            if (maximumEdgesPerExpansion < 0 || maximumCallbackBytes < 0 || maximumTransferBytes < 0
                || maximumLookupBytes < 0 || maximumLoadBytes < 0 || maximumMissingRetries < 0
                || maximumRestarts < 0)
                throw new IllegalArgumentException("Negative regional Robot limit");
        }
    }

    /** The supplier reports the current graph epoch, including edits between ticks. */
    public record Route(RegionalRoute.Host topology, Supplier<Revision> revision, boolean complete,
                        Detail detail, long initial, long destination, Limits limits,
                        double guaranteedDeceleration, double responseTime, double preparationTime) {
        public Route {
            Objects.requireNonNull(topology);
            Objects.requireNonNull(revision);
            Objects.requireNonNull(detail);
            Objects.requireNonNull(limits);
        }
    }

    public enum Reason { PREFETCH, PREPARATION_DUE, BRAKING_RESERVE }
    public record Demand(Ticket ticket, long body, Revision world, Revision topology, Revision region,
                         Reason reason, OptionalDouble usefulTime) {}
    public record Renewal(Revision previous, long observationVersion, double time) {}
    public record Handoff(Ticket ticket, Revision execution, Revision world, Revision topology,
                          Revision current, Revision successor, State frontier, long body,
                          Optional<Renewal> renewal) {}
    public record Permit(Handoff handoff, Revision identity) {
        public Permit {
            Objects.requireNonNull(handoff);
            Objects.requireNonNull(identity);
        }
    }

    public record RestartKey(Ticket ticket, Revision previous, Revision world, Revision topology,
                             Revision firstWindow, long destination, long observationVersion) {}
    public record Restart(RestartKey key, long anchor, Optional<NavigationStop.Connector> connector,
                          long maximumConnectorKeyBytes, long executionIdentity) {
        public Restart {
            Objects.requireNonNull(key);
            Objects.requireNonNull(connector);
            if (maximumConnectorKeyBytes < 0)
                throw new IllegalArgumentException("Negative connector key limit");
        }
    }

    public record Progress(Status status, long confirmedTransfers, long residentBytes,
                           long planningWork, long executionWork, long restarts, boolean restarting) {}
}
