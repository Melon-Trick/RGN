// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;
import rgn.navigation.field.DestinationTable;

import java.lang.foreign.SymbolLookup;
import java.nio.file.Path;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.coordination.GroupStart;
import rgn.coordination.GroupStop;
import rgn.coordination.PermitProtection;
import rgn.coordination.PhaseCoordination;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.internal.runtime.NativeLibrary;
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
        if (args.length == 2 && SymbolLookup.loaderLookup().find("rgnAbiVersion").isPresent())
            throw new AssertionError("C contract export in the installed JNI library");
        values();
        controls(path);
        System.out.println("PASS binding runtime: loading/ABI, public values, controls");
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

        for (var name : new String[] {
                 "runtime/profile/NativeNavigationProfile",
                 "runtime/session/NativeNavigationSession", "runtime/planning/NativeMixedPlanner",
                 "runtime/navigation/NativePlan", "runtime/navigation/NativeExecution",
                 "runtime/steering/NativeSteeringRegistry",
                 "transport/avoidance/NativeAvoidanceSnapshot",
                 "transport/avoidance/SeparationWire"})
            require(Vec3.class.getResource("/rgn/internal/" + name + ".class") == null,
                    "retired FFM owner absent: " + name);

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
