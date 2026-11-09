// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.GroundHost.AnchorValidator;
import rgn.GroundHost.Validator;
import rgn.GroundProfileHandle.Attempt;
import rgn.GroundProfileHandle.AttemptLimits;
import rgn.GroundSequenceRequest.Settings;
import rgn.MixedRequest.Frame;
import rgn.VolumeHost.Classifier;
import rgn.internal.ffm.RgnGroundProfileSource;
import rgn.internal.ffm.RgnMovementRequestReport;
import rgn.internal.ffm.RgnNamedNavigationMove;
import rgn.internal.ffm.RgnNamedProfileMove;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationProfileOptions;
import rgn.internal.ffm.RgnNavigationRequestReport;
import rgn.internal.ffm.RgnNavigationSectionReport;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.configuration.MovementRequestWire;
import rgn.internal.transport.configuration.NavigationRequestWire;
import rgn.internal.transport.configuration.NavigationSectionReportWire;
import rgn.internal.transport.configuration.NavigationSectionsWire;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.navigation.NavigationOptionsWire;
import rgn.internal.transport.steering.NativeSteeringPhase;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.CubicMovement;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Resolved, owner-thread-confined native profile shared by Ground, Volume and mixed attempts. */
public final class NavigationProfile implements AutoCloseable {
    /** An empty acceleration limit leaves that bound to the host validator. */
    public record NamedMove(String key, CubicMovement movement, OptionalDouble maximumControlAcceleration,
                            boolean poseFromWorld) {
        public NamedMove(String key, CubicMovement movement, OptionalDouble maximumControlAcceleration) {
            this(key, movement, maximumControlAcceleration, false);
        }

        public NamedMove {
            Objects.requireNonNull(key);
            Objects.requireNonNull(movement);
            Objects.requireNonNull(maximumControlAcceleration);
        }
    }

    public record SetupLimits(long work, long inputBytes, long entries, long keyBytes, long catalogueBytes,
                              long selectionBytes) {
        public SetupLimits {
            if (work < 0 || inputBytes < 0 || entries < 0 || keyBytes < 0 || catalogueBytes < 0
                || selectionBytes < 0) {
                throw new IllegalArgumentException("Profile setup limits must be nonnegative");
            }
        }
    }

    public record Limits(long searchStates, long queueEntries, long searchBytes, long pathBytes, long checkBytes,
                         long sequencePhases, long sequenceScratchBytes, long sequenceBytes, long samplingBytes) {
        public Limits {
            if (searchStates < 0 || queueEntries < 0 || searchBytes < 0 || pathBytes < 0 || checkBytes < 0
                || sequencePhases < 0 || sequenceScratchBytes < 0 || sequenceBytes < 0 || samplingBytes < 0) {
                throw new IllegalArgumentException("Profile execution limits must be nonnegative");
            }
        }
    }

    public record GroundSource(double edgeSpacing, double projectionDistance, long states, long bytes) {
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

    public record SessionRevisions(Revision source, Revision graph) {
        public SessionRevisions {
            Objects.requireNonNull(source);
            Objects.requireNonNull(graph);
        }
    }

    private final Thread owner = Thread.currentThread();
    private final long setupWork;
    private final long changedStates;
    private MemorySegment handle;
    private final Optional<NavigationRequest.Report> requestReport;
    private final Optional<MovementRequest.Report> movementRequestReport;
    private final Optional<NavigationSections.Report> sectionRequestReport;

    private NavigationProfile(MemorySegment handle, long setupWork, long changedStates) {
        this(handle, setupWork, changedStates, Optional.empty());
    }

    private NavigationProfile(MemorySegment handle, long setupWork, long changedStates,
                              Optional<NavigationRequest.Report> requestReport) {
        this(handle, setupWork, changedStates, requestReport, Optional.empty());
    }

    private NavigationProfile(MemorySegment handle, long setupWork, long changedStates,
                              Optional<NavigationRequest.Report> requestReport,
                              Optional<MovementRequest.Report> movementRequestReport) {
        this(handle, setupWork, changedStates, requestReport, movementRequestReport,
             Optional.empty());
    }
    private NavigationProfile(MemorySegment handle, long setupWork, long changedStates,
                              Optional<NavigationRequest.Report> requestReport,
                              Optional<MovementRequest.Report> movementRequestReport,
                              Optional<NavigationSections.Report> sectionRequestReport) {
        this.sectionRequestReport = sectionRequestReport;
        this.movementRequestReport = movementRequestReport;
        this.requestReport = requestReport;
        this.handle = handle;
        this.setupWork = setupWork;
        this.changedStates = changedStates;
    }

    public static Builder profile() {
        return new Builder();
    }

    public static final class Builder {
        private List<NamedMove> catalogue;
        private List<String> selection;
        private SearchStrategy strategy;
        private Settings execution;
        private Limits limits;
        private PlanSmoothing.Settings smoothing;
        private PathFollowing.Settings following;
        private OrientedFollowing.Policy orientation;
        private RepairSettings repair;
        private MovementRequest.Policy movementRequestPolicy;
        private NavigationSections.Policy sectionRequestPolicy;
        private NavigationRequest.Policy requestPolicy = new NavigationRequest.Policy(false, false);

        private Builder() {}

        public Builder movements(List<NamedMove> available, List<String> selected) {
            var entries = List.copyOf(available);
            var keys = List.copyOf(selected);
            catalogue = entries;
            selection = keys;
            return this;
        }

        public Builder routing(SearchStrategy value) {
            strategy = Objects.requireNonNull(value);
            return this;
        }

        public Builder execution(Settings value) {
            execution = Objects.requireNonNull(value);
            return this;
        }

        public Builder limits(Limits value) {
            limits = Objects.requireNonNull(value);
            return this;
        }

        public Builder smoothing(PlanSmoothing.Settings value) {
            smoothing = Objects.requireNonNull(value);
            return this;
        }

        public Builder following(PathFollowing.Settings value) {
            following = Objects.requireNonNull(value);
            orientation = null;
            return this;
        }

        public Builder orientedFollowing(OrientedFollowing.Policy value) {
            orientation = Objects.requireNonNull(value);
            following = null;
            return this;
        }

        public Builder repair(RepairSettings value) {
            repair = Objects.requireNonNull(value);
            return this;
        }

        public Builder requestPolicy(NavigationRequest.Policy value) {
            requestPolicy = Objects.requireNonNull(value);
            sectionRequestPolicy = null;
            return this;
        }

        /** Replace the complete external section policy; missing sections remain denied. */
        public Builder requestPolicy(NavigationSections.Policy value) {
            sectionRequestPolicy = Objects.requireNonNull(value);
            return this;
        }

        public Builder movementRequestPolicy(MovementRequest.Policy value) {
            movementRequestPolicy = Objects.requireNonNull(value);
            return this;
        }

        /** Resolve after loading the RGN native library through a planner. */
        public NavigationProfile resolve(Revision profile, Revision catalogueRevision, SetupLimits setup) {
            if (catalogue == null || strategy == null || execution == null || limits == null) {
                throw new IllegalStateException("Navigation profile requires movements, routing, execution and limits");
            }
            return NavigationProfile.resolve(this, profile, catalogueRevision, setup);
        }
    }

    private static NavigationProfile resolve(Builder builder, Revision profile, Revision catalogueRevision,
                                             SetupLimits setup) {
        int entryCount = builder.catalogue.size();
        int selectedCount = builder.selection.size();
        if (entryCount > setup.entries() || selectedCount > setup.entries()) {
            throw BindingFailures.inputLimit();
        }
        try (var call = Arena.ofConfined()) {
            var wire = new SteeringWire(call, setup.inputBytes(), Long.MAX_VALUE);
            boolean oriented = builder.orientation != null;
            var entries = RgnNamedProfileMove.allocateArray(entryCount, wire);
            var keys = RgnSteeringKey.allocateArray(selectedCount, wire);
            for (int index = 0; index < entryCount; ++index) {
                var entry = builder.catalogue.get(index);
                if (entry.poseFromWorld() && !oriented) {
                    throw failure(Status.UNSUPPORTED, 0);
                }
                var named = RgnNamedProfileMove.asSlice(entries, index);
                RgnNamedProfileMove.poseFromWorld(named, entry.poseFromWorld() ? 1 : 0);
                var target = RgnNamedProfileMove.entry(named);
                wire.writeProfileKey(RgnNamedNavigationMove.key(target), entry.key());
                GroundWire.write(RgnNamedNavigationMove.movement(target), entry.movement());
                if (entry.maximumControlAcceleration().isPresent()) {
                    RgnNamedNavigationMove.hasMaximumControlAcceleration(target, 1);
                    RgnNamedNavigationMove.maximumControlAcceleration(target, entry.maximumControlAcceleration().getAsDouble());
                }
            }
            for (int index = 0; index < selectedCount; ++index) {
                wire.writeProfileKey(RgnSteeringKey.asSlice(keys, index), builder.selection.get(index));
            }
            var input = NavigationProfileWire.settings(call, profile, catalogueRevision, builder.strategy,
                builder.execution, builder.limits, setup);
            var result = call.allocate(ADDRESS);
            var work = call.allocate(JAVA_LONG);
            var repair = builder.repair;
            var options = RgnNavigationProfileOptions.allocate(call);
            if (oriented) {
                var policy = OrientedFollowingWire.writeProfile(call, builder.orientation, builder.smoothing);
                RgnNavigationProfileOptions.navigation(options, policy.common());
                RgnNavigationProfileOptions.orientation(options, policy.orientation());
            } else {
                RgnNavigationProfileOptions.navigation(
                    options,
                    NavigationOptionsWire.write(
                        call, new NavigationOptions(builder.smoothing, builder.following)));
            }
            if (repair != null) {
                RgnNavigationProfileOptions.repair(options,
                                                   NavigationProfileWire.repair(call, repair));
            }
            int allowed =
                (builder.requestPolicy.search() ? RgnNative.rgnProfileRequestSearch() : 0) |
                (builder.requestPolicy.path() ? RgnNative.rgnProfileRequestPath() : 0);
            if (builder.sectionRequestPolicy != null)
                allowed = NavigationSectionsWire.policy(builder.sectionRequestPolicy);
            RgnNavigationProfileOptions.allowedRequestSections(options, allowed);
            int code =
                builder.movementRequestPolicy == null
                    ? RgnNative.rgnNavigationProfileCreateConfigured(
                          input, entries, entryCount, keys, selectedCount, options, result, work)
                    : RgnNative.rgnNavigationProfileCreateWithMovementPolicy(
                          input, entries, entryCount, keys, selectedCount, options,
                          MovementRequestWire.policy(call, builder.movementRequestPolicy), result,
                          work);
            var status = NativeStatus.decode(code);
            if (status != Status.READY) {
                throw failure(status, work.get(JAVA_LONG, 0));
            }
            var handle = result.get(ADDRESS, 0);
            if (handle.equals(MemorySegment.NULL)) {
                throw new LinkageError("RGN returned no navigation profile handle");
            }
            try {
                return new NavigationProfile(handle, work.get(JAVA_LONG, 0), repair == null ? 0 : repair.changedStates());
            } catch (Throwable error) {
                RgnNative.rgnNavigationProfileDestroy(handle);
                throw error;
            }
        } catch (SteeringWire.Failure error) {
            throw failure(error.status, 0);
        }
    }

    /** Resolve an independent request snapshot through the native typed resolver.
     * A request-derived snapshot cannot be used as another request's base. */
    public NavigationProfile forRequest(NavigationRequest request,
                                        NavigationRequest.Limits limits) {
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

    /** Resolve data-only movement overrides under the root's explicit policy. */
    public NavigationProfile forRequest(NavigationRequest request, MovementRequest movements,
                                        MovementRequest.Limits limits) {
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

    private NavigationProfile forSections(NavigationRequest request, NavigationSections sections,
                                          MovementRequest movements,
                                          NavigationSections.Limits limits) {
        requireOpen();
        Objects.requireNonNull(request);
        Objects.requireNonNull(sections);
        Objects.requireNonNull(limits);
        try (var call = Arena.ofConfined()) {
            var wire = new SteeringWire(call, limits.movement().wireBytes(),
                                        limits.movement().navigation().strategyKeyBytes());
            var input = NavigationSectionsWire.request(wire, sections, limits);
            // Both encodings share B bytes, but strategy and movement keys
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
            int code = RgnNative.rgnNavigationProfileResolveSections(
                handle, NavigationRequestWire.request(call, request), input, movementInput,
                NavigationSectionsWire.limits(call, limits), output, report);
            var movementReport = RgnNavigationSectionReport.movement(report);
            return resolvedRequest(code, output,
                                   RgnMovementRequestReport.navigation(movementReport),
                                   movementReport, report, limits);
        } catch (SteeringWire.Failure error) {
            throw failure(error.status, 0);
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
            return new NavigationProfile(child, navigation.work(), resolvedChangedStates,
                                         Optional.of(navigation), nativeReport, sectionDetails);
        } catch (Throwable error) {
            RgnNative.rgnNavigationProfileDestroy(child);
            throw error;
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
    public GroundSession openGroundSession(Attempt attempt, GroundSource source, AttemptLimits limits,
                                          SessionRevisions revisions, GroundHost snapshot, Validator live) {
        return openGroundSession(attempt, source, limits, revisions, snapshot, live, null);
    }

    /** Bind the initial snapshot pose and the live orientation host independently. */
    public GroundSession openGroundSession(Attempt attempt, GroundSource source, AttemptLimits limits,
                                          SessionRevisions revisions, GroundHost snapshot, Validator live,
                                          OrientedFollowing.SessionBinding following) {
        requireOpen();
        return GroundSession.openResolved(handle, attempt, source, limits, revisions, snapshot, live, changedStates,
            following);
    }

    /** The Volume classifier is used only during construction of the initial snapshot. */
    public NavigationSession openVolumeSession(VolumeRequest.Attempt attempt, SessionRevisions revisions,
                                               VolumeHost snapshot, Validator live) {
        return openVolumeSession(attempt, revisions, snapshot, live, null);
    }

    /** Bind the initial snapshot pose and the live orientation host independently. */
    public NavigationSession openVolumeSession(VolumeRequest.Attempt attempt, SessionRevisions revisions,
                                               VolumeHost snapshot, Validator live,
                                               OrientedFollowing.SessionBinding following) {
        requireOpen();
        return VolumePlanner.openResolvedSession(handle, attempt, revisions, snapshot, live, changedStates, following);
    }

    public long setupWork() {
        return setupWork;
    }

    public NavigationPlan openVolume(VolumeRequest.Attempt attempt, VolumeHost host) {
        return openVolume(attempt, host, null);
    }

    public NavigationPlan openVolumeWithOrientation(VolumeRequest.Attempt attempt, VolumeHost host,
                                           OrientedFollowing.Binding following) {
        return openVolume(attempt, host, Objects.requireNonNull(following));
    }

    private NavigationPlan openVolume(VolumeRequest.Attempt attempt, VolumeHost host, OrientedFollowing.Binding following) {
        requireOpen();
        Objects.requireNonNull(host);
        var data = VolumeWire.inputs(attempt.variants(), List.of());
        if (data.wireBytes() > attempt.limits().inputBytes()) {
            throw BindingFailures.inputLimit();
        }
        return NativePlan.open(false, (call, lifetime, callbacks, result, report) -> {
            var input = NavigationProfileWire.volume(call, attempt);
            var variants = data.variants(call);
            var volume = VolumePlanner.volumeHost(call, lifetime, callbacks, host);
            return following == null
                ? RgnNative.rgnNavigationProfileOpenVolume(handle, input, variants, data.variantCount(), volume, result, report)
                : RgnNative.rgnNavigationProfileOpenVolumeWithOrientation(handle, input, variants, data.variantCount(),
                    volume, OrientedFollowingWire.writeBinding(call, lifetime, callbacks, following), result, report);
        });
    }

    public NavigationPlan openGround(Attempt attempt, GroundSource source, AttemptLimits limits, GroundHost host,
                           AnchorValidator anchors) {
        return openGround(attempt, source, limits, host, anchors, null);
    }

    public NavigationPlan openGroundWithOrientation(Attempt attempt, GroundSource source, AttemptLimits limits, GroundHost host,
                                          AnchorValidator anchors, OrientedFollowing.Binding following) {
        return openGround(attempt, source, limits, host, anchors, Objects.requireNonNull(following));
    }

    private NavigationPlan openGround(Attempt attempt, GroundSource source, AttemptLimits limits, GroundHost host,
                            AnchorValidator anchors, OrientedFollowing.Binding following) {
        requireOpen();
        Objects.requireNonNull(host);
        var triangles = attempt.mesh().triangles();
        var geometry = new GroundWire.Geometry(triangles, List.of(), triangles.size(), 0);
        if (geometry.wireBytes() > limits.inputBytes()) {
            throw BindingFailures.inputLimit();
        }
        return NativePlan.open(false, (call, lifetime, callbacks, result, report) -> {
            var routing = RgnGroundProfileSource.allocate(call);
            GroundProfileWire.writeSource(routing, source);
            var input = GroundProfileWire.request(call, attempt, limits);
            var surfaces = geometry.triangles(call);
            var ground = callbacks.groundHost(call, host, lifetime);
            var anchor = anchors == null ? MemorySegment.NULL : callbacks.anchor(anchors, call);
            return following == null
                ? RgnNative.rgnNavigationProfileOpenGround(handle, routing, input, surfaces, geometry.triangleCount(),
                    ground, anchor, result, report)
                : RgnNative.rgnNavigationProfileOpenGroundWithOrientation(handle, routing, input, surfaces,
                    geometry.triangleCount(), ground, anchor,
                    OrientedFollowingWire.writeBinding(call, lifetime, callbacks, following), result, report);
        });
    }

    /** Open a mixed attempt with Volume axes aligned to world axes. */
    public NavigationPlan openMixed(MixedRequest.Attempt attempt, GroundHost host, Classifier classifier) {
        requireOpen();
        return MixedProfileWire.open(handle, attempt, host, classifier, null, null);
    }

    /** Open a mixed attempt with an explicit Volume-to-world rotation. */
    public NavigationPlan openMixed(MixedRequest.Attempt attempt, GroundHost host, Classifier classifier, Frame frame) {
        requireOpen();
        return MixedProfileWire.open(handle, attempt, host, classifier, Objects.requireNonNull(frame), null);
    }

    /** Open an oriented plan. A null Volume frame keeps the Volume axes aligned with world axes. */
    public NavigationPlan openMixedWithOrientation(MixedRequest.Attempt attempt, GroundHost host, Classifier classifier,
                                         Frame frame, OrientedFollowing.Binding following) {
        requireOpen();
        return MixedProfileWire.open(handle, attempt, host, classifier, frame, Objects.requireNonNull(following));
    }

    /** Open a revisable mixed route with aligned Volume axes. */
    public MixedSession openMixedSession(MixedRequest.Attempt attempt, SessionRevisions revisions,
                                         GroundHost snapshot, Classifier classifier, Validator live) {
        return openMixedSession(attempt, revisions, snapshot, classifier, live, null, null);
    }

    /** A null frame aligns Volume axes. Snapshot and live pose callbacks have independent lifetimes. */
    public MixedSession openMixedSession(MixedRequest.Attempt attempt, SessionRevisions revisions,
                                         GroundHost snapshot, Classifier classifier, Validator live, Frame frame,
                                         OrientedFollowing.SessionBinding following) {
        requireOpen();
        return MixedProfileWire.openSession(handle, attempt, revisions, snapshot, classifier, live,
            frame, following, changedStates);
    }

    /** Prepare a local phase using this immutable configuration and selected movement. */
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host) {
        return prepareSteeringPhase(request, host, null);
    }

    public SteeringPhase.Preparation prepareSteeringPhase(SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host,
                                                          SteeringPhase.Boundary boundary) {
        requireOpen();
        return NativeSteeringPhase.prepareProfile(handle, request, host, boundary);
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
        requireOpen();
        return NativeSteeringPhase.prepareProfile(handle, request, host, boundary, Objects.requireNonNull(recipe));
    }

    @Override
    public void close() {
        requireOwner();
        if (!handle.equals(MemorySegment.NULL)) {
            var status = NativeStatus.decode(RgnNative.rgnNavigationProfileDestroy(handle));
            if (status != Status.READY) {
                throw failure(status, 0);
            }
            handle = MemorySegment.NULL;
        }
    }

    private void requireOpen() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL)) {
            throw new IllegalStateException("RGN navigation profile is closed");
        }
    }

    private void requireOwner() {
        if (Thread.currentThread() != owner) {
            throw failure(Status.WRONG_THREAD, 0);
        }
    }

    private static PlanningException failure(Status status, long work) {
        return new PlanningException(new Report(status, work, 0, 0, 0), null);
    }
}
