// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.jni.support.NativeOwner;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.navigation.SmoothingSelection;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.movement.catalogue.BoundSelection;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.BoundChoices;
import rgn.internal.jni.navigation.steering.BoundPhase;
import rgn.internal.jni.movement.BoundModel;
import rgn.internal.jni.movement.NativeModel;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringPhase;
import rgn.movement.MovementModel;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.catalogue.MovementCatalogue.Entry;
import rgn.movement.catalogue.MovementCatalogue.Patch;
import rgn.navigation.configuration.ConfigurationIssue;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Checks;
import rgn.navigation.configuration.NavigationSections.Sequence;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.IncrementalResources;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.configuration.NavigationSections.Following;
import rgn.navigation.configuration.NavigationSections.Avoidance;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.configuration.PartialRoutePolicy;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.profile.NavigationProfile.ModelCaptureLimits;
import rgn.navigation.profile.NavigationPreset;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.MovementLookup;
import rgn.navigation.profile.NavigationProfile.MovementRead;
import rgn.navigation.profile.NavigationProfile.MovementView;
import rgn.navigation.search.CorridorSelection;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.support.Revision;
import rgn.support.Status;

/** Shared C++ profile used by the public DSL and native context openings. */
public final class NativeProfile extends NativeOwner {
    public static NavigationProfile.Builder builder() { return new BoundProfileBuilder(null); }
    public static NavigationProfile.Builder builder(ProfileComposition.Settings settings) {
        return new BoundProfileBuilder(Objects.requireNonNull(settings));
    }
    public interface Binding {
        NativeProfile nativeProfile();
    }
    public static NativeProfile nativeValue(NavigationProfile value) {
        if (!(Objects.requireNonNull(value) instanceof Binding binding))
            throw new IllegalArgumentException("An RGN JNI profile is required");
        var peer = Objects.requireNonNull(binding.nativeProfile());
        peer.checkOpen();
        return peer;
    }
    public static ProfileControls controls() { return controlsValue(); }
    public ProfileMetadata metadata() {
        long handle = enter();
        try {
            return metadataValue(handle);
        } finally {
            leave();
        }
    }
    Status followingWorldIssue(Revision frame, boolean session) {
        long handle = enter();
        try {
            return followingWorldIssueValue(handle, frame, session);
        } finally {
            leave();
        }
    }
    private static native ProfileMetadata metadataValue(long handle);
    private static native Status followingWorldIssueValue(long handle, Revision frame,
                                                          boolean session);
    private static native ProfileControls controlsValue();
    public enum Domains { GROUND, VOLUME, GROUND_AND_VOLUME }
    public record Policy(boolean strategy, boolean search, boolean checks, boolean sequence,
                         boolean execution, boolean path, boolean incremental, boolean steering,
                         boolean smoothing, boolean following, boolean steeringAvoidance,
                         boolean steeringChoice, boolean routePreference, boolean partialRoute) {
        public Policy(boolean strategy, boolean search, boolean checks, boolean sequence,
                      boolean execution, boolean path, boolean incremental, boolean steering,
                      boolean smoothing, boolean following, boolean steeringAvoidance,
                      boolean steeringChoice, boolean routePreference) {
            this(strategy, search, checks, sequence, execution, path, incremental, steering,
                 smoothing, following, steeringAvoidance, steeringChoice, routePreference, false);
        }
        public Policy(boolean strategy, boolean search, boolean checks, boolean sequence,
                      boolean execution, boolean path, boolean incremental, boolean steering,
                      boolean smoothing, boolean following, boolean steeringAvoidance,
                      boolean steeringChoice) {
            this(strategy, search, checks, sequence, execution, path, incremental, steering,
                 smoothing, following, steeringAvoidance, steeringChoice, false);
        }
    }
    record PartialPolicy(PartialRoutePolicy.Mode mode, Optional<NativeModel> hold,
                         double holdDuration, double minimumProgress) {
        static PartialPolicy of(PartialRoutePolicy policy) {
            var hold = policy.hold().map(model -> {
                if (!(model instanceof BoundModel bound))
                    throw ProfileInputs.failed(Status.INVALID);
                return bound.nativeValue();
            });
            return new PartialPolicy(policy.mode(), hold, policy.holdDuration(),
                                     policy.minimumProgress());
        }
    }
    public record
        Settings(AlgorithmKey strategy, NavigationRequest.Search search, Checks checks,
                 Sequence sequence, Execution execution, long maximumPathBytes,
                 Optional<IncrementalResources> incremental, Optional<SteeringSettings> steering,
                 Optional<SmoothingSelection> smoothing, Optional<Following> following,
                 Optional<Avoidance> steeringAvoidance, Optional<NativeChoice> steeringChoice,
                 Domains domains) {
        /** Existing literal callers retain their constructor; resolution stays native. */
        public Settings(String strategy, NavigationRequest.Search search, Checks checks,
                        Sequence sequence, Execution execution, long maximumPathBytes,
                        Optional<IncrementalResources> incremental,
                        Optional<SteeringSettings> steering, Optional<SmoothingSelection> smoothing,
                        Optional<Following> following, Optional<Avoidance> steeringAvoidance,
                        Optional<NativeChoice> steeringChoice, Domains domains) {
            this(AlgorithmKey.of(strategy), search, checks, sequence, execution, maximumPathBytes,
                 incremental, steering, smoothing, following, steeringAvoidance, steeringChoice,
                 domains);
        }
        public Settings {
            Objects.requireNonNull(strategy);
            Objects.requireNonNull(search);
            Objects.requireNonNull(checks);
            Objects.requireNonNull(sequence);
            Objects.requireNonNull(execution);
            Objects.requireNonNull(incremental);
            Objects.requireNonNull(steering);
            Objects.requireNonNull(smoothing);
            Objects.requireNonNull(following);
            Objects.requireNonNull(steeringAvoidance);
            Objects.requireNonNull(steeringChoice);
            Objects.requireNonNull(domains);
            nonnegative(maximumPathBytes);
        }
    }
    public record
        Overrides(Optional<AlgorithmKey> strategy, Optional<NavigationRequest.Search> search,
                  Optional<Checks> checks, Optional<Sequence> sequence,
                  Optional<Execution> execution, OptionalLong maximumPathBytes,
                  Optional<IncrementalResources> incremental, Optional<SteeringSettings> steering,
                  Optional<SmoothingSelection> smoothing, Optional<Following> following,
                  Optional<Avoidance> steeringAvoidance, Optional<NativeChoice> steeringChoice,
                  Optional<Domains> domains, Optional<CorridorSelection> routePreference,
                  Optional<PartialPolicy> partialRoute) {
        public Overrides(Optional<AlgorithmKey> strategy, Optional<NavigationRequest.Search> search,
                         Optional<Checks> checks, Optional<Sequence> sequence,
                         Optional<Execution> execution, OptionalLong maximumPathBytes,
                         Optional<IncrementalResources> incremental, Optional<SteeringSettings> steering,
                         Optional<SmoothingSelection> smoothing, Optional<Following> following,
                         Optional<Avoidance> steeringAvoidance, Optional<NativeChoice> steeringChoice,
                         Optional<Domains> domains, Optional<CorridorSelection> routePreference) {
            this(strategy, search, checks, sequence, execution, maximumPathBytes, incremental,
                 steering, smoothing, following, steeringAvoidance, steeringChoice, domains,
                 routePreference, Optional.empty());
        }
        public Overrides(Optional<AlgorithmKey> strategy, Optional<NavigationRequest.Search> search,
                         Optional<Checks> checks, Optional<Sequence> sequence,
                         Optional<Execution> execution, OptionalLong maximumPathBytes,
                         Optional<IncrementalResources> incremental, Optional<SteeringSettings> steering,
                         Optional<SmoothingSelection> smoothing, Optional<Following> following,
                         Optional<Avoidance> steeringAvoidance, Optional<NativeChoice> steeringChoice,
                         Optional<Domains> domains) {
            this(strategy, search, checks, sequence, execution, maximumPathBytes, incremental,
                 steering, smoothing, following, steeringAvoidance, steeringChoice, domains,
                 Optional.empty());
        }
        public Overrides {
            Objects.requireNonNull(strategy);
            Objects.requireNonNull(search);
            Objects.requireNonNull(checks);
            Objects.requireNonNull(sequence);
            Objects.requireNonNull(execution);
            Objects.requireNonNull(maximumPathBytes);
            Objects.requireNonNull(incremental);
            Objects.requireNonNull(steering);
            Objects.requireNonNull(smoothing);
            Objects.requireNonNull(following);
            Objects.requireNonNull(steeringAvoidance);
            Objects.requireNonNull(steeringChoice);
            Objects.requireNonNull(domains);
            Objects.requireNonNull(routePreference);
            Objects.requireNonNull(partialRoute);
            maximumPathBytes.ifPresent(NativeProfile::nonnegative);
        }
        public static Overrides none() {
            return new Overrides(Optional.empty(), Optional.empty(), Optional.empty(),
                                 Optional.empty(), Optional.empty(), OptionalLong.empty(),
                                 Optional.empty(), Optional.empty(), Optional.empty(),
                                 Optional.empty(), Optional.empty(), Optional.empty(),
                                 Optional.empty());
        }
    }
    public record ResolutionLimits(long maximumKeyBytes, long maximumMovementEntries,
                                   long maximumMovementKeyBytes, long maximumDurations,
                                   long maximumMovementBytes, long maximumFollowingCandidates,
                                   long maximumFollowingBytes) {
        public ResolutionLimits {
            nonnegative(maximumKeyBytes, maximumMovementEntries, maximumMovementKeyBytes,
                        maximumDurations, maximumMovementBytes, maximumFollowingCandidates,
                        maximumFollowingBytes);
        }
    }
    /** Conversion payload/collection caps; standard C++ value and JVM overhead are separate. */
    public record ConversionLimits(long bytes, long keyBytes, long passes, long weights) {
        public ConversionLimits { nonnegative(bytes, keyBytes, passes, weights); }
    }
    public record
        SetupLimits(long work, long maximumHandleBytes, ConversionLimits conversion,
                    ProfileComposition.CaptureLimits capture,
                    ProfileComposition.StagingLimits staging, ResolutionLimits resolution,
                    boolean copiedInputsOnly) {
        public SetupLimits {
            nonnegative(work, maximumHandleBytes);
            Objects.requireNonNull(conversion);
            Objects.requireNonNull(capture);
            Objects.requireNonNull(staging);
            Objects.requireNonNull(resolution);
        }
        public SetupLimits(long work, long maximumHandleBytes, ConversionLimits conversion,
                           ProfileComposition.CaptureLimits capture,
                           ProfileComposition.StagingLimits staging, ResolutionLimits resolution) {
            this(work, maximumHandleBytes, conversion, capture, staging, resolution, false);
        }
    }
    /** Versioned root/profile declaration; key resolution remains native. */
    public record RepairSelection(AlgorithmKey key, long searchScratchBytes, long changedStates,
                                  Revision revision) {
        public RepairSelection(String key, long scratch, long changed, Revision revision) {
            this(AlgorithmKey.of(key), scratch, changed, revision);
        }
        public RepairSelection {
            Objects.requireNonNull(key);
            Objects.requireNonNull(revision);
            nonnegative(searchScratchBytes, changedStates);
        }
    }
    /** Request-only options; request provenance owns the revision separately. */
    public record Repair(AlgorithmKey key, long scratchBytes, long changedStates) {
        public Repair(String key, long scratch, long changed) {
            this(AlgorithmKey.of(key), scratch, changed);
        }
        public Repair {
            Objects.requireNonNull(key);
            nonnegative(scratchBytes, changedStates);
        }
    }
    public record
        Input(Settings common, Overrides profile, ProfileComposition.Revisions revisions,
              Optional<NativeSelection> selection, Optional<MovementRequest.Policy> movementPolicy,
              Policy internalPolicy, Optional<Policy> externalPolicy,
              Optional<RepairSelection> commonRepair, Optional<RepairSelection> repair,
              Optional<Overrides> composition, Optional<Overrides> commonOverrides,
              Optional<NavigationProfile.ConfigurationLimits> commonLimits,
              Optional<NavigationProfile.ConfigurationLimits> profileLimits,
              Optional<NavigationPreset> preset) {
        public Input(Settings common, Overrides profile, ProfileComposition.Revisions revisions,
                     Optional<NativeSelection> selection,
                     Optional<MovementRequest.Policy> movementPolicy, Policy internalPolicy,
                     Optional<Policy> externalPolicy, Optional<RepairSelection> commonRepair,
                     Optional<RepairSelection> repair, Optional<Overrides> composition) {
            this(common, profile, revisions, selection, movementPolicy, internalPolicy,
                 externalPolicy, commonRepair, repair, composition, Optional.empty(),
                 Optional.empty(), Optional.empty(), Optional.empty());
        }
        public Input(Settings common, Overrides profile, ProfileComposition.Revisions revisions,
                     Optional<NativeSelection> selection,
                     Optional<MovementRequest.Policy> movementPolicy, Policy internalPolicy,
                     Optional<Policy> externalPolicy, Optional<RepairSelection> commonRepair,
                     Optional<RepairSelection> repair) {
            this(common, profile, revisions, selection, movementPolicy, internalPolicy,
                 externalPolicy, commonRepair, repair, Optional.empty());
        }
        public Input {
            Objects.requireNonNull(common);
            Objects.requireNonNull(profile);
            Objects.requireNonNull(revisions);
            Objects.requireNonNull(selection);
            Objects.requireNonNull(movementPolicy);
            Objects.requireNonNull(internalPolicy);
            Objects.requireNonNull(externalPolicy);
            Objects.requireNonNull(commonRepair);
            Objects.requireNonNull(repair);
            Objects.requireNonNull(composition);
            Objects.requireNonNull(commonOverrides);
            Objects.requireNonNull(commonLimits);
            Objects.requireNonNull(profileLimits);
            Objects.requireNonNull(preset);
        }
    }
    public record RepairRequest(Revision revision, Optional<Repair> settings) {
        public RepairRequest {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(settings);
        }
    }
    /** replaceKeys=false applies patches only; definitions are still rejected by the resolver. */
    public record Request(Overrides configuration, Revision revision,
                          Optional<RepairRequest> repair, Optional<NativeSelection> movements,
                          boolean replaceKeys, Optional<MovementRequest> movementData) {
        public Request(Overrides configuration, Revision revision, Optional<RepairRequest> repair,
                       Optional<NativeSelection> movements, boolean replaceKeys) {
            this(configuration, revision, repair, movements, replaceKeys, Optional.empty());
        }
        public Request {
            Objects.requireNonNull(configuration);
            Objects.requireNonNull(revision);
            Objects.requireNonNull(repair);
            Objects.requireNonNull(movements);
            Objects.requireNonNull(movementData);
            if (movementData.isPresent() && (movements.isPresent() || replaceKeys))
                throw new IllegalArgumentException("Choose data or a captured movement selection");
            if (replaceKeys && movements.isEmpty())
                throw new IllegalArgumentException("Selection replacement needs a snapshot");
        }
    }
    public record RequestLimits(long work, long maximumHandleBytes, ConversionLimits conversion,
                                ResolutionLimits resolution) {
        public RequestLimits {
            nonnegative(work, maximumHandleBytes);
            Objects.requireNonNull(conversion);
            Objects.requireNonNull(resolution);
        }
    }
    public record
        Report(Status status, ConfigurationIssue issue, MovementRequest.Issue movementIssue,
               Optional<Throwable> cause, ProfileStatistics statistics) {}
    public record Build(Report report, Optional<NativeProfile> profile) {}
    public record Catalogue(Revision revision, List<Entry> entries, List<String> keys,
                            List<Patch> patches, NavigationProfile.SetupLimits limits) {}
    public record NavigationBuild(Report report, Optional<NativeProfile> profile,
                                  Optional<NavigationRequest.Report> requestReport) {}
    public record MovementBuild(Report report, Optional<NativeProfile> profile,
                                MovementRequest.Report requestReport) {}
    public record SectionsBuild(Report report, Optional<NativeProfile> profile,
                                NavigationSections.Report requestReport) {}
    public record SectionsPlan(Status status, long bytes, long valuesWork, long steeringWork) {}
    public record InspectionLimits(long keyBytes, long passes, long weights, long work) {
        public InspectionLimits { nonnegative(keyBytes, passes, weights, work); }
    }
    /** Copied settings; choice kind is metadata, choice() is the explicit owned capture. */
    public record
        Values(String strategy, NavigationRequest.Search search, Checks checks, Sequence sequence,
               Execution execution, long maximumPathBytes,
               Optional<IncrementalResources> incremental, Optional<SteeringSettings> steering,
               Optional<PlanSmoothing.Configuration> smoothing, Optional<Following> following,
               Optional<Avoidance> steeringAvoidance, Optional<NativeChoice.Kind> steeringChoice,
               Domains domains, Optional<CorridorSelection> routePreference,
               Optional<PartialRoutePolicy.Selection> partialRoute) {}
    public record SectionOrigin(Section section, Origin origin) {}
    public record Lineage(Revision effective, Revision common, Optional<Revision> profile,
                          Optional<Revision> request) {}
    public record Info(Values values, List<SectionOrigin> origins, Lineage lineage, long movements,
                       boolean hasMovements, Policy internalPolicy, Optional<Policy> externalPolicy,
                       Optional<Origin> repairOrigin, Optional<Revision> repairRevision,
                       Optional<MovementRequest.Policy> movementPolicy,
                       Optional<MovementRequest.Configuration> movementConfiguration,
                       NavigationSections.FollowingStatistics followingStatistics) {
        public Info { origins = List.copyOf(origins); }
    }
    public record Read(Status status, Optional<Info> info, long work) {}
    private NativeProfile(long handle) { super(handle); }
    public static Build create(Input input, SetupLimits limits) {
        return createValue(Objects.requireNonNull(input), Objects.requireNonNull(limits));
    }
    public static Build create(Input input, Catalogue catalogue, SetupLimits limits) {
        Objects.requireNonNull(input);
        if (input.selection().isPresent())
            throw new IllegalArgumentException("Choose a captured selection or catalogue inputs");
        return createCatalogueValue(input, Objects.requireNonNull(catalogue),
                                    Objects.requireNonNull(limits));
    }
    /** Capture setup and resolve under one native work/conversion grant.
     * The selection-byte cap is explicit; capture collections use limits.capture(). */
    public static Build create(Input input, BoundSelection selection, long maximumSelectionBytes,
                               SetupLimits limits) {
        Objects.requireNonNull(input);
        Objects.requireNonNull(selection);
        Objects.requireNonNull(limits);
        nonnegative(maximumSelectionBytes);
        if (input.selection().isPresent())
            throw new IllegalArgumentException(
                "Choose either a captured selection or setup inputs");
        return createSetupValue(input, selection, maximumSelectionBytes, limits);
    }
    public Build share(long maximumHandleBytes) {
        nonnegative(maximumHandleBytes);
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    public Build request(Request input, RequestLimits limits) {
        Objects.requireNonNull(input);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return requestValue(handle, input, limits);
        } finally {
            leave();
        }
    }
    /** Public request values resolve atomically through the original native owner. */
    public NavigationBuild request(NavigationRequest input, NavigationRequest.Limits limits) {
        return ProfileRequests.resolve(this, input, limits);
    }
    public MovementBuild request(NavigationRequest input, MovementRequest movements,
                                 MovementRequest.Limits limits) {
        return ProfileRequests.resolve(this, input, movements, limits);
    }
    public SectionsBuild request(NavigationRequest input, NavigationSections sections,
                                 NavigationSections.Limits limits) {
        return ProfileRequests.resolve(this, input, sections, Optional.empty(), limits);
    }
    public SectionsBuild request(NavigationRequest input, NavigationSections sections,
                                 MovementRequest movements, NavigationSections.Limits limits) {
        return ProfileRequests.resolve(this, input, sections, Optional.of(movements), limits);
    }
    SectionsPlan sectionsPlan(NavigationSections.Limits limits) {
        long handle = enter();
        try {
            return sectionsPlanValue(handle, limits);
        } finally {
            leave();
        }
    }
    MovementRequest.Configuration inspectMovementConfiguration() {
        long handle = enter();
        try {
            return inspectMovementConfigurationValue(handle);
        } finally {
            leave();
        }
    }
    public Optional<MovementRequest.Configuration> movementConfiguration(boolean repair) {
        long handle = enter();
        try {
            return movementConfigurationValue(handle, repair);
        } finally {
            leave();
        }
    }
    MovementLookup findMovement(String key, MovementView view, long maximumWork,
                                MovementCatalogue.InspectionLimits limits) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(view);
        Objects.requireNonNull(limits);
        if (maximumWork < 0)
            throw new IllegalArgumentException("Negative movement inspection work cap");
        long handle = enter();
        try {
            return findMovementValue(handle, key, view == MovementView.REPAIR, maximumWork, limits);
        } finally {
            leave();
        }
    }
    /** Fixed copied provenance/resource facts, independent of keys, guards and table lengths. */
    public Optional<NavigationRequest.Configuration> navigationConfiguration(boolean repair) {
        long handle = enter();
        try {
            return navigationConfigurationValue(handle, repair);
        } finally {
            leave();
        }
    }
    public Report inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    public Read read(boolean repair, InspectionLimits limits) {
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return readValue(handle, repair, limits);
        } finally {
            leave();
        }
    }
    MovementRead movementAt(long index, MovementView view, long maximumWork,
                            MovementCatalogue.InspectionLimits limits) {
        Objects.requireNonNull(view);
        Objects.requireNonNull(limits);
        if (maximumWork < 0)
            throw new IllegalArgumentException("Negative movement inspection work cap");
        long handle = enter();
        try {
            return movementAtValue(handle, index, view == MovementView.REPAIR, maximumWork, limits);
        } finally {
            leave();
        }
    }
    MovementModel.Build modelAt(long index, MovementView view, ModelCaptureLimits limits) {
        Objects.requireNonNull(view);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return modelAtValue(handle, index, view == MovementView.REPAIR, limits.work(),
                                limits.maximumHandleBytes(), limits.maximumWireBytes());
        } finally {
            leave();
        }
    }
    public NativeChoice.Build choice(boolean repair, long maximumHandleBytes) {
        nonnegative(maximumHandleBytes);
        long handle = enter();
        try {
            return choiceValue(handle, repair, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    public BoundChoices.Read choice(boolean repair, long maximumHandleBytes,
                                    NativeChoice.InspectionLimits limits) {
        return BoundChoices.capture(() -> choice(repair, maximumHandleBytes), limits);
    }
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host) {
        return prepareSteeringPhase(request, host, null);
    }
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host,
                                                          SteeringPhase.Boundary boundary) {
        return BoundPhase.prepareProfile(this, request, host, boundary, null);
    }
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringRecipe recipe,
                                                          SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host) {
        return prepareSteeringPhase(recipe, request, host, null);
    }
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringRecipe recipe,
                                                          SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host,
                                                          SteeringPhase.Boundary boundary) {
        return BoundPhase.prepareProfile(this, request, host, boundary,
                                         Objects.requireNonNull(recipe));
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    void checkAnchors(Runnable checks) {
        enter();
        try {
            checkOpeningAnchors(checks);
        } finally {
            leave();
        }
    }
    static void checkOpeningAnchors(Runnable checks) { checkAnchorsValue(checks); }
    private static void nonnegative(long... values) {
        for (long value : values)
            if (value < 0)
                throw new IllegalArgumentException("Negative profile quota");
    }
    private static native Build createValue(Input input, SetupLimits limits);
    private static native Build createSetupValue(Input input, BoundSelection selection,
                                                 long maximumSelectionBytes, SetupLimits limits);
    private static native Build createCatalogueValue(Input input, Catalogue catalogue,
                                                     SetupLimits limits);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native Build requestValue(long handle, Request input, RequestLimits limits);
    private static native Report inspectValue(long handle);
    private static native Read readValue(long handle, boolean repair, InspectionLimits limits);
    private static native MovementRead movementAtValue(long handle, long index, boolean repair,
                                                       long maximumWork,
                                                       MovementCatalogue.InspectionLimits limits);
    private static native MovementModel.Build modelAtValue(long handle, long index, boolean repair,
                                                           long work, long maximumHandleBytes,
                                                           long maximumWireBytes);
    private static native NativeChoice.Build choiceValue(long handle, boolean repair,
                                                         long maximumHandleBytes);
    private static native void destroyValue(long handle);
    private static native void checkAnchorsValue(Runnable checks);
    private static native SectionsPlan sectionsPlanValue(long handle,
                                                         NavigationSections.Limits limits);
    private static native Optional<NavigationRequest.Configuration>
    navigationConfigurationValue(long handle, boolean repair);
    private static native MovementRequest.Configuration
    inspectMovementConfigurationValue(long handle);
    private static native Optional<MovementRequest.Configuration>
    movementConfigurationValue(long handle, boolean repair);
    private static native MovementLookup
    findMovementValue(long handle, String key, boolean repair, long maximumWork,
                      MovementCatalogue.InspectionLimits limits);
}
