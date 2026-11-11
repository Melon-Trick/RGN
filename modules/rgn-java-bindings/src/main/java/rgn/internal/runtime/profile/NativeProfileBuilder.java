// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.profile;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing;
import rgn.motion.following.ProfileFollowing;
import rgn.navigation.execution.ProfileExecution;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.ProfileSmoothing;
import rgn.motion.steering.ProfileSteering;
import rgn.motion.steering.SteeringChoice;
import rgn.internal.transport.steering.NativeSteeringChoice;
import java.lang.foreign.ValueLayout;
import rgn.movement.preparation.PreparationSettings;
import rgn.internal.runtime.movement.catalogue.NativeMovementSelection;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.ConfigurationLimits;
import rgn.navigation.profile.NavigationProfile.Limits;
import rgn.navigation.profile.NavigationProfile.CatalogueMove;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.NavigationProfile.RepairSelection;
import rgn.navigation.profile.NavigationProfile.RepairChoice;
import rgn.internal.transport.profile.RepairLayerWire.Selection;
import rgn.internal.transport.search.NavigationAlgorithmKey;
import rgn.navigation.profile.NavigationProfile.SetupLimits;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.ProfileRouting;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;

/** One setup owner; only the native terminal resolves configuration and physics. */
final class NativeProfileBuilder implements NavigationProfile.Builder {
    List<CatalogueMove> catalogue;
    List<String> selection;
    NativeMovementSelection movementSelection;
    SearchStrategy strategy;
    PreparationSettings execution;
    Limits limits;
    PlanSmoothing.Settings smoothing;
    PathFollowing.Settings following;
    OrientedFollowing.Policy orientation;
    RepairSettings repair;
    Selection commonRepair, profileRepair;
    NavigationSections configuration;
    ConfigurationLimits configurationLimits;
    MovementRequest.Policy movementRequestPolicy;
    NavigationSections.Policy sectionRequestPolicy;
    NavigationRequest.Policy requestPolicy = new NavigationRequest.Policy(false, false);
    final ProfileCompositionState composition;
    private boolean closed;
    private SteeringChoice capturedChoice;
    private final Thread owner = Thread.currentThread();
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new IllegalStateException("Profile builder belongs to another thread");
    }

    NativeProfileBuilder(ProfileComposition.Settings settings) {
        composition = settings == null ? null : new ProfileCompositionState(this, settings);
    }
    private NativeProfileBuilder change(Runnable operation) {
        requireOwner();
        if (closed)
            throw new IllegalStateException("Profile builder is closed");
        if (composition == null)
            operation.run();
        else
            composition.mutate(operation);
        return this;
    }
    private static <T> List<T> capture(List<? extends T> input, long maximum) {
        int count = input.size();
        if (count > maximum)
            throw BindingFailures.inputLimit();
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
    public NativeProfileBuilder movements(List<? extends CatalogueMove> available,
                                          List<String> selected) {
        return change(() -> {
            List<CatalogueMove> entries =
                composition == null ? List.copyOf(available)
                                    : capture(available, composition.settings.setup().entries());
            var keys =
                composition == null
                    ? List.copyOf(selected)
                    : capture(selected,
                              Math.min(composition.settings.setup().entries(),
                                       composition.settings.capture().maximumMovementItems()));
            if (composition != null) {
                long cap = composition.settings.setup().keyBytes();
                for (var entry : entries)
                    SteeringWire.keyBytes(entry.key(), cap);
                for (var key : keys)
                    SteeringWire.keyBytes(key, cap);
            }
            releaseMovementSelection();
            catalogue = entries;
            selection = keys;
        });
    }
    @Override
    public NativeProfileBuilder movements(MovementCatalogue.Selection selected) {
        return change(() -> {
            var captured = NativeMovementSelection.copy(selected);
            boolean retained = false;
            try {
                var keys = captured.keys();
                var patches = captured.patches();
                if (composition != null) {
                    long maximum = Math.min(composition.settings.setup().entries(),
                                            composition.settings.capture().maximumMovementItems());
                    if (keys.size() > maximum || patches.size() > maximum)
                        throw BindingFailures.inputLimit();
                    long cap = composition.settings.setup().keyBytes();
                    for (var key : keys)
                        SteeringWire.keyBytes(key, cap);
                    for (var patch : patches)
                        SteeringWire.keyBytes(patch.values().key(), cap);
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
    public NativeProfileBuilder routing(SearchStrategy value) {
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
    public NativeProfileBuilder execution(PreparationSettings value) {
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
    public NativeProfileBuilder limits(Limits value) {
        return change(() -> limits = Objects.requireNonNull(value));
    }
    @Override
    public NativeProfileBuilder smoothing(PlanSmoothing.Settings value) {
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
    public NativeProfileBuilder following(PathFollowing.Settings value) {
        return change(() -> {
            following = Objects.requireNonNull(value);
            orientation = null;
        });
    }
    @Override
    public NativeProfileBuilder orientedFollowing(OrientedFollowing.Policy value) {
        return change(() -> {
            orientation = Objects.requireNonNull(value);
            following = null;
        });
    }
    @Override
    public NativeProfileBuilder configuration(NavigationSections value, ConfigurationLimits caps) {
        return change(() -> {
            Objects.requireNonNull(value);
            Objects.requireNonNull(caps);
            if (composition != null)
                composition.captureChoice(value);
            else {
                var selected = value.steeringChoice().orElse(null);
                // Fixed control descriptor only, not a behavioral quota/default.
                var captured =
                    selected == null
                        ? null
                        : NativeSteeringChoice.share(selected, ValueLayout.ADDRESS.byteSize());
                var previous = capturedChoice;
                capturedChoice = captured;
                if (previous != null)
                    previous.close();
            }
            configuration = value;
            configurationLimits = caps;
        });
    }
    SteeringChoice choice() { return composition == null ? capturedChoice : composition.choice(); }
    @Override
    public NativeProfileBuilder common(NavigationSections value, ConfigurationLimits limits) {
        requireComposition();
        composition.common(value, limits);
        return this;
    }
    @Override
    public NativeProfileBuilder commonRoutingDomains(Domain... domains) {
        requireComposition();
        composition.commonRoutingDomains(domains);
        return this;
    }
    private void accountKey(Selection previous, Selection next) {
        if (composition != null)
            composition.replaceKey(previous == null ? null : previous.key(), next.key());
    }
    @Override
    public NativeProfileBuilder repair(RepairSelection value) {
        return change(() -> {
            Objects.requireNonNull(value);
            var next =
                new Selection(NavigationAlgorithmKey.of(value.key()), value.searchScratchBytes(),
                              value.changedStates(), value.revision());
            accountKey(profileRepair, next);
            profileRepair = next;
        });
    }
    @Override
    public NativeProfileBuilder commonRepair(RepairSelection value) {
        return change(() -> {
            Objects.requireNonNull(value);
            var next =
                new Selection(NavigationAlgorithmKey.of(value.key()), value.searchScratchBytes(),
                              value.changedStates(), value.revision());
            accountKey(commonRepair, next);
            commonRepair = next;
        });
    }
    @Override
    public NativeProfileBuilder commonRepair(RepairSettings value) {
        return change(() -> {
            Objects.requireNonNull(value);
            var next =
                new Selection(NavigationAlgorithmKey.of(value.strategy()),
                              value.searchScratchBytes(), value.changedStates(), value.revision());
            accountKey(commonRepair, next);
            commonRepair = next;
        });
    }
    @Override
    public NativeProfileBuilder repair(RepairSettings value) {
        return change(() -> repair = Objects.requireNonNull(value));
    }
    @Override
    public NativeProfileBuilder requestPolicy(NavigationRequest.Policy value) {
        return change(() -> {
            requestPolicy = Objects.requireNonNull(value);
            sectionRequestPolicy = null;
        });
    }
    @Override
    public NativeProfileBuilder requestPolicy(NavigationSections.Policy value) {
        return change(() -> sectionRequestPolicy = Objects.requireNonNull(value));
    }
    @Override
    public NativeProfileBuilder movementRequestPolicy(MovementRequest.Policy value) {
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
            result = NativeNavigationProfile.resolve(this, profile, catalogueRevision, setup,
                                                     sourceManaged);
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
            result = NativeNavigationProfile.resolve(this, profile, catalogueRevision, setup,
                                                     sourceManaged);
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
    long changedStates(Optional<RepairChoice> choice) {
        // Native provenance has already resolved priority and validated every layer.
        // This is an O(1) metadata lookup for callback quotas, never a second resolver.
        if (choice.isPresent()) {
            var selected = choice.orElseThrow();
            if (selected.origin() == NavigationRequest.Origin.COMMON && commonRepair != null)
                return commonRepair.changed();
            if (selected.origin() == NavigationRequest.Origin.PROFILE && profileRepair != null)
                return profileRepair.changed();
        }

        return composition != null && composition.hasRepair()
            ? composition.changedStates()
            : (repair == null ? 0 : repair.changedStates());
    }
    @Override
    public void close() {
        requireOwner();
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
