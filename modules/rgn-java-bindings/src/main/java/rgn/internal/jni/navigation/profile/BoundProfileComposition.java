// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.Supplier;

import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.navigation.SmoothingSelection;
import rgn.motion.following.PathFollowing.AdaptiveSettings;
import rgn.motion.following.ProfileFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.PlanSmoothing.Strategy;
import rgn.motion.smoothing.ProfileSmoothing;
import rgn.motion.steering.ProfileSteering;
import rgn.motion.steering.SteeringChoice;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Avoidance;
import rgn.navigation.configuration.NavigationSections.Axes;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.Following;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.execution.ProfileExecution;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.ProfileComposition.Settings;
import rgn.navigation.search.CorridorSelection;
import rgn.navigation.configuration.PartialRoutePolicy;
import rgn.navigation.search.ProfileRouting;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;

/** Java setup acquisition only. Canonical resolution/physics remain native. */
final class BoundProfileComposition implements ProfileRouting, ProfileSmoothing, ProfileSteering,
                                               ProfileFollowing, ProfileExecution, AutoCloseable {
    final Settings settings;
    private final BoundProfileBuilder parent;
    private final Thread owner = Thread.currentThread();
    private final List<AlgorithmKey> passes = new ArrayList<>();
    private AlgorithmKey search, repair;
    private NativeProfile.Domains commonDomains, routingDomains;
    private CorridorSelection routePreference;
    private PartialRoutePolicy partialRoute;
    private Search searchLimits;
    private long repairScratch, repairChanged, literalBytes;
    private Revision repairRevision;
    private PlanSmoothing.Parameters smoothing;
    private NativeChoice choice;
    private NativeChoice commonChoice;
    private NavigationSections common;
    private NavigationProfile.ConfigurationLimits commonLimits;
    private SteeringSettings steering;
    private Avoidance avoidance;
    private NativeChoice steeringChoice;
    private ProfileFollowing.Parameters following;
    private boolean followingProgram;
    private String followingKey;
    private List<Double> followingWeights = List.of();
    private boolean followingWeightsSpecified;
    private Axes followingAxes;
    private AdaptiveSettings followingAdaptive;
    private long guideRecovery;
    private Execution execution;
    private boolean sealed, busy, fault;

    BoundProfileComposition(BoundProfileBuilder parent, Settings settings) {
        this.parent = parent;
        this.settings = Objects.requireNonNull(settings);
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new IllegalStateException("Profile composition belongs to another thread");
    }
    void requireSetup() {
        requireOwner();
        if (busy) {
            fault = true;
            throw new IllegalStateException("Reentrant profile composition");
        }
        if (sealed)
            throw new IllegalStateException("Profile composition is closed");
    }
    void mutate(Runnable operation) {
        requireSetup();
        busy = true;
        try {
            operation.run();
            checkFault();
        } catch (RuntimeException | Error failure) {
            sealed = true;
            try {
                releaseChoices();
            } catch (RuntimeException | Error cleanup) {
                failure.addSuppressed(cleanup);
            }
            clearValues();
            parent.clearData();
            throw failure;
        } finally {
            busy = false;
        }
    }
    void checkFault() {
        if (fault)
            throw new IllegalStateException("Reentrant profile composition");
    }
    void beginResolve() {
        requireSetup();
        sealed = busy = true;
    }
    void finishResolve() {
        busy = false;
        try {
            releaseChoices();
        } finally {
            clearValues();
        }
    }
    private void clearValues() {
        passes.clear();
        search = repair = null;
        commonDomains = routingDomains = null;
        routePreference = null;
        partialRoute = null;
        searchLimits = null;
        repairRevision = null;
        smoothing = null;
        steering = null;
        common = null;
        commonLimits = null;
        avoidance = null;
        literalBytes = 0;
        following = null;
        followingKey = null;
        followingWeights = List.of();
        followingWeightsSpecified = false;
        followingAxes = null;
        followingProgram = false;
        guideRecovery = 0;
        execution = null;
    }
    private void releaseChoice() {
        if (choice != null) {
            choice.close();
            choice = null;
        }
    }
    private void releaseSteeringChoice() {
        if (steeringChoice != null) {
            steeringChoice.close();
            steeringChoice = null;
        }
    }
    private void releaseChoices() {
        // Three structural roles. A refused retirement keeps its field owned for close
        // after the outer call; attempt every other role before rethrowing.
        Throwable failure = null;
        for (int role = 0; role < 3; ++role) {
            try {
                switch (role) {
                case 0 -> releaseChoice();
                case 1 -> releaseSteeringChoice();
                case 2 -> {
                    if (commonChoice != null) {
                        commonChoice.close();
                        commonChoice = null;
                    }
                }
                }
            } catch (RuntimeException | Error thrown) {
                if (failure == null)
                    failure = thrown;
                else
                    failure.addSuppressed(thrown);
            }
        }
        if (failure instanceof RuntimeException thrown)
            throw thrown;
        if (failure instanceof Error thrown)
            throw thrown;
    }
    NativeChoice commonChoice() { return commonChoice; }
    NavigationSections common() { return common; }
    void commonRoutingDomains(Domain[] domains) {
        mutate(() -> commonDomains = ProfileInputs.domains(domains));
    }
    NativeProfile.Domains commonRoutingDomains() { return commonDomains; }
    NativeProfile.Domains routingDomains() { return routingDomains; }
    @Override
    public ProfileRouting domains(Domain... domains) {
        mutate(() -> routingDomains = ProfileInputs.domains(domains));
        return this;
    }
    @Override
    public ProfileRouting preference(CorridorSelection value) {
        mutate(() -> routePreference = Objects.requireNonNull(value));
        return this;
    }
    @Override
    public ProfileRouting partialRoute(PartialRoutePolicy value) {
        mutate(() -> partialRoute = Objects.requireNonNull(value));
        return this;
    }
    NavigationProfile.ConfigurationLimits commonLimits() { return commonLimits; }
    void common(NavigationSections value, NavigationProfile.ConfigurationLimits limits) {
        mutate(() -> {
            Objects.requireNonNull(value);
            Objects.requireNonNull(limits);
            var selected = value.steeringChoice().orElse(null);
            var captured = selected == null
                               ? null
                               : ProfileInputs.capture(selected, settings.maximumWireBytes());
            var previous = commonChoice;
            commonChoice = captured;
            common = value;
            commonLimits = limits;
            if (previous != null)
                previous.close();
        });
    }
    void captureChoice(NavigationSections value) {
        var selected = value.steeringChoice().orElse(null);
        var captured =
            selected == null ? null : ProfileInputs.capture(selected, settings.maximumWireBytes());
        var previous = choice;
        choice = captured;
        if (previous != null)
            previous.close();
    }
    NativeChoice choice() { return choice; }
    NativeChoice steeringChoice() { return steeringChoice; }
    ProfileSteering steering(SteeringSettings value) {
        mutate(() -> {
            if (steering != null)
                throw new IllegalStateException("Steering is already declared");
            steering = Objects.requireNonNull(value);
        });
        return this;
    }
    @Override
    public ProfileSteering recipe(SteeringRecipe value) {
        return choice(value);
    }
    @Override
    public ProfileSteering program(SteeringProgram value) {
        return choice(value);
    }
    private ProfileSteering choice(SteeringChoice value) {
        mutate(() -> {
            requireSteering();
            var acquired =
                ProfileInputs.capture(Objects.requireNonNull(value), settings.maximumWireBytes());
            var previous = steeringChoice;
            steeringChoice = acquired;
            if (previous != null)
                previous.close();
        });
        return this;
    }
    @Override
    public ProfileSteering avoidance(Avoidance value) {
        mutate(() -> {
            requireSteering();
            avoidance = Objects.requireNonNull(value);
        });
        return this;
    }
    private void requireSteering() {
        if (steering == null)
            throw new IllegalStateException("Steering settings are missing");
    }
    ProfileFollowing following(ProfileFollowing.Parameters value) {
        mutate(() -> {
            if (following != null)
                throw new IllegalStateException("Following is already declared");
            following = Objects.requireNonNull(value);
        });
        return this;
    }
    private void requireFollowing() {
        if (following == null)
            throw new IllegalStateException("Following parameters are missing");
    }
    private long addedKeyBytes(String key, boolean empty) {
        Objects.requireNonNull(key);
        if (empty && key.isEmpty())
            return 0;
        long bytes = ProfileInputs.keyBytes(key, settings.staging().maximumKeyBytes());
        if (bytes > settings.staging().maximumKeyBytes() - literalBytes)
            throw ProfileInputs.inputLimit();
        return bytes;
    }
    @Override
    public ProfileFollowing linear(String key) {
        mutate(() -> {
            requireFollowing();
            if (followingKey != null || followingProgram)
                throw new IllegalStateException("Following strategy is already declared");
            long bytes = addedKeyBytes(key, false);
            followingKey = key;
            literalBytes += bytes;
        });
        return this;
    }
    @Override
    public ProfileFollowing useSteeringProgram() {
        mutate(() -> {
            requireFollowing();
            if (followingKey != null || followingProgram)
                throw new IllegalStateException("Following strategy is already declared");
            followingProgram = true;
        });
        return this;
    }
    @Override
    public ProfileFollowing weights(List<Double> values) {
        mutate(() -> {
            requireFollowing();
            Objects.requireNonNull(values);
            if (followingWeightsSpecified)
                throw new IllegalStateException("Following weights are already declared");
            if (values.size() > settings.staging().maximumFollowingWeights() ||
                values.size() > following.limits().maximumCandidates() ||
                values.size() > settings.maximumWireBytes() / Double.BYTES)
                throw ProfileInputs.inputLimit();
            // W values: O(W) setup time and retained references, bounded before copy.
            // Native payload/work and VM controls are separate; no agent state is shared.
            followingWeights = BoundProfileBuilder.capture(
                values, Math.min(settings.staging().maximumFollowingWeights(),
                                 Math.min(following.limits().maximumCandidates(),
                                          settings.maximumWireBytes() / Double.BYTES)));
            followingWeightsSpecified = true;
        });
        return this;
    }
    @Override
    public ProfileFollowing axes(Axes value) {
        mutate(() -> {
            requireFollowing();
            Objects.requireNonNull(value);
            if (followingAxes != null)
                throw new IllegalStateException("Following axes are already declared");
            long bytes = addedKeyBytes(value.radial().orElse(""), true);
            bytes = Math.addExact(bytes, addedKeyBytes(value.tangential().orElse(""), true));
            bytes = Math.addExact(bytes, addedKeyBytes(value.facing(), false));
            if (bytes > settings.staging().maximumKeyBytes() - literalBytes)
                throw ProfileInputs.inputLimit();
            followingAxes = value;
            literalBytes += bytes;
        });
        return this;
    }
    @Override
    public ProfileFollowing adaptive(AdaptiveSettings value) {
        mutate(() -> {
            requireFollowing();
            if (followingAdaptive != null)
                throw new IllegalStateException("Adaptive following is already declared");
            followingAdaptive = Objects.requireNonNull(value);
        });
        return this;
    }
    @Override
    public ProfileFollowing guideRecovery(long maximumPhases) {
        mutate(() -> {
            requireFollowing();
            if (maximumPhases < 0)
                throw new IllegalArgumentException("Recovery limit must be nonnegative");
            guideRecovery = maximumPhases;
        });
        return this;
    }
    ProfileExecution execution(Execution value) {
        mutate(() -> {
            if (execution != null)
                throw new IllegalStateException("Execution is already declared");
            execution = Objects.requireNonNull(value);
        });
        return this;
    }
    @Override
    public ProfileExecution recovery(NavigationRecovery value) {
        mutate(() -> {
            if (execution == null)
                throw new IllegalStateException("Execution parameters are missing");
            execution = new Execution(execution.positionError(), execution.velocityError(),
                                      execution.timeError(), execution.maximumStep(),
                                      execution.samplingBytes(),
                                      Optional.of(Objects.requireNonNull(value)));
        });
        return this;
    }
    private NavigationSections additions() {
        if (steering == null && following == null && execution == null)
            return null;
        var values = NavigationSections.builder();
        if (steering != null)
            values.steering(steering);
        if (avoidance != null)
            values.steeringAvoidance(avoidance);
        if (following != null) {
            var caps = following.limits();
            var axes = followingAxes;
            if (axes != null && axes.frame().isEmpty() && parent.orientation != null)
                axes = new Axes(axes.radial(), axes.tangential(), axes.facing(),
                                axes.facingTarget(), axes.tangentNormal(), axes.facingNormal(),
                                axes.reversalAxis(), Optional.of(parent.orientation.frame()));
            values.following(new Following(Optional.ofNullable(followingKey),
                                           followingWeights,
                                           following.lookAheadDistance(),
                                           following.maximumPhaseCost(),
                                           caps.maximumLookAheadPhases(),
                                           caps.maximumModels(),
                                           caps.maximumFixedJunctions(),
                                           caps.maximumCandidates(),
                                           caps.maximumKeyBytes(),
                                           caps.scratchBytes(),
                                           caps.policyBytes(),
                                           guideRecovery,
                                           Optional.ofNullable(axes),
                                           following.avoidance(),
                                           followingProgram,
                                           Optional.ofNullable(followingAdaptive)));
        }
        if (execution != null)
            values.execution(execution);
        return values.build();
    }
    void replaceKey(AlgorithmKey previous, AlgorithmKey value) {
        long retained =
            literalBytes - (previous == null ? 0 : ProfileInputs.retainedBytes(previous));
        if (value.minimumRetainedBytes() > settings.staging().maximumKeyBytes() - retained)
            throw ProfileInputs.inputLimit();
        long bytes = ProfileInputs.retainedBytes(value);
        if (bytes > settings.staging().maximumKeyBytes() - retained)
            throw ProfileInputs.inputLimit();
        literalBytes = retained + bytes;
    }
    @Override
    public ProfileRouting search(String key, Search limits) {
        return selectSearch(() -> AlgorithmKey.of(key), limits);
    }
    @Override
    public ProfileRouting search(SearchStrategy strategy, Search limits) {
        return selectSearch(() -> AlgorithmKey.of(strategy), limits);
    }
    private ProfileRouting selectSearch(Supplier<AlgorithmKey> selection, Search limits) {
        mutate(() -> {
            Objects.requireNonNull(limits);
            var key = selection.get();
            replaceKey(search, key);
            search = key;
            searchLimits = limits;
        });
        return this;
    }
    @Override
    public ProfileRouting commonRepair(String key, long scratch, long changed, Revision revision) {
        parent.captureCommonRepair(
            () -> new NativeProfile.RepairSelection(key, scratch, changed, revision));
        return this;
    }
    @Override
    public ProfileRouting commonRepair(RepairSettings value) {
        parent.commonRepair(value);
        return this;
    }
    @Override
    public ProfileRouting repair(String key, long scratch, long changed, Revision revision) {
        mutate(() -> selectRepair(AlgorithmKey.of(key), scratch, changed, revision));
        return this;
    }
    @Override
    public ProfileRouting repair(RepairSettings value) {
        mutate(() -> {
            Objects.requireNonNull(value);
            selectRepair(AlgorithmKey.of(value.strategy()), value.searchScratchBytes(),
                         value.changedStates(), value.revision());
        });
        return this;
    }
    private void selectRepair(AlgorithmKey key, long scratch, long changed, Revision revision) {
        Objects.requireNonNull(revision);
        if (scratch < 0 || changed < 0)
            throw new IllegalArgumentException("Negative repair limits");
        replaceKey(repair, key);
        repair = key;
        repairScratch = scratch;
        repairChanged = changed;
        repairRevision = revision;
    }
    ProfileSmoothing smoothing(PlanSmoothing.Parameters value) {
        mutate(() -> {
            if (smoothing != null)
                throw new IllegalStateException("Smoothing is already declared");
            smoothing = Objects.requireNonNull(value);
        });
        return this;
    }
    @Override
    public ProfileSmoothing then(String key) {
        return append(() -> AlgorithmKey.of(key));
    }
    @Override
    public ProfileSmoothing then(Strategy strategy) {
        return append(() -> AlgorithmKey.of(strategy));
    }
    private ProfileSmoothing append(Supplier<AlgorithmKey> selection) {
        mutate(() -> {
            var key = selection.get();
            if (smoothing == null)
                throw new IllegalStateException("Smoothing parameters are missing");
            if (passes.size() >= settings.staging().maximumPasses() ||
                passes.size() >= smoothing.limits().maximumPasses())
                throw ProfileInputs.inputLimit();
            replaceKey(null, key);
            // P passes: amortized O(1) reference append; native key characters
            // are copied/charged only by the native terminal. VM metadata and
            // shared host strings are not PMR bytes. Count bounded before growth.
            passes.add(key);
        });
        return this;
    }
    NativeProfile.Overrides input() {
        var values = additions();
        return new NativeProfile.Overrides(
            Optional.ofNullable(search), Optional.ofNullable(searchLimits), Optional.empty(),
            Optional.empty(), values == null ? Optional.empty() : values.execution(),
            OptionalLong.empty(), Optional.empty(), Optional.ofNullable(steering),
            smoothing == null ? Optional.empty()
                              : Optional.of(new SmoothingSelection(smoothing, passes)),
            values == null ? Optional.empty() : values.following(), Optional.ofNullable(avoidance),
            Optional.ofNullable(steeringChoice), Optional.ofNullable(routingDomains),
            Optional.ofNullable(routePreference),
            Optional.ofNullable(partialRoute).map(NativeProfile.PartialPolicy::of));
    }
    NativeProfile.RepairSelection repairSelection() {
        return repair == null ? null
                              : new NativeProfile.RepairSelection(repair, repairScratch,
                                                                  repairChanged, repairRevision);
    }
    @Override
    public NavigationProfile.Builder end() {
        requireSetup();
        return parent;
    }
    @Override
    public void close() {
        requireOwner();
        if (busy) {
            fault = true;
            throw new IllegalStateException("Reentrant profile composition close");
        }
        sealed = true;
        finishResolve();
    }
}
