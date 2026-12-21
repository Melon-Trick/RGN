// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.profile;

import java.util.List;
import java.util.Set;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing;
import rgn.motion.following.ProfileFollowing;
import rgn.navigation.execution.ProfileExecution;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.ProfileSmoothing;
import rgn.motion.steering.ProfileSteering;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringChoice;
import rgn.movement.AnchorValidator;
import rgn.movement.CubicMovement;
import rgn.movement.GravityTransfer;
import rgn.movement.MovementModel;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.MovementValidator;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundSession;
import rgn.geometry.PlacementRotation;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.search.CorridorSelection;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.search.ProfileRouting;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Native resolved profile; request snapshots and opened plans have independent lifetimes. */
public interface NavigationProfile extends AutoCloseable {
    sealed interface CatalogueMove permits NamedMove, HostedMove {
        String key();
    }

    record HostedMove(String key, MovementModel model, double generationDistance, double duration)
        implements CatalogueMove {
        public HostedMove {
            Objects.requireNonNull(key);
            Objects.requireNonNull(model);
        }
    }

    /** An empty acceleration limit leaves that bound to the host validator. */
    public record NamedMove(String key, CubicMovement movement,
                            OptionalDouble maximumControlAcceleration, boolean poseFromWorld,
                            Optional<GravityTransfer> gravityTransfer) implements CatalogueMove {
        public NamedMove(String key, CubicMovement movement,
                         OptionalDouble maximumControlAcceleration, boolean poseFromWorld) {
            this(key, movement, maximumControlAcceleration, poseFromWorld, Optional.empty());
        }

        public NamedMove(String key, CubicMovement movement,
                         OptionalDouble maximumControlAcceleration) {
            this(key, movement, maximumControlAcceleration, false);
        }

        public NamedMove {
            Objects.requireNonNull(key);
            Objects.requireNonNull(movement);
            Objects.requireNonNull(maximumControlAcceleration);
            Objects.requireNonNull(gravityTransfer);
        }
    }

    public record SetupLimits(long work, long inputBytes, long entries, long keyBytes,
                              long catalogueBytes, long selectionBytes) {
        public SetupLimits {
            if (work < 0 || inputBytes < 0 || entries < 0 || keyBytes < 0 || catalogueBytes < 0 ||
                selectionBytes < 0) {
                throw new IllegalArgumentException("Profile setup limits must be nonnegative");
            }
        }
    }

    /** Profile-layer caps. Composed profiles bound Java wire separately from native setup.
     * Zero is explicit; VM metadata and shared payloads remain outside these counters. */
    public record ConfigurationLimits(long maximumKeyBytes, long maximumFollowingCandidates,
                                      long maximumFollowingBytes) {
        public ConfigurationLimits {
            if (maximumKeyBytes < 0 || maximumFollowingCandidates < 0 || maximumFollowingBytes < 0)
                throw new IllegalArgumentException(
                    "Profile configuration limits must be nonnegative");
        }
    }

    public record Limits(long searchStates, long queueEntries, long searchBytes, long pathBytes,
                         long checkBytes, long sequencePhases, long sequenceScratchBytes,
                         long sequenceBytes, long samplingBytes) {
        public Limits {
            if (searchStates < 0 || queueEntries < 0 || searchBytes < 0 || pathBytes < 0 ||
                checkBytes < 0 || sequencePhases < 0 || sequenceScratchBytes < 0 ||
                sequenceBytes < 0 || samplingBytes < 0) {
                throw new IllegalArgumentException("Profile execution limits must be nonnegative");
            }
        }
    }

    public record
        GroundSource(double edgeSpacing, double projectionDistance, long states, long bytes) {
        public GroundSource {
            if (states < 0 || bytes < 0) {
                throw new IllegalArgumentException("Ground source quotas must be nonnegative");
            }
        }
    }

    /** Version and limits of the immutable incremental configuration. */
    public record RepairSettings(Revision revision, IncrementalStrategy strategy,
                                 long searchScratchBytes, long changedStates) {
        public RepairSettings {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(strategy);
            if (searchScratchBytes < 0 || changedStates < 0) {
                throw new IllegalArgumentException("Repair limits must be nonnegative");
            }
        }
    }

    /** Extensible atomic repair declaration; the native resolver owns precedence. */
    record RepairSelection(String key, long searchScratchBytes, long changedStates,
                           Revision revision) {
        public RepairSelection {
            Objects.requireNonNull(key);
            Objects.requireNonNull(revision);
            if (searchScratchBytes < 0 || changedStates < 0)
                throw new IllegalArgumentException("Repair limits must be nonnegative");
        }
    }
    /** External declaration provenance, distinct from internal repair snapshot origins. */
    record RepairChoice(NavigationRequest.Origin origin, Revision revision) {
        public RepairChoice {
            Objects.requireNonNull(origin);
            Objects.requireNonNull(revision);
        }
    }

    public record SessionRevisions(Revision source, Revision graph) {
        public SessionRevisions {
            Objects.requireNonNull(source);
            Objects.requireNonNull(graph);
        }
    }

    static Builder profile() { return NativeProfile.builder(); }

    /** Native composed mode: explicit common settings, then profile subchains.
     * Close if abandoned; the first terminal releases its setup acquisitions. */
    static Builder profile(ProfileComposition.Settings settings) {
        return NativeProfile.builder(settings);
    }

    interface Builder extends AutoCloseable {
        /** Expand one preset in C++ when the profile is resolved. */
        Builder preset(NavigationPreset value);

        public Builder movements(List<? extends CatalogueMove> available, List<String> selected);
        /** Captures an independent native share. Caller may close its selection after this call. */
        public Builder movements(MovementCatalogue.Selection selected);

        public Builder routing(SearchStrategy value);
        /** Profile selection; routing(value) above configures the common layer. */
        public ProfileRouting routing();

        public Builder execution(PreparationSettings value);
        /** Owned profile-layer execution/recovery; the legacy overload configures common values. */
        public ProfileExecution execution(NavigationSections.Execution value);

        public Builder limits(Limits value);

        public Builder smoothing(PlanSmoothing.Settings value);
        public ProfileSmoothing smoothing(PlanSmoothing.Parameters value);
        /** Profile-layer steering; current observations are supplied at execution time. */
        public ProfileSteering steering(SteeringSettings value);
        /** Whole typed common blocks, constructed before native capture. Composed mode only.
         * Replaces the preceding common selection; absent fields use legacy inputs of the same layer. */
        public Builder common(NavigationSections values, ConfigurationLimits limits);
        /** Common upper bound for the composed profile. Omission permits both providers. */
        public Builder commonRoutingDomains(Domain... domains);

        public Builder following(PathFollowing.Settings value);
        public ProfileFollowing following(ProfileFollowing.Parameters value);

        public Builder orientedFollowing(OrientedFollowing.Policy value);

        /** Atomic typed profile layer over the common setup. Both modes acquire an independent native choice share at this call.
         * Published profiles own their native shared selection.
         * Use repair for incremental setup; oriented sections use the existing frame context. */
        public Builder configuration(NavigationSections value, ConfigurationLimits limits);

        public Builder repair(RepairSettings value);
        public Builder repair(RepairSelection value);
        public Builder commonRepair(RepairSettings value);
        public Builder commonRepair(RepairSelection value);

        public Builder requestPolicy(NavigationRequest.Policy value);

        public Builder requestPolicy(NavigationSections.Policy value);

        public Builder movementRequestPolicy(MovementRequest.Policy value);

        public NavigationProfile resolve(Revision profile, Revision catalogueRevision,
                                         SetupLimits setup);
        /** Uses revisions and grants supplied to the composed factory. */
        public NavigationProfile resolve(Revision catalogueRevision);
        /** Resolve a profile for a host physical source. No movement selection may be staged,
         * including an explicitly empty selection. The source context supplies its own models. */
        public NavigationProfile resolveForSource(Revision profile, SetupLimits setup);
        /** Uses the composed factory's revisions and grants, without a movement selection. */
        public NavigationProfile resolveForSource();
        @Override public void close();
    }

    /** Present only for a profile created by the native composition terminal. */
    public Optional<ProfileComposition.Report> compositionReport();
    /**
     * Fixed-size native snapshot. A source-managed profile returns zero revisions and counts
     * with no request revision or shared table. Its source context supplies the movement models.
     */
    public MovementRequest.Configuration movementConfiguration();

    enum MovementView { PLANNING, REPAIR }
    record MovementLookup(Status status, Optional<MovementCatalogue.EntryInfo> entry, long work,
                          long wireBytes) {}
    record MovementInfo(MovementCatalogue.EntryInfo entry, Origin definitionOrigin,
                        Origin objectiveOrigin, Origin generationOrigin) {}
    record MovementRead(Status status, Optional<MovementInfo> movement, long work, long wireBytes) {
    }

    /** Reads the effective selection under an explicit diagnostic grant. */
    default MovementLookup findMovement(String key, long maximumWork,
                                        MovementCatalogue.InspectionLimits limits) {
        return findMovement(key, MovementView.PLANNING, maximumWork, limits);
    }

    /** Returns ABSENT if the profile has no selected view, and UNSUPPORTED if the key is not selected. */
    MovementLookup findMovement(String key, MovementView view, long maximumWork,
                                MovementCatalogue.InspectionLimits limits);

    /** Copies one entry in the resolved planning selection order. */
    default MovementRead movementAt(long index, long maximumWork,
                                    MovementCatalogue.InspectionLimits limits) {
        return movementAt(index, MovementView.PLANNING, maximumWork, limits);
    }

    /** An index outside the selected view returns ABSENT. The result has no native borrow. */
    MovementRead movementAt(long index, MovementView view, long maximumWork,
                            MovementCatalogue.InspectionLimits limits);

    record ModelCaptureLimits(long maximumHandleBytes, long maximumWireBytes, long work) {
        public ModelCaptureLimits {
            if (maximumHandleBytes < 0 || maximumWireBytes < 0 || work < 0)
                throw new IllegalArgumentException("Negative model capture quota");
        }
    }

    /** Captures the model from the resolved planning selection. */
    default MovementModel.Build modelAt(long index, ModelCaptureLimits limits) {
        return modelAt(index, MovementView.PLANNING, limits);
    }

    /**
     * Captures one model in the selected view. The caller closes the returned model independently
     * of the profile. Missing views and indices return ABSENT, and revision mismatches return STALE.
     */
    MovementModel.Build modelAt(long index, MovementView view, ModelCaptureLimits limits);

    /** Effective provider permission. The captured context supplies available providers. */
    public Set<Domain> routingDomains();
    /** Empty when the native profile has no known repair declaration. */
    public Optional<RepairChoice> repairChoice();

    /** Resolve an independent request snapshot through the native typed resolver.
     * A request-derived snapshot cannot be used as another request's base. */
    public NavigationProfile forRequest(NavigationRequest request, NavigationRequest.Limits limits);

    /** Resolve data-only movement overrides under the root's explicit policy. */
    public NavigationProfile forRequest(NavigationRequest request, MovementRequest movements,
                                        MovementRequest.Limits limits);

    /** Resolve sections while inheriting the movement selection and objectives. */
    public NavigationProfile forRequest(NavigationRequest request, NavigationSections sections,
                                        NavigationSections.Limits limits);

    /** Resolve all supplied typed sections and movement overrides atomically in native code. */
    public NavigationProfile forRequest(NavigationRequest request, NavigationSections sections,
                                        MovementRequest movements,
                                        NavigationSections.Limits limits);

    public Optional<NavigationSections.Report> sectionRequestReport();

    public Optional<MovementRequest.Report> movementRequestReport();

    public Optional<NavigationRequest.Report> requestReport();

    /** Plan with the immutable snapshot and admit later against the live validator. */
    public GroundSession openGroundSession(Attempt attempt, GroundSource source,
                                           AttemptLimits limits, SessionRevisions revisions,
                                           GroundHost snapshot, MovementValidator live);

    /** Bind the initial snapshot pose and the live orientation host independently. */
    public GroundSession openGroundSession(Attempt attempt, GroundSource source,
                                           AttemptLimits limits, SessionRevisions revisions,
                                           GroundHost snapshot, MovementValidator live,
                                           OrientedFollowing.SessionBinding following);

    /** The Volume classifier is used only during construction of the initial snapshot. */
    public NavigationSession openVolumeSession(VolumeRequest.Attempt attempt,
                                               SessionRevisions revisions, VolumeHost snapshot,
                                               MovementValidator live);

    /** Bind the initial snapshot pose and the live orientation host independently. */
    public NavigationSession openVolumeSession(VolumeRequest.Attempt attempt,
                                               SessionRevisions revisions, VolumeHost snapshot,
                                               MovementValidator live,
                                               OrientedFollowing.SessionBinding following);

    /** The sections affected by presets, copied from the effective planning snapshot. */
    record Tuning(NavigationRequest.Search search, NavigationSections.Sequence sequence,
                  NavigationSections.Execution execution, long maximumPathBytes,
                  Optional<PlanSmoothing.Configuration> smoothing,
                  Optional<NavigationSections.Following> following,
                  Optional<CorridorSelection> routePreference) {}
    record TuningLimits(long keyBytes, long passes, long weights, long work) {}
    record TuningRead(Status status, Optional<Tuning> tuning, long work) {}
    TuningRead tuning(TuningLimits limits);

    public long setupWork();

    public NavigationPlan openVolume(VolumeRequest.Attempt attempt, VolumeHost host);

    public NavigationPlan openVolumeWithOrientation(VolumeRequest.Attempt attempt, VolumeHost host,
                                                    OrientedFollowing.Binding following);

    public NavigationPlan openGround(Attempt attempt, GroundSource source, AttemptLimits limits,
                                     GroundHost host, AnchorValidator anchors);

    public NavigationPlan openGroundWithOrientation(Attempt attempt, GroundSource source,
                                                    AttemptLimits limits, GroundHost host,
                                                    AnchorValidator anchors,
                                                    OrientedFollowing.Binding following);

    /** Open a mixed attempt with Volume axes aligned to world axes. */
    public NavigationPlan openMixed(MixedRequest.Attempt attempt, GroundHost host,
                                    Classifier classifier);

    /** Open a mixed attempt with an explicit Volume-to-world rotation. */
    public NavigationPlan openMixed(MixedRequest.Attempt attempt, GroundHost host,
                                    Classifier classifier, PlacementRotation frame);

    /** Open an oriented plan. A null Volume frame keeps the Volume axes aligned with world axes. */
    public NavigationPlan openMixedWithOrientation(MixedRequest.Attempt attempt, GroundHost host,
                                                   Classifier classifier, PlacementRotation frame,
                                                   OrientedFollowing.Binding following);

    /** Open a revisable mixed route with aligned Volume axes. */
    public MixedSession openMixedSession(MixedRequest.Attempt attempt, SessionRevisions revisions,
                                         GroundHost snapshot, Classifier classifier,
                                         MovementValidator live);

    /** A null frame aligns Volume axes. Snapshot and live pose callbacks have independent lifetimes. */
    public MixedSession openMixedSession(MixedRequest.Attempt attempt, SessionRevisions revisions,
                                         GroundHost snapshot, Classifier classifier,
                                         MovementValidator live, PlacementRotation frame,
                                         OrientedFollowing.SessionBinding following);

    /** Prepare a local phase using this immutable configuration and selected movement. */
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host);

    public SteeringPhase.Preparation prepareSteeringPhase(SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host,
                                                          SteeringPhase.Boundary boundary);

    /** Recipe choices, fresh observations and this profile's selected movement/settings. */
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringRecipe recipe,
                                                          SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host);

    public SteeringPhase.Preparation prepareSteeringPhase(SteeringRecipe recipe,
                                                          SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host,
                                                          SteeringPhase.Boundary boundary);

    @Override public void close();
}
