// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.profile;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.function.Supplier;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.profile.ProfileCompositionWire.Input;
import rgn.internal.transport.search.NavigationAlgorithmKey;
import rgn.internal.transport.steering.NativeSteeringChoice;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.smoothing.PlanSmoothing.Parameters;
import rgn.motion.smoothing.PlanSmoothing.Strategy;
import rgn.motion.smoothing.ProfileSmoothing;
import rgn.motion.steering.ProfileSteering;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringChoice;
import rgn.motion.steering.SteeringProgram;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Avoidance;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.ProfileComposition.Settings;
import rgn.navigation.search.ProfileRouting;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;

/** Java setup acquisition only. Canonical resolution/physics remain native. */
final class ProfileCompositionState
    implements ProfileRouting, ProfileSmoothing, ProfileSteering, AutoCloseable {
    final Settings settings;
    private final NativeProfileBuilder parent;
    private final Thread owner = Thread.currentThread();
    private final List<NavigationAlgorithmKey> passes = new ArrayList<>();
    private NavigationAlgorithmKey search, repair;
    private Search searchLimits;
    private long repairScratch, repairChanged, literalBytes;
    private Revision repairRevision;
    private Parameters smoothing;
    private SteeringChoice choice;
    private SteeringChoice commonChoice;
    private SteeringSettings commonSettings;
    private SteeringSettings steering;
    private Avoidance avoidance;
    private SteeringChoice steeringChoice;
    private boolean sealed, busy, fault;

    ProfileCompositionState(NativeProfileBuilder parent, Settings settings) {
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
            if (failure instanceof SteeringWire.Failure refused)
                throw new PlanningException(new Report(refused.status, 0, 0, 0, 0), refused);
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
        searchLimits = null;
        repairRevision = null;
        smoothing = null;
        steering = null;
        commonSettings = null;
        avoidance = null;
        literalBytes = 0;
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
    SteeringChoice commonChoice() {
        return commonChoice;
    }
    SteeringSettings commonSettings() {
        return commonSettings;
    }
    void commonSteering(SteeringSettings value, SteeringChoice choice) {
        mutate(() -> {
            Objects.requireNonNull(value);
            var captured = NativeSteeringChoice.share(Objects.requireNonNull(choice),
                                                      settings.maximumWireBytes());
            var previous = commonChoice;
            commonChoice = captured;
            commonSettings = Objects.requireNonNull(value);
            if (previous != null)
                previous.close();
        });
    }
    void captureChoice(NavigationSections value) {
        var selected = value.steeringChoice().orElse(null);
        var captured = selected == null
                           ? null
                           : NativeSteeringChoice.share(selected, settings.maximumWireBytes());
        var previous = choice;
        choice = captured;
        if (previous != null)
            previous.close();
    }
    SteeringChoice choice() {
        return choice;
    }
    SteeringChoice steeringChoice() {
        return steeringChoice;
    }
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
            var acquired = NativeSteeringChoice.share(Objects.requireNonNull(value),
                                                      settings.maximumWireBytes());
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
    private NavigationSections additions() {
        if (steering == null)
            return null;
        var values = NavigationSections.builder().steering(steering);
        if (steeringChoice != null)
            values.steeringChoice(steeringChoice);
        if (avoidance != null)
            values.steeringAvoidance(avoidance);
        return values.build();
    }
    long changedStates() {
        return repair == null ? 0 : repairChanged;
    }
    boolean hasRepair() {
        return repair != null;
    }
    private void replaceKey(NavigationAlgorithmKey previous, NavigationAlgorithmKey value) {
        long retained = literalBytes - (previous == null ? 0 : previous.retainedBytes());
        if (value.minimumRetainedBytes() > settings.staging().maximumKeyBytes() - retained)
            throw BindingFailures.inputLimit();
        long bytes = value.retainedBytes();
        if (bytes > settings.staging().maximumKeyBytes() - retained)
            throw BindingFailures.inputLimit();
        literalBytes = retained + bytes;
    }
    @Override
    public ProfileRouting search(String key, Search limits) {
        return selectSearch(() -> NavigationAlgorithmKey.of(key), limits);
    }
    @Override
    public ProfileRouting search(SearchStrategy strategy, Search limits) {
        return selectSearch(() -> NavigationAlgorithmKey.of(strategy), limits);
    }
    private ProfileRouting selectSearch(Supplier<NavigationAlgorithmKey> selection, Search limits) {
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
    public ProfileRouting repair(String key, long scratch, long changed, Revision revision) {
        mutate(() -> selectRepair(NavigationAlgorithmKey.of(key), scratch, changed, revision));
        return this;
    }
    @Override
    public ProfileRouting repair(RepairSettings value) {
        mutate(() -> {
            Objects.requireNonNull(value);
            selectRepair(NavigationAlgorithmKey.of(value.strategy()), value.searchScratchBytes(),
                         value.changedStates(), value.revision());
        });
        return this;
    }
    private void selectRepair(NavigationAlgorithmKey key, long scratch, long changed,
                              Revision revision) {
        Objects.requireNonNull(revision);
        if (scratch < 0 || changed < 0)
            throw new IllegalArgumentException("Negative repair limits");
        replaceKey(repair, key);
        repair = key;
        repairScratch = scratch;
        repairChanged = changed;
        repairRevision = revision;
    }
    ProfileSmoothing smoothing(Parameters value) {
        mutate(() -> {
            if (smoothing != null)
                throw new IllegalStateException("Smoothing is already declared");
            smoothing = Objects.requireNonNull(value);
        });
        return this;
    }
    @Override
    public ProfileSmoothing then(String key) {
        return append(() -> NavigationAlgorithmKey.of(key));
    }
    @Override
    public ProfileSmoothing then(Strategy strategy) {
        return append(() -> NavigationAlgorithmKey.of(strategy));
    }
    private ProfileSmoothing append(Supplier<NavigationAlgorithmKey> selection) {
        mutate(() -> {
            var key = selection.get();
            if (smoothing == null)
                throw new IllegalStateException("Smoothing parameters are missing");
            if (passes.size() >= settings.staging().maximumPasses() ||
                passes.size() >= smoothing.limits().maximumPasses())
                throw BindingFailures.inputLimit();
            replaceKey(null, key);
            // P passes: amortized O(1) reference append; native key characters
            // are copied/charged only by the native terminal. VM metadata and
            // shared host strings are not PMR bytes. Count bounded before growth.
            passes.add(key);
        });
        return this;
    }
    Input input() {
        return new Input(settings, search, searchLimits, repair, repairScratch, repairChanged,
                         repairRevision, smoothing, passes, additions());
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
