// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.profile;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.util.Objects;
import java.util.Optional;
import java.util.Set;
import java.util.List;
import rgn.navigation.profile.NavigationProfile.CatalogueMove;
import rgn.internal.ffm.RgnMovementConfigurationReport;
import rgn.internal.ffm.RgnMovementRequestReport;
import rgn.internal.ffm.RgnNamedNavigationMove;
import rgn.internal.ffm.RgnNamedProfileMove;
import rgn.internal.ffm.RgnProfileGravityTransfer;
import rgn.internal.ffm.RgnProfileHostMovement;
import rgn.internal.ffm.RgnProfileMovementExtensions;
import rgn.internal.runtime.movement.NativeMovementModel;
import rgn.movement.HostMovementModel;
import rgn.navigation.profile.NavigationProfile.HostedMove;
import rgn.navigation.profile.NavigationProfile.NamedMove;
import rgn.internal.ffm.RgnVelocityInterval;
import rgn.movement.GravityTransfer.Interval;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationProfileOptions;
import rgn.internal.ffm.RgnNavigationCompositionReport;
import rgn.internal.ffm.RgnNavigationRequestReport;
import rgn.internal.ffm.RgnNavigationSectionReport;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.runtime.planning.NativeGroundPlanner;
import rgn.internal.runtime.planning.NativeMixedPlanner;
import rgn.internal.runtime.planning.NativeVolumePlanner;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.configuration.MovementRequestWire;
import rgn.internal.transport.configuration.NavigationRequestWire;
import rgn.internal.transport.configuration.NavigationSectionReportWire;
import rgn.internal.transport.configuration.NavigationSectionsWire;
import rgn.internal.transport.context.SourceCompositionWire;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.navigation.NavigationOptionsWire;
import rgn.internal.transport.profile.NavigationProfileWire;
import rgn.internal.transport.profile.ProfileCompositionWire;
import rgn.internal.transport.profile.RepairLayerWire;
import rgn.internal.transport.steering.NativeSteeringPhase;
import rgn.internal.transport.steering.NativeSteeringChoice;
import rgn.internal.ffm.RgnNavigationProfileAssembly;
import rgn.internal.ffm.RgnNavigationProfilePolicies;
import rgn.internal.ffm.RgnNavigationProfileSearchKeys;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.AnchorValidator;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundSession;
import rgn.geometry.PlacementRotation;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Sole native profile owner; public values and fluent contracts expose no native handles. */
public final class NativeNavigationProfile implements NavigationProfile {
    private final Thread owner = Thread.currentThread();
    private final long setupWork;
    private final long changedStates;
    private MemorySegment handle;
    private boolean borrowed;
    private List<HostMovementModel> modelRoots;
    private final Optional<NavigationRequest.Report> requestReport;
    private final Optional<MovementRequest.Report> movementRequestReport;
    private final Optional<NavigationSections.Report> sectionRequestReport;
    private final Optional<ProfileComposition.Report> compositionReport;

    // Immutable encoding hint copied from the external policy written to C.
    // Native resolution remains authoritative; internal repair grants are separate.
    private final boolean strategyRequestAllowed;
    private final boolean incrementalRequestAllowed;
    private final Optional<RepairChoice> repairChoice;

    private NativeNavigationProfile(MemorySegment handle, long setupWork, long changedStates,
                                    Optional<NavigationRequest.Report> requestReport,
                                    Optional<MovementRequest.Report> movementRequestReport,
                                    Optional<NavigationSections.Report> sectionRequestReport,
                                    Optional<ProfileComposition.Report> compositionReport,
                                    boolean strategyRequestAllowed,
                                    boolean incrementalRequestAllowed,
                                    Optional<RepairChoice> repairChoice,
                                    List<HostMovementModel> modelRoots) {
        this.modelRoots = modelRoots;
        this.incrementalRequestAllowed = incrementalRequestAllowed;
        this.repairChoice = repairChoice;
        this.strategyRequestAllowed = strategyRequestAllowed;
        this.compositionReport = compositionReport;
        this.sectionRequestReport = sectionRequestReport;
        this.movementRequestReport = movementRequestReport;
        this.requestReport = requestReport;
        this.handle = handle;
        this.setupWork = setupWork;
        this.changedStates = changedStates;
    }

    @Override
    public Optional<ProfileComposition.Report> compositionReport() {
        return compositionReport;
    }
    @Override
    public MovementRequest.Configuration movementConfiguration() {
        enter();
        try (var arena = Arena.ofConfined()) {
            var output = RgnMovementConfigurationReport.allocate(arena);
            var status =
                NativeStatus.decode(RgnNative.rgnNavigationProfileInspectMovements(handle, output));
            if (status != Status.READY)
                throw failure(status, 0);
            return MovementRequestWire.configuration(output);
        } finally {
            leave();
        }
    }

    @Override
    public Optional<RepairChoice> repairChoice() {
        return repairChoice;
    }

    @Override
    public Set<Domain> routingDomains() {
        enter();
        try (var call = Arena.ofConfined()) {
            var result = call.allocate(JAVA_INT);
            var status =
                NativeStatus.decode(RgnNative.rgnNavigationProfileRoutingDomains(handle, result));
            if (status != Status.READY)
                throw failure(status, 0);
            return SourceCompositionWire.routingDomains(result.get(JAVA_INT, 0));
        } finally {
            leave();
        }
    }

    public static NavigationProfile.Builder builder() { return new NativeProfileBuilder(null); }

    public static NavigationProfile.Builder builder(ProfileComposition.Settings settings) {
        return new NativeProfileBuilder(Objects.requireNonNull(settings));
    }

    private static void writeInterval(MemorySegment output, Interval interval) {
        RgnVelocityInterval.minimum(output, interval.minimum());
        RgnVelocityInterval.maximum(output, interval.maximum());
    }

    static NavigationProfile resolve(NativeProfileBuilder builder, Revision profile,
                                     Revision catalogueRevision, SetupLimits setup,
                                     boolean sourceManaged) {
        if (!sourceManaged)
            Objects.requireNonNull(catalogueRevision);
        var configuration = builder.configuration;
        try (var choiceAccess = NativeSteeringChoice.borrowOptional(builder.choice());
             var steeringAccess = NativeSteeringChoice.borrowOptional(
                 builder.composition == null ? null : builder.composition.steeringChoice());
             var commonAccess = NativeSteeringChoice.borrowOptional(
                 builder.composition == null ? null : builder.composition.commonChoice());
             var catalogueAccess =
                 builder.movementSelection == null ? null : builder.movementSelection.borrow();
             var call = Arena.ofConfined()) {
            var legacyCatalogue =
                builder.catalogue == null ? List.<CatalogueMove>of() : builder.catalogue;
            int entryCount = legacyCatalogue.size();
            int selectedCount = builder.selection == null ? 0 : builder.selection.size();
            if (entryCount > setup.entries() || selectedCount > setup.entries())
                throw BindingFailures.inputLimit();
            var composition = builder.composition;
            var wire = new SteeringWire(
                call,
                composition == null ? setup.inputBytes() : composition.settings.maximumWireBytes(),
                Long.MAX_VALUE);
            SegmentAllocator allocator = composition == null ? call : wire;
            boolean oriented = builder.orientation != null;
            var entries = !sourceManaged && catalogueAccess == null
                              ? RgnNamedProfileMove.allocateArray(entryCount, wire)
                              : MemorySegment.NULL;
            // Absence is part of the native source-profile contract, including zero rows.
            var keys = sourceManaged ? MemorySegment.NULL
                                     : RgnSteeringKey.allocateArray(selectedCount, wire);
            // C catalogue rows, T transfers and M hosted models take O(C + T + M)
            // conversion work and O(T + M) extra wire bytes. The ordered tables
            // and handles are borrowed only through native assembly.
            int transferCount = 0;
            int modelCount = 0;
            for (var entry : legacyCatalogue) {
                if (entry instanceof HostedMove)
                    ++modelCount;
                else if (((NamedMove)entry).gravityTransfer().isPresent())
                    ++transferCount;
            }
            var transfers = transferCount == 0
                                ? MemorySegment.NULL
                                : RgnProfileGravityTransfer.allocateArray(transferCount, wire);
            var models = modelCount == 0 ? MemorySegment.NULL
                                         : RgnProfileHostMovement.allocateArray(modelCount, wire);
            int transferIndex = 0;
            int modelIndex = 0;
            for (int index = 0; index < entryCount; ++index) {
                var value = legacyCatalogue.get(index);
                var named = RgnNamedProfileMove.asSlice(entries, index);
                var target = RgnNamedProfileMove.entry(named);
                wire.writeProfileKey(RgnNamedNavigationMove.key(target), value.key());
                if (value instanceof HostedMove hosted) {
                    var output = RgnProfileHostMovement.asSlice(models, modelIndex++);
                    RgnProfileHostMovement.catalogueIndex(output, index);
                    RgnProfileHostMovement.model(output,
                                                 NativeMovementModel.handle(hosted.model()));
                    RgnProfileHostMovement.generationDistance(output, hosted.generationDistance());
                    RgnProfileHostMovement.duration(output, hosted.duration());
                    continue;
                }
                var entry = (NamedMove)value;
                RgnNamedProfileMove.poseFromWorld(named, entry.poseFromWorld() ? 1 : 0);
                if (entry.gravityTransfer().isPresent()) {
                    var transfer = entry.gravityTransfer().get();
                    var output = RgnProfileGravityTransfer.asSlice(transfers, transferIndex++);
                    RgnProfileGravityTransfer.catalogueIndex(output, index);
                    writeInterval(RgnProfileGravityTransfer.departureVelocity(output),
                                  transfer.departureVelocity());
                    writeInterval(RgnProfileGravityTransfer.arrivalVelocity(output),
                                  transfer.arrivalVelocity());
                    writeInterval(RgnProfileGravityTransfer.initialChange(output),
                                  transfer.initialChange());
                    writeInterval(RgnProfileGravityTransfer.terminalChange(output),
                                  transfer.terminalChange());
                }
                MovementWire.write(RgnNamedNavigationMove.movement(target), entry.movement());
                if (entry.maximumControlAcceleration().isPresent()) {
                    RgnNamedNavigationMove.hasMaximumControlAcceleration(target, 1);
                    RgnNamedNavigationMove.maximumControlAcceleration(
                        target, entry.maximumControlAcceleration().getAsDouble());
                }
            }
            for (int index = 0; index < selectedCount; ++index) {
                wire.writeProfileKey(RgnSteeringKey.asSlice(keys, index),
                                     builder.selection.get(index));
            }
            var input = NavigationProfileWire.settings(allocator, profile, catalogueRevision,
                                                       builder.strategy, builder.execution,
                                                       builder.limits, setup);
            var result = allocator.allocate(ADDRESS);
            var repair = builder.repair;
            var options = RgnNavigationProfileOptions.allocate(allocator);
            if (oriented) {
                var policy = OrientedFollowingWire.writeProfile(allocator, builder.orientation,
                                                                builder.smoothing);
                RgnNavigationProfileOptions.navigation(options, policy.common());
                RgnNavigationProfileOptions.orientation(options, policy.orientation());
            } else {
                RgnNavigationProfileOptions.navigation(
                    options,
                    NavigationOptionsWire.write(
                        allocator, new NavigationOptions(builder.smoothing, builder.following)));
            }
            if (repair != null) {
                RgnNavigationProfileOptions.repair(options,
                                                   NavigationProfileWire.repair(allocator, repair));
            }
            int allowed =
                (builder.requestPolicy.search() ? RgnNative.rgnProfileRequestSearch() : 0) |
                (builder.requestPolicy.path() ? RgnNative.rgnProfileRequestPath() : 0);
            if (builder.sectionRequestPolicy != null)
                allowed = NavigationSectionsWire.policy(builder.sectionRequestPolicy);
            RgnNavigationProfileOptions.allowedRequestSections(options, allowed);
            if (configuration != null) {
                var caps = builder.configurationLimits;
                var sectionsWire = new SteeringWire(
                    wire,
                    composition == null ? setup.inputBytes() - wire.used()
                                        : composition.settings.maximumWireBytes() - wire.used(),
                    caps.maximumKeyBytes());
                RgnNavigationProfileOptions.configuration(
                    options, NavigationSectionsWire.profile(sectionsWire, configuration, caps));
            }
            var policy = builder.movementRequestPolicy == null
                             ? MemorySegment.NULL
                             : MovementRequestWire.policy(allocator, builder.movementRequestPolicy);
            var compositionInput = composition == null ? null : composition.input();
            var compositionWire = composition == null
                                      ? MemorySegment.NULL
                                      : ProfileCompositionWire.write(wire, compositionInput);
            var additions = composition == null
                                ? MemorySegment.NULL
                                : ProfileCompositionWire.additions(wire, compositionInput);
            var assembly = RgnNavigationProfileAssembly.allocate(wire);
            RgnNavigationProfileAssembly.input(assembly, input);
            RgnNavigationProfileAssembly.catalogue(assembly, entries);
            RgnNavigationProfileAssembly.catalogueCount(assembly, entryCount);
            RgnNavigationProfileAssembly.selection(assembly, keys);
            RgnNavigationProfileAssembly.selectionCount(assembly, selectedCount);
            RgnNavigationProfileAssembly.options(assembly, options);
            RgnNavigationProfileAssembly.policy(assembly, policy);
            RgnNavigationProfileAssembly.composition(assembly, compositionWire);
            RgnNavigationProfileAssembly.additions(assembly, additions);
            if (choiceAccess != null)
                RgnNavigationProfileAssembly.profileChoice(assembly, choiceAccess.write(wire));
            if (steeringAccess != null)
                RgnNavigationProfileAssembly.compositionChoice(assembly,
                                                               steeringAccess.write(wire));
            if (commonAccess != null)
                RgnNavigationProfileAssembly.commonChoice(assembly, commonAccess.write(wire));
            if (composition != null && composition.common() != null)
                RgnNavigationProfileAssembly.common(
                    assembly, NavigationSectionsWire.profile(wire, composition.common(),
                                                             composition.commonLimits()));
            if (composition != null) {
                RgnNavigationProfileAssembly.maximumFollowingCandidates(
                    assembly, composition.settings.maximumFollowingCandidates());
                RgnNavigationProfileAssembly.maximumFollowingBytes(
                    assembly, composition.settings.maximumFollowingBytes());
            } else if (builder.configurationLimits != null) {
                RgnNavigationProfileAssembly.maximumFollowingCandidates(
                    assembly, builder.configurationLimits.maximumFollowingCandidates());
                RgnNavigationProfileAssembly.maximumFollowingBytes(
                    assembly, builder.configurationLimits.maximumFollowingBytes());
            } else {
                var following = builder.orientation != null ? builder.orientation.following()
                                                            : builder.following;
                if (following != null) {
                    RgnNavigationProfileAssembly.maximumFollowingCandidates(
                        assembly, following.limits().maximumCandidates());
                    RgnNavigationProfileAssembly.maximumFollowingBytes(
                        assembly, following.limits().maximumConfigurationBytes());
                }
            }
            var nativeReport = RgnNavigationCompositionReport.allocate(allocator);
            int code;
            int commonDomains = composition == null ? 0 : composition.commonRoutingDomains();
            int profileDomains = composition == null ? 0 : composition.routingDomains();
            int programLayers =
                (composition != null && usesFollowingProgram(composition.common())
                     ? RgnNative.rgnFollowingProgramCommon()
                     : 0) |
                (usesFollowingProgram(configuration) ? RgnNative.rgnFollowingProgramProfile() : 0) |
                (compositionInput != null && usesFollowingProgram(compositionInput.additions())
                     ? RgnNative.rgnFollowingProgramComposition()
                     : 0);
            long maximumWireBytes =
                composition == null ? setup.inputBytes() : composition.settings.maximumWireBytes();
            var commonKey = NavigationSectionsWire.searchKey(
                wire, composition == null ? null : composition.common(), maximumWireBytes, true);
            var profileKey =
                NavigationSectionsWire.searchKey(wire, configuration, maximumWireBytes, true);
            boolean keyed =
                !commonKey.equals(MemorySegment.NULL) || !profileKey.equals(MemorySegment.NULL);
            var extensions = MemorySegment.NULL;
            if (modelCount != 0 || transferCount != 0) {
                extensions = RgnProfileMovementExtensions.allocate(wire);
                RgnProfileMovementExtensions.transfers(extensions, transfers);
                RgnProfileMovementExtensions.models(extensions, models);
                RgnProfileMovementExtensions.transferCount(extensions, transferCount);
                RgnProfileMovementExtensions.modelCount(extensions, modelCount);
            }
            var policies = MemorySegment.NULL;
            if (programLayers != 0 || keyed || commonDomains != 0 || profileDomains != 0) {
                policies = RgnNavigationProfilePolicies.allocate(wire);
                RgnNavigationProfilePolicies.commonDomains(policies, commonDomains);
                RgnNavigationProfilePolicies.profileDomains(policies, profileDomains);
                RgnNavigationProfilePolicies.followingProgramLayers(policies, programLayers);
            }
            var searchKeys = MemorySegment.NULL;
            if (keyed) {
                searchKeys = RgnNavigationProfileSearchKeys.allocate(wire);
                RgnNavigationProfileSearchKeys.common(searchKeys, commonKey);
                RgnNavigationProfileSearchKeys.profile(searchKeys, profileKey);
            }
            var repairs = RepairLayerWire.layers(
                wire, builder.commonRepair, builder.profileRepair,
                composition == null ? setup.keyBytes()
                                    : composition.settings.staging().maximumKeyBytes());
            var availability = catalogueAccess == null
                                   ? MemorySegment.NULL
                                   : builder.movementSelection.write(wire, catalogueAccess);
            code = sourceManaged
                       ? RgnNative.rgnNavigationProfileAssembleForSource(
                             assembly, policies, searchKeys, repairs, result, nativeReport)
                       : RgnNative.rgnNavigationProfileAssembleWithCatalogue(
                             assembly, extensions, policies, searchKeys, repairs, availability,
                             result, nativeReport);
            var handle = result.get(ADDRESS, 0);
            try {
                var status = NativeStatus.decode(code);
                // The C entry rejects nested calls before touching any output.
                // Its zero-initialized report is not a native READY result.
                if (status == Status.REENTRANT)
                    throw failure(status, 0);
                var details =
                    composition == null
                        ? Optional.<ProfileComposition.Report>empty()
                        : Optional.of(ProfileCompositionWire.read(nativeReport, wire.used()));
                if (details.isPresent() && details.get().status() != status)
                    throw new LinkageError("RGN composition status/report mismatch");
                long workUsed = composition == null
                                    ? RgnNavigationCompositionReport.work(nativeReport)
                                    : details.orElseThrow().work();
                if (status != Status.READY)
                    throw new PlanningException(new Report(status, workUsed, 0, 0, 0), null, null,
                                                null, details.orElse(null));
                if (handle.equals(MemorySegment.NULL))
                    throw new LinkageError("RGN returned no navigation profile handle");
                var repairChoice = RepairLayerWire.choice(handle, call);
                return new NativeNavigationProfile(
                    handle, workUsed, builder.changedStates(repairChoice), Optional.empty(),
                    Optional.empty(), Optional.empty(), details,
                    (allowed & RgnNative.rgnProfileRequestStrategy()) != 0,
                    (allowed & RgnNative.rgnProfileRequestIncremental()) != 0, repairChoice,
                    captureModelRoots(handle, call));
            } catch (RuntimeException | Error error) {
                if (!handle.equals(MemorySegment.NULL))
                    RgnNative.rgnNavigationProfileDestroy(handle);
                throw error;
            }
        } catch (SteeringWire.Failure error) {
            throw failure(error.status, 0);
        } catch (ExecutionException refused) {
            if (refused.status() != Status.REENTRANT)
                throw refused;
            throw failure(Status.REENTRANT, 0);
        }
    }

    /** Resolve an independent request snapshot through the native typed resolver.
     * A request-derived snapshot cannot be used as another request's base. */
    public NavigationProfile forRequest(NavigationRequest request,
                                        NavigationRequest.Limits limits) {
        try (var access = ProfileAccess.borrow(this)) {
            requireOpen();
            Objects.requireNonNull(request);
            Objects.requireNonNull(limits);
            try (var call = Arena.ofConfined()) {
                var output = call.allocate(ADDRESS);
                var report = RgnNavigationRequestReport.allocate(call);
                int code = RgnNative.rgnNavigationProfileResolveRequest(
                    handle, NavigationRequestWire.request(call, request),
                    NavigationRequestWire.limits(call, limits), output, report);
                return resolvedRequest(code, output, report, MemorySegment.NULL);
            }
        }
    }

    /** Resolve data-only movement overrides under the root's explicit policy. */
    public NavigationProfile forRequest(NavigationRequest request, MovementRequest movements,
                                        MovementRequest.Limits limits) {
        try (var access = ProfileAccess.borrow(this)) {
            requireOpen();
            Objects.requireNonNull(request);
            Objects.requireNonNull(movements);
            Objects.requireNonNull(limits);
            try (var call = Arena.ofConfined()) {
                var wire = new SteeringWire(call, limits.wireBytes(), Long.MAX_VALUE);
                var input = MovementRequestWire.request(wire, movements, limits);
                var output = call.allocate(ADDRESS);
                var report = RgnMovementRequestReport.allocate(call);
                int code = RgnNative.rgnNavigationProfileResolveMovementRequest(
                    handle, NavigationRequestWire.request(call, request), input,
                    MovementRequestWire.limits(call, limits), output, report);
                return resolvedRequest(code, output, RgnMovementRequestReport.navigation(report),
                                       report);
            } catch (SteeringWire.Failure error) {
                throw failure(error.status, 0);
            }
        }
    }

    /** Resolve sections while inheriting the movement selection and objectives. */
    public NavigationProfile forRequest(NavigationRequest request, NavigationSections sections,
                                        NavigationSections.Limits limits) {
        return forSections(request, sections, null, limits);
    }

    /** Resolve all supplied typed sections and movement overrides atomically in native code. */
    public NavigationProfile forRequest(NavigationRequest request, NavigationSections sections,
                                        MovementRequest movements,
                                        NavigationSections.Limits limits) {
        return forSections(request, sections, Objects.requireNonNull(movements), limits);
    }

    private static boolean usesFollowingProgram(NavigationSections sections) {
        return sections != null &&
            sections.following().filter(value -> value.useSteeringProgram()).isPresent();
    }

    private NavigationProfile forSections(NavigationRequest request, NavigationSections sections,
                                          MovementRequest movements,
                                          NavigationSections.Limits limits) {
        try (var access = ProfileAccess.borrow(this)) {
            requireOpen();
            Objects.requireNonNull(request);
            Objects.requireNonNull(sections);
            Objects.requireNonNull(limits);
            try (var choiceAccess =
                     NativeSteeringChoice.borrowOptional(sections.steeringChoice().orElse(null));
                 var call = Arena.ofConfined()) {
                var wire = new SteeringWire(call, limits.movement().wireBytes(),
                                            limits.movement().navigation().strategyKeyBytes());
                var input = NavigationSectionsWire.request(
                    wire, sections, limits.movement().navigation().followingCandidates());
                var selectedChoice =
                    choiceAccess == null ? MemorySegment.NULL : choiceAccess.write(wire);
                var strategyKey = NavigationSectionsWire.searchKey(
                    wire, sections, limits.movement().wireBytes(), strategyRequestAllowed);
                var repairOverride = NavigationSectionsWire.repair(
                    wire, sections, limits.movement().wireBytes(), incrementalRequestAllowed);
                // All encodings share B bytes, but strategy and movement keys
                // have independent native limits. The second writer only gets B-used.
                var movementInput =
                    movements == null
                        ? MemorySegment.NULL
                        : MovementRequestWire.request(
                              new SteeringWire(call, limits.movement().wireBytes() - wire.used(),
                                               limits.movement().navigation().movementKeyBytes()),
                              movements, limits.movement());
                var output = call.allocate(ADDRESS);
                var report = RgnNavigationSectionReport.allocate(call);
                var navigationInput = NavigationRequestWire.request(call, request);
                var sectionLimits = NavigationSectionsWire.limits(call, limits);
                int program = usesFollowingProgram(sections) ? 1 : 0;
                int code = RgnNative.rgnNavigationProfileResolveSectionsWithStrategies(
                    handle, navigationInput, input, movementInput, sectionLimits, selectedChoice,
                    program, strategyKey, repairOverride, output, report);
                var movementReport = RgnNavigationSectionReport.movement(report);
                return resolvedRequest(code, output,
                                       RgnMovementRequestReport.navigation(movementReport),
                                       movementReport, report, limits);
            } catch (SteeringWire.Failure error) {
                throw failure(error.status, 0);
            } catch (ExecutionException refused) {
                if (refused.status() != Status.REENTRANT)
                    throw refused;
                throw failure(Status.REENTRANT, 0);
            }
        }
    }

    private NavigationProfile resolvedRequest(int code, MemorySegment output, MemorySegment report,
                                              MemorySegment movements) {
        return resolvedRequest(code, output, report, movements, MemorySegment.NULL, null);
    }

    private NavigationProfile resolvedRequest(int code, MemorySegment output, MemorySegment report,
                                              MemorySegment movements, MemorySegment sections,
                                              NavigationSections.Limits limits) {
        var status = NativeStatus.decode(code);
        if (status != Status.READY) {
            // Reentrant calls leave outputs untouched. A Java conversion failure
            // never reaches this method, so neither path fabricates native details.
            var details = movements.equals(MemorySegment.NULL) || status == Status.REENTRANT
                              ? null
                              : MovementRequestWire.report(movements);
            var sectionDetails = sections.equals(MemorySegment.NULL) || status == Status.REENTRANT
                                     ? null
                                     : NavigationSectionReportWire.report(
                                           MemorySegment.NULL, sections, details, limits);
            throw new PlanningException(
                new Report(status, RgnNavigationRequestReport.work(report), 0, 0, 0), null, details,
                sectionDetails);
        }
        var child = output.get(ADDRESS, 0);
        if (child.equals(MemorySegment.NULL)) {
            throw new LinkageError("RGN returned no request configuration handle");
        }
        try {
            var nativeReport = movements.equals(MemorySegment.NULL)
                                   ? Optional.<MovementRequest.Report>empty()
                                   : Optional.of(MovementRequestWire.report(movements));
            var navigation = nativeReport.isPresent()
                                 ? nativeReport.orElseThrow().navigation().orElseThrow()
                                 : NavigationRequestWire.report(report);
            Optional<NavigationSections.Report> sectionDetails = Optional.empty();
            if (!sections.equals(MemorySegment.NULL)) {
                try {
                    sectionDetails = Optional.of(NavigationSectionReportWire.report(
                        child, sections, nativeReport.orElseThrow(), limits));
                } catch (SteeringWire.Failure error) {
                    // Native resolution succeeded, but Java could not own the report.
                    // Preserve its work/details and let the outer guard destroy child.
                    throw new PlanningException(
                        new Report(error.status, navigation.work(), 0, 0, 0), error,
                        nativeReport.orElseThrow());
                }
            }
            long resolvedChangedStates =
                sectionDetails.flatMap(NavigationSections.Report::repair)
                    .flatMap(NavigationSections.Configuration::incremental)
                    .map(NavigationSections.IncrementalResources::changedStates)
                    .orElse(changedStates);
            return new NativeNavigationProfile(
                child, navigation.work(), resolvedChangedStates, Optional.of(navigation),
                nativeReport, sectionDetails, Optional.empty(), strategyRequestAllowed,
                incrementalRequestAllowed, inspectRepairChoice(child), captureModelRoots(child));
        } catch (Throwable error) {
            RgnNative.rgnNavigationProfileDestroy(child);
            throw error;
        }
    }

    private static List<HostMovementModel> captureModelRoots(MemorySegment profile) {
        try (var call = Arena.ofConfined()) {
            return captureModelRoots(profile, call);
        }
    }
    private static List<HostMovementModel> captureModelRoots(MemorySegment profile,
                                                             SegmentAllocator call) {
        var output = call.allocate(JAVA_LONG);
        var status = NativeStatus.decode(RgnNative.rgnNavigationProfileModelCount(profile, output));
        if (status != Status.READY)
            throw failure(status, 0);
        return NativeMovementModel.captureRoots(
            output.get(JAVA_LONG, 0),
            index -> RgnNative.rgnNavigationProfileBorrowModelCallbacks(profile, index));
    }
    List<HostMovementModel> modelRoots() {
        requireOpen();
        return modelRoots;
    }
    private static Optional<RepairChoice> inspectRepairChoice(MemorySegment profile) {
        try (var call = Arena.ofConfined()) {
            return RepairLayerWire.choice(profile, call);
        }
    }

    public Optional<NavigationSections.Report> sectionRequestReport() {
        return sectionRequestReport;
    }

    public Optional<MovementRequest.Report> movementRequestReport() {
        return movementRequestReport;
    }

    public Optional<NavigationRequest.Report> requestReport() { return requestReport; }

    /** Plan with the immutable snapshot and admit later against the live validator. */
    public GroundSession openGroundSession(Attempt attempt, GroundSource source,
                                           AttemptLimits limits, SessionRevisions revisions,
                                           GroundHost snapshot, MovementValidator live) {
        return openGroundSession(attempt, source, limits, revisions, snapshot, live, null);
    }

    /** Bind the initial snapshot pose and the live orientation host independently. */
    public GroundSession openGroundSession(Attempt attempt, GroundSource source,
                                           AttemptLimits limits, SessionRevisions revisions,
                                           GroundHost snapshot, MovementValidator live,
                                           OrientedFollowing.SessionBinding following) {
        requireOpen();
        return NativeGroundPlanner.openResolvedProfileSession(this, attempt, source, limits,
                                                              revisions, snapshot, live, following);
    }

    /** The Volume classifier is used only during construction of the initial snapshot. */
    public NavigationSession openVolumeSession(VolumeRequest.Attempt attempt,
                                               SessionRevisions revisions, VolumeHost snapshot,
                                               MovementValidator live) {
        return openVolumeSession(attempt, revisions, snapshot, live, null);
    }

    /** Bind the initial snapshot pose and the live orientation host independently. */
    public NavigationSession openVolumeSession(VolumeRequest.Attempt attempt,
                                               SessionRevisions revisions, VolumeHost snapshot,
                                               MovementValidator live,
                                               OrientedFollowing.SessionBinding following) {
        requireOpen();
        return NativeVolumePlanner.openResolvedProfileSession(this, attempt, revisions, snapshot,
                                                              live, following);
    }

    public long setupWork() { return setupWork; }

    public NavigationPlan openVolume(VolumeRequest.Attempt attempt, VolumeHost host) {
        return openVolume(attempt, host, null);
    }

    public NavigationPlan openVolumeWithOrientation(VolumeRequest.Attempt attempt, VolumeHost host,
                                                    OrientedFollowing.Binding following) {
        return openVolume(attempt, host, Objects.requireNonNull(following));
    }

    private NavigationPlan openVolume(VolumeRequest.Attempt attempt, VolumeHost host,
                                      OrientedFollowing.Binding following) {
        requireOpen();
        return NativeVolumePlanner.openResolvedProfile(this, attempt, host, following);
    }

    public NavigationPlan openGround(Attempt attempt, GroundSource source, AttemptLimits limits,
                                     GroundHost host, AnchorValidator anchors) {
        return openGround(attempt, source, limits, host, anchors, null);
    }

    public NavigationPlan openGroundWithOrientation(Attempt attempt, GroundSource source,
                                                    AttemptLimits limits, GroundHost host,
                                                    AnchorValidator anchors,
                                                    OrientedFollowing.Binding following) {
        return openGround(attempt, source, limits, host, anchors,
                          Objects.requireNonNull(following));
    }

    private NavigationPlan openGround(Attempt attempt, GroundSource source, AttemptLimits limits,
                                      GroundHost host, AnchorValidator anchors,
                                      OrientedFollowing.Binding following) {
        requireOpen();
        return NativeGroundPlanner.openResolvedProfile(this, attempt, source, limits, host, anchors,
                                                       following);
    }

    /** Open a mixed attempt with Volume axes aligned to world axes. */
    public NavigationPlan openMixed(MixedRequest.Attempt attempt, GroundHost host,
                                    Classifier classifier) {
        requireOpen();
        return NativeMixedPlanner.openResolvedProfile(this, attempt, host, classifier, null, null);
    }

    /** Open a mixed attempt with an explicit Volume-to-world rotation. */
    public NavigationPlan openMixed(MixedRequest.Attempt attempt, GroundHost host,
                                    Classifier classifier, PlacementRotation frame) {
        requireOpen();
        return NativeMixedPlanner.openResolvedProfile(this, attempt, host, classifier,
                                                      Objects.requireNonNull(frame), null);
    }

    /** Open an oriented plan. A null Volume frame keeps the Volume axes aligned with world axes. */
    public NavigationPlan openMixedWithOrientation(MixedRequest.Attempt attempt, GroundHost host,
                                                   Classifier classifier, PlacementRotation frame,
                                                   OrientedFollowing.Binding following) {
        requireOpen();
        return NativeMixedPlanner.openResolvedProfile(this, attempt, host, classifier, frame,
                                                      Objects.requireNonNull(following));
    }

    /** Open a revisable mixed route with aligned Volume axes. */
    public MixedSession openMixedSession(MixedRequest.Attempt attempt, SessionRevisions revisions,
                                         GroundHost snapshot, Classifier classifier,
                                         MovementValidator live) {
        return openMixedSession(attempt, revisions, snapshot, classifier, live, null, null);
    }

    /** A null frame aligns Volume axes. Snapshot and live pose callbacks have independent lifetimes. */
    public MixedSession openMixedSession(MixedRequest.Attempt attempt, SessionRevisions revisions,
                                         GroundHost snapshot, Classifier classifier,
                                         MovementValidator live, PlacementRotation frame,
                                         OrientedFollowing.SessionBinding following) {
        requireOpen();
        return NativeMixedPlanner.openResolvedProfileSession(this, attempt, revisions, snapshot,
                                                             classifier, live, frame, following);
    }

    /** Prepare a local phase using this immutable configuration and selected movement. */
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host) {
        return prepareSteeringPhase(request, host, null);
    }

    public SteeringPhase.Preparation prepareSteeringPhase(SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host,
                                                          SteeringPhase.Boundary boundary) {
        try (var access = borrowPreparation()) {
            if (access == null) {
                return new SteeringPhase.Preparation(
                    new SteeringPhase.Diagnostics(Status.REENTRANT, Optional.empty(), 0, 0, 0),
                    Optional.empty());
            }
            requireOpen();
            return NativeSteeringPhase.prepareProfile(handle, request, host, boundary, null,
                                                      modelRoots);
        }
    }

    /** Recipe choices, fresh observations and this profile's selected movement/settings. */
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringRecipe recipe,
                                                          SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host) {
        return prepareSteeringPhase(recipe, request, host, null);
    }

    public SteeringPhase.Preparation prepareSteeringPhase(SteeringRecipe recipe,
                                                          SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host,
                                                          SteeringPhase.Boundary boundary) {
        try (var access = borrowPreparation()) {
            if (access == null) {
                return new SteeringPhase.Preparation(
                    new SteeringPhase.Diagnostics(Status.REENTRANT, Optional.empty(), 0, 0, 0),
                    Optional.empty());
            }
            requireOpen();
            return NativeSteeringPhase.prepareProfile(handle, request, host, boundary,
                                                      Objects.requireNonNull(recipe), modelRoots);
        }
    }

    @Override
    public void close() {
        requireOwner();
        if (!handle.equals(MemorySegment.NULL)) {
            if (borrowed) {
                throw failure(Status.REENTRANT, 0);
            }
            var status = NativeStatus.decode(RgnNative.rgnNavigationProfileDestroy(handle));
            if (status != Status.READY) {
                throw failure(status, 0);
            }
            handle = MemorySegment.NULL;
            modelRoots = List.of();
        }
    }

    void requireOpen() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL)) {
            throw new IllegalStateException("RGN navigation profile is closed");
        }
    }

    void requireOwner() {
        if (Thread.currentThread() != owner) {
            throw failure(Status.WRONG_THREAD, 0);
        }
    }

    private static PlanningException failure(Status status, long work) {
        return new PlanningException(new Report(status, work, 0, 0, 0), null);
    }
    static NativeNavigationProfile require(NavigationProfile profile) {
        if (!(profile instanceof NativeNavigationProfile nativeProfile)) {
            throw new IllegalArgumentException("An RGN-built navigation profile is required");
        }
        return nativeProfile;
    }

    void enter() {
        requireOpen();
        if (borrowed) {
            throw failure(Status.REENTRANT, 0);
        }
        borrowed = true;
    }

    void leave() {
        requireOwner();
        borrowed = false;
    }

    MemorySegment handle() {
        requireOpen();
        return handle;
    }

    long changedStates() {
        requireOpen();
        return changedStates;
    }
    private ProfileAccess.Borrow borrowPreparation() {
        try {
            return ProfileAccess.borrow(this);
        } catch (PlanningException refused) {
            if (refused.report().status() != Status.REENTRANT) {
                throw refused;
            }
            // No native preparation or work took place: preserve the phase API's refusal shape.
            return null;
        }
    }
}
