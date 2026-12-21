// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation;

import java.util.Optional;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.movement.MovementPhase;
import rgn.movement.State;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.profile.ProfileComposition;
import rgn.support.Revision;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.support.Status;
import rgn.movement.preparation.MovementPreparation;

/** Owner-thread prepared plan, with one observed execution authority at most. */
public interface NavigationPlan extends AutoCloseable {
    /** All states use the common planning frame. Cause is NO_PATH or MISSING_DATA. */
    public record PartialRoute(State originalGoal, State stop, Status cause, double routeCost) {}
    public record Report(Status status, long work, long phases, double cost, double duration,
                         Optional<PartialRoute> partialRoute, boolean incompleteCoverage) {
        public Report(Status status, long work, long phases, double cost, double duration) {
            this(status, work, phases, cost, duration, Optional.empty(), false);
        }
    }

    public static final class PlanningException extends IllegalStateException {
        private final Report report;
        private final Optional<MovementRequest.Report> movementRequestReport;
        private final Optional<NavigationSections.Report> sectionRequestReport;
        private final Optional<ProfileComposition.Report> compositionReport;
        private final Optional<Revision> missingRegion;

        /** Construct a diagnostic; this exception grants no native capability. */
        public PlanningException(Report report, Throwable cause) { this(report, cause, null); }

        public PlanningException(Report report, Throwable cause,
                                 MovementRequest.Report movementRequestReport) {
            this(report, cause, movementRequestReport, null);
        }

        public PlanningException(Report report, Throwable cause,
                                 MovementRequest.Report movementRequestReport,
                                 NavigationSections.Report sectionRequestReport) {
            this(report, cause, movementRequestReport, sectionRequestReport, null);
        }

        public PlanningException(Report report, Throwable cause,
                                 MovementRequest.Report movementRequestReport,
                                 NavigationSections.Report sectionRequestReport,
                                 ProfileComposition.Report compositionReport) {
            this(report, cause, movementRequestReport, sectionRequestReport, compositionReport,
                 Optional.empty());
        }

        private PlanningException(Report report, Throwable cause,
                                  MovementRequest.Report movementRequestReport,
                                  NavigationSections.Report sectionRequestReport,
                                  ProfileComposition.Report compositionReport,
                                  Optional<Revision> missingRegion) {
            super("RGN planning: " + report.status(), cause);
            this.compositionReport = Optional.ofNullable(compositionReport);
            this.sectionRequestReport = Optional.ofNullable(sectionRequestReport);
            this.movementRequestReport = Optional.ofNullable(movementRequestReport);
            this.report = report;
            this.missingRegion = missingRegion;
        }

        /** Diagnostic for a provider that lacks detail for the requested revision. */
        public static PlanningException forMissingRegion(Report report, Throwable cause,
                                                         Revision revision) {
            if (report.status() != Status.MISSING_DATA)
                throw new IllegalArgumentException("Missing region requires MISSING_DATA");
            return new PlanningException(report, cause, null, null, null, Optional.of(revision));
        }

        /** The exact regional detail requested by the current failed refinement. */
        public Optional<Revision> missingRegion() { return missingRegion; }

        public Optional<ProfileComposition.Report> compositionReport() { return compositionReport; }

        public Optional<NavigationSections.Report> sectionRequestReport() {
            return sectionRequestReport;
        }

        public Optional<MovementRequest.Report> movementRequestReport() {
            return movementRequestReport;
        }

        public Report report() { return report; }
    }

    /** Empty for sources outside native composition. Counters describe opening only. */
    public Optional<Statistics> sourceComposition();
    /** Copied native preparation facts, when produced by the generic terminal. */
    Optional<MovementPreparation.Report> preparation();
    public Report report();
    public Report advance(long maximumExpansions);
    /** Advance until the native time or step limit, retaining this owner's grant. */
    default NavigationFrame.Result<Report> advanceFrame(NavigationFrame.Limits limits) {
        throw new UnsupportedOperationException("Timed navigation is unavailable on this owner");
    }
    /** Cancel preparation before admission, leaving this handle open for inspection. */
    public Report cancel();
    /** Current sequence version for an explicit host permission. */
    public Optional<Revision> smoothingRevision();
    /** Prepare and publish the configured passes before transferring the plan to execution. */
    public PlanSmoothing.Report smooth(PlanSmoothing.Input input);
    /** Bind the configured HOST pass to this transaction before execution transfer. */
    public PlanSmoothing.Report smooth(PlanSmoothing.Input input, SmoothingPass.Strategy strategy);
    /** Apply the profile's ordered pass keys using this synchronously borrowed registry. */
    public PlanSmoothing.Report smoothWithRegistry(PlanSmoothing.Input input,
                                                   SmoothingRegistry registry);
    /** Transfer this prepared plan to its single execution authority. */
    public MovementExecution admit(Revision execution);
    public Optional<PathFollowing.Guide> followingGuide();
    public PathFollowing.Admission follow(PathFollowing.Request request);
    public Optional<MovementPhase> phase(long index);
    public void close();
}
