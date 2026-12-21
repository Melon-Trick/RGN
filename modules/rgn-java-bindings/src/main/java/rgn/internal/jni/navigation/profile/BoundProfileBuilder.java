// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.function.Supplier;

import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.movement.catalogue.BoundSelection;
import rgn.internal.jni.navigation.profile.NativeProfile.RepairSelection;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.navigation.AlgorithmKey;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing;
import rgn.motion.following.ProfileFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.ProfileSmoothing;
import rgn.motion.steering.ProfileSteering;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.ProfileExecution;
import rgn.navigation.profile.NavigationPreset;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.CatalogueMove;
import rgn.navigation.profile.NavigationProfile.ConfigurationLimits;
import rgn.navigation.profile.NavigationProfile.Limits;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.NavigationProfile.SetupLimits;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.ProfileRouting;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** One setup owner; only the native terminal resolves configuration and physics. */
public final class BoundProfileBuilder implements NavigationProfile.Builder {
    List<CatalogueMove> catalogue;
    List<String> selection;
    BoundSelection movementSelection;
    SearchStrategy strategy;
    PreparationSettings execution;
    Limits limits;
    PlanSmoothing.Settings smoothing;
    PathFollowing.Settings following;
    OrientedFollowing.Policy orientation;
    RepairSettings repair;
    RepairSelection commonRepair, profileRepair;
    NavigationPreset preset;
    NavigationSections configuration;
    ConfigurationLimits configurationLimits;
    MovementRequest.Policy movementRequestPolicy;
    NavigationSections.Policy sectionRequestPolicy;
    NavigationRequest.Policy requestPolicy = new NavigationRequest.Policy(false, false);
    final BoundProfileComposition composition;
    private boolean closed;
    private NativeChoice capturedChoice;
    private final Thread owner = Thread.currentThread();
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new IllegalStateException("Profile builder belongs to another thread");
    }

    public BoundProfileBuilder(ProfileComposition.Settings settings) {
        composition = settings == null ? null : new BoundProfileComposition(this, settings);
    }
    private BoundProfileBuilder change(Runnable operation) {
        requireOwner();
        if (closed)
            throw new IllegalStateException("Profile builder is closed");
        if (composition == null)
            operation.run();
        else
            composition.mutate(operation);
        return this;
    }
    static <T> List<T> capture(List<? extends T> input, long maximum) {
        int count = input.size();
        if (count < 0)
            throw ProfileInputs.failed(Status.INVALID);
        if (count > maximum)
            throw ProfileInputs.inputLimit();
        var result = new ArrayList<T>(count);
        // N entries: O(N) bounded reference snapshot. Do not trust an arbitrary
        // input toArray allocation. Host getters/callback costs and VM overhead
        // are separate; input stays unchanged through capture, as in C++.
        for (int index = 0; index < count; ++index)
            result.add(Objects.requireNonNull(input.get(index)));
        if (input.size() != count)
            throw new IllegalStateException("Profile input changed during capture");
        return List.copyOf(result);
    }
    @Override
    public BoundProfileBuilder movements(List<? extends CatalogueMove> available,
                                         List<String> selected) {
        return change(() -> {
            List<CatalogueMove> entries =
                composition == null ? capture(available, Integer.MAX_VALUE)
                                    : capture(available, composition.settings.setup().entries());
            var keys =
                composition == null
                    ? capture(selected, Integer.MAX_VALUE)
                    : capture(selected,
                              Math.min(composition.settings.setup().entries(),
                                       composition.settings.capture().maximumMovementItems()));
            if (composition != null) {
                long cap = composition.settings.setup().keyBytes();
                for (var entry : entries)
                    ProfileInputs.keyBytes(entry.key(), cap);
                for (var key : keys)
                    ProfileInputs.keyBytes(key, cap);
            }
            releaseMovementSelection();
            catalogue = entries;
            selection = keys;
        });
    }
    @Override
    public BoundProfileBuilder movements(MovementCatalogue.Selection selected) {
        return change(() -> {
            var captured = BoundSelection.copy(selected);
            boolean retained = false;
            try {
                var keys = captured.keys();
                var patches = captured.patches();
                if (composition != null) {
                    long maximum = Math.min(composition.settings.setup().entries(),
                                            composition.settings.capture().maximumMovementItems());
                    if (keys.size() > maximum || patches.size() > maximum)
                        throw ProfileInputs.inputLimit();
                    long cap = composition.settings.setup().keyBytes();
                    for (var key : keys)
                        ProfileInputs.keyBytes(key, cap);
                    for (var patch : patches)
                        ProfileInputs.keyBytes(patch.values().key(), cap);
                }
                releaseMovementSelection();
                movementSelection = captured;
                catalogue = null;
                selection = keys;
                retained = true;
            } finally {
                if (!retained)
                    captured.close();
            }
        });
    }
    @Override
    public BoundProfileBuilder preset(NavigationPreset value) {
        return change(() -> {
            if (preset != null)
                throw new IllegalStateException("Profile already has a preset");
            preset = Objects.requireNonNull(value);
        });
    }
    @Override
    public BoundProfileBuilder routing(SearchStrategy value) {
        return change(() -> strategy = Objects.requireNonNull(value));
    }
    @Override
    public ProfileRouting routing() {
        requireComposition();
        composition.requireSetup();
        return composition;
    }
    private void requireComposition() {
        if (composition == null)
            throw new IllegalStateException("Use the composed profile factory for subchains");
    }
    @Override
    public BoundProfileBuilder execution(PreparationSettings value) {
        return change(() -> execution = Objects.requireNonNull(value));
    }
    @Override
    public ProfileExecution execution(NavigationSections.Execution value) {
        requireComposition();
        return composition.execution(value);
    }
    @Override
    public ProfileFollowing following(ProfileFollowing.Parameters value) {
        requireComposition();
        return composition.following(value);
    }
    @Override
    public BoundProfileBuilder limits(Limits value) {
        return change(() -> limits = Objects.requireNonNull(value));
    }
    @Override
    public BoundProfileBuilder smoothing(PlanSmoothing.Settings value) {
        return change(() -> smoothing = Objects.requireNonNull(value));
    }
    @Override
    public ProfileSmoothing smoothing(PlanSmoothing.Parameters value) {
        requireComposition();
        return composition.smoothing(value);
    }
    @Override
    public ProfileSteering steering(SteeringSettings value) {
        requireComposition();
        return composition.steering(value);
    }
    @Override
    public BoundProfileBuilder following(PathFollowing.Settings value) {
        return change(() -> {
            following = Objects.requireNonNull(value);
            orientation = null;
        });
    }
    @Override
    public BoundProfileBuilder orientedFollowing(OrientedFollowing.Policy value) {
        return change(() -> {
            orientation = Objects.requireNonNull(value);
            following = null;
        });
    }
    @Override
    public BoundProfileBuilder configuration(NavigationSections value, ConfigurationLimits caps) {
        return change(() -> {
            Objects.requireNonNull(value);
            Objects.requireNonNull(caps);
            if (composition != null)
                composition.captureChoice(value);
            else {
                var selected = value.steeringChoice().orElse(null);
                // Fixed control descriptor only, not a behavioral quota/default.
                var captured = selected == null ? null : ProfileInputs.capture(selected);
                var previous = capturedChoice;
                capturedChoice = captured;
                if (previous != null)
                    previous.close();
            }
            configuration = value;
            configurationLimits = caps;
        });
    }
    NativeChoice choice() { return composition == null ? capturedChoice : composition.choice(); }
    @Override
    public BoundProfileBuilder common(NavigationSections value, ConfigurationLimits limits) {
        requireComposition();
        composition.common(value, limits);
        return this;
    }
    @Override
    public BoundProfileBuilder commonRoutingDomains(Domain... domains) {
        requireComposition();
        composition.commonRoutingDomains(domains);
        return this;
    }
    private void accountKey(RepairSelection previous, RepairSelection next) {
        if (composition != null)
            composition.replaceKey(previous == null ? null : previous.key(), next.key());
    }
    @Override
    public BoundProfileBuilder repair(NavigationProfile.RepairSelection value) {
        return change(() -> {
            Objects.requireNonNull(value);
            var next = new RepairSelection(AlgorithmKey.of(value.key()), value.searchScratchBytes(),
                                           value.changedStates(), value.revision());
            accountKey(profileRepair, next);
            profileRepair = next;
        });
    }
    @Override
    public BoundProfileBuilder commonRepair(NavigationProfile.RepairSelection value) {
        return captureCommonRepair(
            ()
                -> new RepairSelection(value.key(), value.searchScratchBytes(),
                                       value.changedStates(), value.revision()));
    }
    @Override
    public BoundProfileBuilder commonRepair(RepairSettings value) {
        return captureCommonRepair(()
                                       -> new RepairSelection(AlgorithmKey.of(value.strategy()),
                                                              value.searchScratchBytes(),
                                                              value.changedStates(),
                                                              value.revision()));
    }
    BoundProfileBuilder captureCommonRepair(Supplier<RepairSelection> declaration) {
        return change(() -> {
            var next = declaration.get();
            accountKey(commonRepair, next);
            commonRepair = next;
        });
    }
    @Override
    public BoundProfileBuilder repair(RepairSettings value) {
        return change(() -> repair = Objects.requireNonNull(value));
    }
    @Override
    public BoundProfileBuilder requestPolicy(NavigationRequest.Policy value) {
        return change(() -> {
            requestPolicy = Objects.requireNonNull(value);
            sectionRequestPolicy = null;
        });
    }
    @Override
    public BoundProfileBuilder requestPolicy(NavigationSections.Policy value) {
        return change(() -> sectionRequestPolicy = Objects.requireNonNull(value));
    }
    @Override
    public BoundProfileBuilder movementRequestPolicy(MovementRequest.Policy value) {
        return change(() -> movementRequestPolicy = Objects.requireNonNull(value));
    }
    private void requireInputs(boolean sourceManaged) {
        if (sourceManaged && (catalogue != null || movementSelection != null || selection != null))
            throw new IllegalStateException("Source profiles cannot declare a movement selection");
        if ((!sourceManaged && catalogue == null && movementSelection == null) ||
            strategy == null || execution == null || limits == null)
            throw new IllegalStateException(
                "Profile requires common movements, routing, execution and limits");
    }
    @Override
    public NavigationProfile resolve(Revision profile, Revision catalogueRevision,
                                     SetupLimits setup) {
        return resolve(profile, catalogueRevision, setup, false);
    }
    @Override
    public NavigationProfile resolveForSource(Revision profile, SetupLimits setup) {
        return resolve(profile, null, setup, true);
    }
    private NavigationProfile resolve(Revision profile, Revision catalogueRevision,
                                      SetupLimits setup, boolean sourceManaged) {
        if (composition != null)
            return composed(profile, catalogueRevision, setup, sourceManaged);
        if (closed)
            throw new IllegalStateException("Profile builder is closed");
        requireOwner();
        requireInputs(sourceManaged);
        closed = true;
        NavigationProfile result = null;
        Throwable primary = null;
        try {
            result =
                ProfileAssembly.resolve(this, profile, catalogueRevision, setup, sourceManaged);
            return result;
        } catch (RuntimeException | Error failure) {
            primary = failure;
            throw failure;
        } finally {
            try {
                releaseChoice();
            } catch (RuntimeException | Error cleanup) {
                if (primary != null)
                    primary.addSuppressed(cleanup);
                else {
                    retireFailedResult(result, cleanup);
                    throw cleanup;
                }
            } finally {
                clearData();
            }
        }
    }
    @Override
    public NavigationProfile resolve(Revision catalogueRevision) {
        requireComposition();
        return composed(composition.settings.revisions().profile(), catalogueRevision,
                        composition.settings.setup(), false);
    }
    @Override
    public NavigationProfile resolveForSource() {
        requireComposition();
        return composed(composition.settings.revisions().profile(), null,
                        composition.settings.setup(), true);
    }
    private NavigationProfile composed(Revision profile, Revision catalogueRevision,
                                       SetupLimits setup, boolean sourceManaged) {
        composition.beginResolve();
        NavigationProfile result = null;
        Throwable primary = null;
        try {
            if (!Objects.equals(profile, composition.settings.revisions().profile()) ||
                !Objects.equals(setup, composition.settings.setup()))
                throw new IllegalArgumentException(
                    "Composition revisions and grants cannot be replaced");
            requireInputs(sourceManaged);
            result =
                ProfileAssembly.resolve(this, profile, catalogueRevision, setup, sourceManaged);
            composition.checkFault();
            return result;
        } catch (RuntimeException | Error failure) {
            primary = failure;
            retireFailedResult(result, failure);
            throw failure;
        } finally {
            try {
                composition.finishResolve();
            } catch (RuntimeException | Error cleanup) {
                if (primary != null)
                    primary.addSuppressed(cleanup);
                else {
                    retireFailedResult(result, cleanup);
                    throw cleanup;
                }
            } finally {
                clearData();
            }
        }
    }
    private static void retireFailedResult(NavigationProfile result, Throwable failure) {
        if (result != null) {
            try {
                result.close();
            } catch (RuntimeException | Error cleanup) {
                failure.addSuppressed(cleanup);
            }
        }
    }
    @Override
    public void close() {
        requireOwner();
        if (NativeRawQuery.ownerCallActive())
            throw new ExecutionException(Status.REENTRANT, null);
        // A busy composition must refuse before its parent's inputs are cleared.
        // Refused native retirement keeps the captured capability for explicit close.
        if (composition != null)
            composition.close();
        else
            releaseChoice();
        clearData();
    }
    private void releaseChoice() {
        if (capturedChoice != null) {
            capturedChoice.close();
            capturedChoice = null;
        }
    }
    void clearData() {
        releaseMovementSelection();
        closed = true;
        catalogue = null;
        selection = null;
        configuration = null;
        preset = null;
        smoothing = null;
        following = null;
        orientation = null;
        execution = null;
        limits = null;
        repair = null;
        commonRepair = profileRepair = null;
        configurationLimits = null;
        sectionRequestPolicy = null;
        movementRequestPolicy = null;
    }
    private void releaseMovementSelection() {
        if (movementSelection != null) {
            movementSelection.close();
            movementSelection = null;
        }
    }
}
