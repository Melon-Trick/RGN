// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;
import rgn.navigation.field.DestinationTable;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.coordination.GroupStart;
import rgn.coordination.GroupStop;
import rgn.coordination.PermitProtection;
import rgn.coordination.PhaseCoordination;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.session.SessionWire;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceTrace;
import rgn.motion.avoidance.SeparationProof;
import rgn.motion.controls.PlanarControls;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringTargets;
import rgn.movement.AnchorValidator;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.field.DestinationField;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundProfileHandle;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.mixed.MixedPlanner;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalWorld;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SampledSearchRequest;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumePlanner;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

public final class BindingRuntimeContract {
    private BindingRuntimeContract() {}
    public static void main(String[] args) throws Exception {
        hostValuesBeforeLoading();
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var path = Path.of(args[0]);
        loading(path);
        statuses();
        repairDispositions();
        values();
        lifetime();
        controls(path);
        System.out.println(
            "PASS binding runtime: loading/ABI, statuses, values, lifetime, controls");
    }
    private static void hostValuesBeforeLoading() {
        require(DestinationField.class.isInterface() && RegionalRoute.class.isInterface() &&
                    RegionalWorld.class.isInterface(),
                "regional and destination resources expose owner contracts");
        var fieldRevision = new DestinationField.Revisions(new Revision(1, 0), new Revision(2, 0));
        var noStep = new DestinationTable.Lookup(Status.READY, Optional.empty(), 0, 0);
        var region = new RegionalRoute.Anchor(new Revision(3, 0), 0);
        require(fieldRevision.graph().equals(new Revision(2, 0)) && noStep.step().isEmpty() &&
                    region.local() == 0,
                "regional IDs and field absence remain pure values before loading native code");

        require(GroundPlanner.class.isInterface() && VolumePlanner.class.isInterface() &&
                    MixedPlanner.class.isInterface() && GroundProfileHandle.class.isInterface(),
                "providers and specialized profile expose contracts without resource constructors");
        for (var type :
             new Class<?>[] {GroundPlanner.class, VolumePlanner.class, MixedPlanner.class})
            for (var method : type.getDeclaredMethods())
                require(!method.getName().startsWith("openResolvedProfile"),
                        "technical profile terminals belong only to internal implementations");
        require(NavigationSession.class.isInterface() && GroundSession.class.isInterface() &&
                    MixedSession.class.isInterface() &&
                    NavigationSession.class.isAssignableFrom(GroundSession.class) &&
                    NavigationSession.class.isAssignableFrom(MixedSession.class),
                "session contracts share one public role without resource constructors");
        require(NavigationSession.Disposition.values().length == 6 &&
                    NavigationSession.Disposition.valueOf("RESTART_REQUIRED") ==
                        NavigationSession.Disposition.RESTART_REQUIRED,
                "repair values are usable without loading native code");
        require(GroundRequest.Up.values().length == 6 &&
                    GroundRequest.Up.valueOf("NEGATIVE_Z") == GroundRequest.Up.NEGATIVE_Z,
                "mesh axes are pure public values before loading native code");
        for (var method : GroundPlanner.class.getDeclaredMethods()) {
            for (var parameter : method.getParameterTypes())
                require(parameter != MovementSequenceRequest.class &&
                            parameter != SampledSearchRequest.class,
                        "generic preparation has one family owner: " + method);
        }
        require(MovementValidator.class.isAssignableFrom(GroundHost.class) &&
                    MovementValidator.class.isAssignableFrom(VolumeHost.class),
                "domain hosts implement the same physical validation role");
        require(VolumeHost.Region.values().length == 5 &&
                    VolumeHost.Region.valueOf("MIXED_UNKNOWN") == VolumeHost.Region.MIXED_UNKNOWN,
                "public classifications are usable before loading a native library");
        var result = new MovementValidator.Validation(Status.STALE, 0);
        AnchorValidator anchor = (body, state, work) -> result;
        MovementValidator phase = (body, movement, bounds, work) -> result;
        require(anchor.validate(1, null, 0) == result && phase.validate(1, null, null, 0) == result,
                "state and phase validators use the same pure result without a mesh");
    }

    private static void loading(Path path) throws Exception {
        NativeLibrary.load(path);
        // Distinct public façades all use the same loader and canonical location.
        GroundPlanner.load(path.getParent().resolve(".").resolve(path.getFileName()));
        VolumePlanner.load(path);
        Steering.load(path);
        var failure = new AtomicReference<Throwable>();
        var thread = new Thread(() -> {
            try {
                NativeLibrary.load(path);
            } catch (Throwable thrown) {
                failure.set(thrown);
            }
        });
        thread.start();
        thread.join();
        if (failure.get() != null)
            throw new AssertionError(failure.get());
        try {
            // This existing file must be refused before any attempted native load.
            NativeLibrary.load(path.getParent());
            throw new AssertionError("another location accepted");
        } catch (IllegalStateException expected) {
        }
        require(RgnNative.rgnAbiVersion() == RgnNative.rgnAbiCurrent(), "actual native ABI");
    }
    private static void repairDispositions() {
        require(SessionWire.disposition(RgnNative.rgnRepairAccepted()) ==
                        NavigationSession.Disposition.ACCEPTED &&
                    SessionWire.disposition(RgnNative.rgnRepairRefused()) ==
                        NavigationSession.Disposition.REFUSED,
                "repair decoding uses explicit native codes");
        for (int code : new int[] {-1, Integer.MAX_VALUE}) {
            try {
                SessionWire.disposition(code);
                throw new AssertionError("unknown repair disposition accepted");
            } catch (LinkageError expected) {
            }
        }
    }

    private static void statuses() {
        for (var status : Status.values())
            require(NativeStatus.decode(NativeStatus.encode(status)) == status,
                    "closed status roundtrip");
        require(NativeStatus.decode(RgnNative.rgnReady()) == Status.READY &&
                    NativeStatus.encode(Status.AUTHORITY_UNRESOLVED) ==
                        RgnNative.rgnAuthorityUnresolved(),
                "mapping uses native codes, not Java ordinal as an ABI");
        for (int code : new int[] {-1, Integer.MAX_VALUE}) {
            try {
                NativeStatus.decode(code);
                throw new AssertionError("unknown status accepted");
            } catch (LinkageError expected) {
            }
        }
    }
    private static void values() {
        for (var type : new Class<?>[] {Vec3.class,
                                        Bounds.class,
                                        Triangle.class,
                                        Revision.class,
                                        State.class,
                                        Status.class,
                                        Contact.class,
                                        MovementPhase.class,
                                        PlanSmoothing.class,
                                        SmoothingPass.class,
                                        Steering.class,
                                        SteeringGuard.class,
                                        SteeringRecipe.class,
                                        Observation.class,
                                        AvoidanceSnapshot.class,
                                        AvoidanceTrace.class,
                                        SteeringTargets.class,
                                        NavigationPlan.class,
                                        MovementExecution.class,
                                        PathFollowing.class,
                                        PhaseCoordination.class,
                                        CubicMovement.class,
                                        MovementMetric.class,
                                        EndpointSupport.class,
                                        SampledMovement.class,
                                        SampledMovementStep.class,
                                        SteeringPhase.class,
                                        SteeringPhase.Trajectory.class,
                                        OrientedFollowing.class,
                                        NavigationOptions.class,
                                        GroupStart.class,
                                        GroupStop.class,
                                        PermitProtection.class,
                                        SeparationProof.class,
                                        NavigationRequest.class,
                                        NavigationSections.class,
                                        MovementRequest.class,
                                        SearchStrategy.class,
                                        IncrementalStrategy.class,
                                        NavigationProfile.class,
                                        NavigationProfile.Builder.class,
                                        MovementSequenceRequest.class,
                                        PreparationSettings.class,
                                        PreparationLimits.class,
                                        SampledSearchRequest.class,
                                        MovementValidator.class,
                                        AnchorValidator.class,
                                        GroundHost.class,
                                        VolumeHost.class,
                                        GroundRequest.class,
                                        VolumeRequest.class,
                                        MixedRequest.class,
                                        MovementPreparation.class,
                                        NavigationSession.class,
                                        GroundSession.class,
                                        MixedSession.class,
                                        GroundPlanner.class,
                                        VolumePlanner.class,
                                        MixedPlanner.class,
                                        GroundProfileHandle.class,
                                        DestinationField.class,
                                        RegionalGeometry.class,
                                        RegionalRefinement.class,
                                        RegionalRoute.class,
                                        RegionalWorld.class})
            require(type.getResource("/" + type.getName().replace('.', '/') + ".class") != null,
                    "new public value type packaged");
        for (var name : new String[] {"GroundRequest$Vec3",
                                      "GroundRequest$Bounds",
                                      "GroundRequest$Triangle",
                                      "GroundRequest$Revision",
                                      "GroundRequest$State",
                                      "GroundPlanner$Status",
                                      "GroundRequest$Contact",
                                      "GroundPlanner$Phase",
                                      "PlanSmoothing",
                                      "SmoothingPass",
                                      "Steering",
                                      "SteeringGuard",
                                      "SteeringRecipe",
                                      "SteeringWire",
                                      "GroundExecution$Observation",
                                      "SteeringTargets",
                                      "FieldSteering",
                                      "QueueSteering",
                                      "SectionSteering",
                                      "SideSteering",
                                      "TrafficSteering",
                                      "YieldSteering",
                                      "Flock",
                                      "AvoidanceSnapshot",
                                      "AvoidanceTrace",
                                      "GroupWire",
                                      "GroundPlanner$Plan",
                                      "GroundPlanner$Report",
                                      "GroundPlanner$PlanningException",
                                      "GroundPlanner$HostCallbacks",
                                      "GroundExecution",
                                      "ExecutionWire",
                                      "PathFollowing",
                                      "PhaseCoordination",
                                      "GroundRequest$Move",
                                      "GroundRequest$Metric",
                                      "GroundRequest$EndpointSupport",
                                      "GroundSequenceRequest$SampledMove",
                                      "GroundSequenceRequest$SampledStep",
                                      "SteeringPhase",
                                      "OrientedFollowing",
                                      "NavigationOptions",
                                      "GroupStart",
                                      "GroupStop",
                                      "PermitProtection",
                                      "NavigationRequest",
                                      "NavigationSections",
                                      "MovementRequest",
                                      "NavigationRequestWire",
                                      "NavigationSectionsWire",
                                      "NavigationSectionReportWire",
                                      "MovementRequestWire",
                                      "GroundRequest$Strategy",
                                      "NavigationSession$Strategy",
                                      "NavigationProfile",
                                      "NavigationProfileWire",
                                      "GroundSequenceRequest",
                                      "GroundSequenceRequest$Phase",
                                      "GroundSequenceRequest$Settings",
                                      "GroundSequenceRequest$Limits",
                                      "SampledSearchRequest",
                                      "SampledSearchRequest$Node",
                                      "SampledSearchRequest$Edge",
                                      "SampledSearchRequest$Limits",
                                      "GroundHost",
                                      "GroundHost$Sample",
                                      "GroundHost$Sampler",
                                      "GroundHost$Validator",
                                      "GroundHost$AnchorValidator",
                                      "GroundHost$Validation",
                                      "VolumeHost",
                                      "VolumeHost$Classifier",
                                      "VolumeHost$Region",
                                      "VolumeHost$Classification",
                                      "GroundRequest",
                                      "VolumeRequest",
                                      "MixedRequest",
                                      "GroundWire",
                                      "VolumeWire",
                                      "GroundProfileWire",
                                      "GroundProfileHandle$Attempt",
                                      "GroundProfileHandle$AttemptLimits",
                                      "NavigationSession",
                                      "GroundSession",
                                      "MixedSession",
                                      "SessionWire",
                                      "GroundPlanner",
                                      "VolumePlanner",
                                      "MixedPlanner",
                                      "GroundProfileHandle",
                                      "MixedProfileWire",
                                      "DestinationField",
                                      "RegionalGeometry",
                                      "RegionalRefinement",
                                      "RegionalRoute",
                                      "RegionalWorld",
                                      "RegionalGeometryWire",
                                      "RegionalRefinementWire",
                                      "RegionalRouteWire"})
            require(Vec3.class.getResource("/rgn/" + name + ".class") == null,
                    "obsolete nested value type removed: " + name);

        require(NavigationProfile.class.isInterface() &&
                    NavigationProfile.Builder.class.isInterface(),
                "profile and fluent builder expose contracts");
        require(PermitProtection.class.isInterface(),
                "permit protection exposes an owner contract");
        require(SteeringPhase.class.isInterface() && SteeringPhase.Trajectory.class.isInterface(),
                "physical phase and borrowed trajectory expose contracts");
        for (var type : new Class<?>[] {SteeringPhase.class,
                                        OrientedFollowing.class,
                                        NavigationOptions.class,
                                        GroupStart.class,
                                        GroupStop.class,
                                        PermitProtection.class,
                                        AvoidanceSnapshot.class,
                                        AvoidanceTrace.class,
                                        SeparationProof.class,
                                        NavigationRequest.class,
                                        NavigationSections.class,
                                        MovementRequest.class,
                                        SearchStrategy.class,
                                        IncrementalStrategy.class,
                                        NavigationProfile.class,
                                        NavigationProfile.Builder.class,
                                        MovementSequenceRequest.class,
                                        PreparationSettings.class,
                                        PreparationLimits.class,
                                        SampledSearchRequest.class,
                                        MovementValidator.class,
                                        AnchorValidator.class,
                                        GroundHost.class,
                                        VolumeHost.class,
                                        GroundRequest.class,
                                        VolumeRequest.class,
                                        MixedRequest.class,
                                        MovementPreparation.class,
                                        NavigationSession.class,
                                        GroundSession.class,
                                        MixedSession.class,
                                        GroundPlanner.class,
                                        VolumePlanner.class,
                                        MixedPlanner.class,
                                        GroundProfileHandle.class,
                                        DestinationField.class,
                                        RegionalGeometry.class,
                                        RegionalRefinement.class,
                                        RegionalRoute.class,
                                        RegionalWorld.class})
            noNativeApi(type);

        for (var contact : Contact.values()) {
            require(MovementWire.contact(MovementWire.contact(contact)) == contact,
                    "contact metadata round trip");
        }
        try {
            MovementWire.contact(Integer.MAX_VALUE);
            throw new AssertionError("unknown physical contact accepted");
        } catch (LinkageError expected) {
        }

        try (var arena = Arena.ofConfined()) {
            var point = RgnVec3.allocate(arena);
            var revision = RgnRevision.allocate(arena);
            var bounds = RgnBounds.allocate(arena);
            var state = RgnState.allocate(arena);
            var vector = new Vec3(1e12 + .25, -3.5, 7.75);
            var source = new Revision(0x123456789ABCDEFL, Long.MAX_VALUE);
            var box = new Bounds(vector, new Vec3(vector.x() + 1, 2, 9));
            GeometryWire.write(point, vector);
            GeometryWire.write(revision, source);
            GeometryWire.write(bounds, box);
            require(GeometryWire.point(point).equals(vector) &&
                        GeometryWire.revision(revision).equals(source) &&
                        GeometryWire.bounds(bounds).equals(box),
                    "double coordinates and identities are unchanged");
            for (var support : new OptionalLong[] {OptionalLong.empty(), OptionalLong.of(0),
                                                   OptionalLong.of(23)}) {
                var observed = new State(vector, new Vec3(-1, 2, -3), support, Long.MAX_VALUE);
                GeometryWire.write(state, observed);
                require(GeometryWire.state(state).equals(observed),
                        "absence and support zero remain distinct");
                GeometryWire.write(state, new State(vector, vector, OptionalLong.empty(), 0));
                require(GeometryWire.state(state).support().isEmpty(),
                        "no stale support bit on reuse");
            }
            var observation = RgnObservation.allocate(arena);
            var physical = new State(vector, vector, OptionalLong.of(0), Long.MAX_VALUE);
            for (var owner : List.of(Optional.of(source), Optional.of(new Revision(0, 0)),
                                     Optional.<Revision>empty())) {
                var observed = new Observation(17, source, Long.MAX_VALUE, 2.5, physical, owner);
                MovementWire.write(observation, observed);
                require(
                    MovementWire.observation(observation).equals(observed),
                    "physical observation preserves clock/body/version and owner absent or zero");
            }
        }
    }
    private static void noNativeApi(Class<?> type) {
        for (var method : type.getDeclaredMethods()) {
            require(!method.getReturnType().getPackageName().equals("java.lang.foreign"),
                    "physical public contract has no raw native return: " + method);
            for (var parameter : method.getParameterTypes())
                require(!parameter.getPackageName().equals("java.lang.foreign"),
                        "physical public contract has no raw native parameter: " + method);
        }
        for (var nested : type.getDeclaredClasses())
            noNativeApi(nested);
    }

    private static void lifetime() throws InterruptedException {
        MemorySegment expired;
        try (var arena = Arena.ofConfined()) {
            var memory = RgnVec3.allocate(arena);
            expired = memory;
            GeometryWire.write(memory, new Vec3(1, 2, 3));
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    GeometryWire.point(memory);
                } catch (Throwable thrown) {
                    failure.set(thrown);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof WrongThreadException,
                    "confined input is not accessed cross-thread");
            try {
                GeometryWire.write(arena.allocate(8), new Vec3(1, 2, 3));
                throw new AssertionError("undersized layout accepted");
            } catch (IndexOutOfBoundsException expected) {
            }
        }
        try {
            GeometryWire.point(expired);
            throw new AssertionError("expired memory read");
        } catch (IllegalStateException expected) {
        }
    }
    private static void controls(Path path) throws Exception {
        var controls = PlanarControls.load(path);
        var up = new Vec3(0, 1, 0);
        var settings = new PlanarControls.Settings(up, .01, 1e-12, true);
        var east = new Vec3(1, 0, 0);
        var forward = controls.select(east, east, settings);
        var sideways = controls.select(east, new Vec3(0, 0, 1), settings);
        require(forward.status() == Status.READY && forward.longitudinal() == 1 &&
                    forward.lateral() == 0,
                "actual native forward selection");
        require(sideways.status() == Status.READY && sideways.longitudinal() == 0 &&
                    sideways.lateral() == -1,
                "camera-relative action uses the native calculation");
        var invalid = controls.select(
            east, east, new PlanarControls.Settings(new Vec3(0, 0, 0), .01, 1e-12, true));
        require(invalid.status() == Status.INVALID && invalid.longitudinal() == 0 &&
                    invalid.lateral() == 0,
                "actual native refusal is decoded and neutral");
        require(PlanarControls.class.getResource("/rgn/motion/controls/PlanarControls.class") !=
                        null &&
                    PlanarControls.class.getResource("/rgn/PlanarControls.class") == null,
                "one active public controls type, no stale old-package class");
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
}
