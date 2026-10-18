package fr.vriege.rgn.internal.calls;

import fr.vriege.rgn.internal.calls.actions.NativeActionsCalls;
import fr.vriege.rgn.internal.calls.archive.NativeArchiveCalls;
import fr.vriege.rgn.internal.calls.arrival.NativeArrivalLayoutCalls;
import fr.vriege.rgn.internal.calls.avoidance.NativeAvoidanceCalls;
import fr.vriege.rgn.internal.calls.batch.NativeBatchCalls;
import fr.vriege.rgn.internal.calls.compute.NativeComputeCalls;
import fr.vriege.rgn.internal.calls.congestion.NativeCongestionCalls;
import fr.vriege.rgn.internal.calls.constraints.NativeConstraintsCalls;
import fr.vriege.rgn.internal.calls.engine.NativeEngineCalls;
import fr.vriege.rgn.internal.calls.engine.actions.NativeEngineActionsCalls;
import fr.vriege.rgn.internal.calls.engine.agents.NativeEngineAgentsCalls;
import fr.vriege.rgn.internal.calls.engine.coordination.NativeEngineCoordinationCalls;
import fr.vriege.rgn.internal.calls.engine.models.NativeEngineModelsCalls;
import fr.vriege.rgn.internal.calls.engine.playback.NativeEnginePlaybackCalls;
import fr.vriege.rgn.internal.calls.engine.queries.NativeEngineQueriesCalls;
import fr.vriege.rgn.internal.calls.engine.world.NativeEngineWorldCalls;
import fr.vriege.rgn.internal.calls.events.NativeEventsCalls;
import fr.vriege.rgn.internal.calls.execution.NativeExecutionCalls;
import fr.vriege.rgn.internal.calls.formation.NativeFormationCalls;
import fr.vriege.rgn.internal.calls.ground.NativeGroundCalls;
import fr.vriege.rgn.internal.calls.guidance.NativeStationaryGroundCalls;
import fr.vriege.rgn.internal.calls.incremental.NativeIncrementalCalls;
import fr.vriege.rgn.internal.calls.inspection.NativeInspectionCalls;
import fr.vriege.rgn.internal.calls.mapf.NativeMapfCalls;
import fr.vriege.rgn.internal.calls.model.NativeModelCalls;
import fr.vriege.rgn.internal.calls.modifiers.NativeModifiersCalls;
import fr.vriege.rgn.internal.calls.movement.NativeMovementCalls;
import fr.vriege.rgn.internal.calls.navigator.NativeNavigatorCalls;
import fr.vriege.rgn.internal.calls.observer.NativeObserverCalls;
import fr.vriege.rgn.internal.calls.path.NativePathCalls;
import fr.vriege.rgn.internal.calls.planner.NativePlannerCalls;
import fr.vriege.rgn.internal.calls.playback.NativePlaybackCalls;
import fr.vriege.rgn.internal.calls.policy.NativePolicyCalls;
import fr.vriege.rgn.internal.calls.provider.NativeProviderCalls;
import fr.vriege.rgn.internal.calls.reservation.NativeReservationCalls;
import fr.vriege.rgn.internal.calls.resolution.NativeResolutionCalls;
import fr.vriege.rgn.internal.calls.runtime.NativeCallContext;
import fr.vriege.rgn.internal.calls.scheduler.NativeSchedulerCalls;
import fr.vriege.rgn.internal.calls.semantics.NativeSemanticsCalls;
import fr.vriege.rgn.internal.calls.spatial.NativeSpatialCalls;
import fr.vriege.rgn.internal.calls.steering.NativeSteeringCalls;
import fr.vriege.rgn.internal.calls.streaming.NativeStreamingCalls;
import fr.vriege.rgn.internal.calls.surface.NativeSurfaceCalls;
import fr.vriege.rgn.internal.calls.tactical.NativeTacticalCalls;
import fr.vriege.rgn.internal.calls.topology.NativeTopologyCalls;
import fr.vriege.rgn.internal.calls.tracking.NativeTrackingCalls;
import fr.vriege.rgn.internal.calls.trajectory.NativeTrajectoryCalls;
import fr.vriege.rgn.internal.calls.volume.NativeVolumeCalls;
import fr.vriege.rgn.internal.calls.world.NativeWorldCalls;
import fr.vriege.rgn.runtime.NativeVersion;
import java.nio.file.Path;

/** Composition root for feature-owned ABI adapters. */
public final class NativeFunctions {
    private final NativeCallContext context;
    private final NativeArrivalLayoutCalls arrivalLayout;
    private final NativeStationaryGroundCalls stationaryGround;
    private final NativeActionsCalls actions;
    private final NativeArchiveCalls archive;
    private final NativeAvoidanceCalls avoidance;
    private final NativeBatchCalls batch;
    private final NativeComputeCalls compute;
    private final NativeCongestionCalls congestion;
    private final NativeConstraintsCalls constraints;
    private final NativeEngineCalls engine;
    private final NativeEngineActionsCalls engineActions;
    private final NativeEngineAgentsCalls engineAgents;
    private final NativeEngineCoordinationCalls engineCoordination;
    private final NativeEngineModelsCalls engineModels;
    private final NativeEnginePlaybackCalls enginePlayback;
    private final NativeEngineQueriesCalls engineQueries;
    private final NativeEngineWorldCalls engineWorld;
    private final NativeEventsCalls events;
    private final NativeExecutionCalls execution;
    private final NativeFormationCalls formation;
    private final NativeGroundCalls ground;
    private final NativeIncrementalCalls incremental;
    private final NativeInspectionCalls inspection;
    private final NativeMapfCalls mapf;
    private final NativeModelCalls model;
    private final NativeModifiersCalls modifiers;
    private final NativeMovementCalls movement;
    private final NativeNavigatorCalls navigator;
    private final NativeObserverCalls observer;
    private final NativePathCalls path;
    private final NativePlannerCalls planner;
    private final NativePlaybackCalls playback;
    private final NativePolicyCalls policy;
    private final NativeProviderCalls provider;
    private final NativeReservationCalls reservation;
    private final NativeResolutionCalls resolution;
    private final NativeSchedulerCalls scheduler;
    private final NativeSemanticsCalls semantics;
    private final NativeSpatialCalls spatial;
    private final NativeSteeringCalls steering;
    private final NativeStreamingCalls streaming;
    private final NativeSurfaceCalls surface;
    private final NativeTacticalCalls tactical;
    private final NativeTopologyCalls topology;
    private final NativeTrackingCalls tracking;
    private final NativeTrajectoryCalls trajectory;
    private final NativeVolumeCalls volume;
    private final NativeWorldCalls world;

    public NativeStationaryGroundCalls stationaryGround() {
        return stationaryGround;
    }

    public NativeArrivalLayoutCalls arrivalLayout() {
        return arrivalLayout;
    }

    public NativeFunctions(Path library) {
        context = new NativeCallContext(library);
        arrivalLayout = new NativeArrivalLayoutCalls(context);
        stationaryGround = new NativeStationaryGroundCalls(context);
        actions = new NativeActionsCalls(context);
        archive = new NativeArchiveCalls(context);
        avoidance = new NativeAvoidanceCalls(context);
        batch = new NativeBatchCalls(context);
        compute = new NativeComputeCalls(context);
        congestion = new NativeCongestionCalls(context);
        constraints = new NativeConstraintsCalls(context);
        engine = new NativeEngineCalls(context);
        engineActions = new NativeEngineActionsCalls(context);
        engineAgents = new NativeEngineAgentsCalls(context);
        engineCoordination = new NativeEngineCoordinationCalls(context);
        engineModels = new NativeEngineModelsCalls(context);
        enginePlayback = new NativeEnginePlaybackCalls(context);
        engineQueries = new NativeEngineQueriesCalls(context);
        engineWorld = new NativeEngineWorldCalls(context);
        events = new NativeEventsCalls(context);
        execution = new NativeExecutionCalls(context);
        formation = new NativeFormationCalls(context);
        ground = new NativeGroundCalls(context);
        incremental = new NativeIncrementalCalls(context);
        inspection = new NativeInspectionCalls(context);
        mapf = new NativeMapfCalls(context);
        model = new NativeModelCalls(context);
        modifiers = new NativeModifiersCalls(context);
        movement = new NativeMovementCalls(context);
        navigator = new NativeNavigatorCalls(context);
        observer = new NativeObserverCalls(context);
        path = new NativePathCalls(context);
        planner = new NativePlannerCalls(context);
        playback = new NativePlaybackCalls(context);
        policy = new NativePolicyCalls(context);
        provider = new NativeProviderCalls(context);
        reservation = new NativeReservationCalls(context);
        resolution = new NativeResolutionCalls(context);
        scheduler = new NativeSchedulerCalls(context);
        semantics = new NativeSemanticsCalls(context);
        spatial = new NativeSpatialCalls(context);
        steering = new NativeSteeringCalls(context);
        streaming = new NativeStreamingCalls(context);
        surface = new NativeSurfaceCalls(context);
        tactical = new NativeTacticalCalls(context);
        topology = new NativeTopologyCalls(context);
        tracking = new NativeTrackingCalls(context);
        trajectory = new NativeTrajectoryCalls(context);
        volume = new NativeVolumeCalls(context);
        world = new NativeWorldCalls(context);
        context.verifyVersion();
    }

    public NativeActionsCalls actions() {
        return actions;
    }

    public NativeArchiveCalls archive() {
        return archive;
    }

    public NativeAvoidanceCalls avoidance() {
        return avoidance;
    }

    public NativeBatchCalls batch() {
        return batch;
    }

    public NativeComputeCalls compute() {
        return compute;
    }

    public NativeCongestionCalls congestion() {
        return congestion;
    }

    public NativeConstraintsCalls constraints() {
        return constraints;
    }

    public NativeEngineCalls engine() {
        return engine;
    }

    public NativeEngineActionsCalls engineActions() {
        return engineActions;
    }

    public NativeEngineAgentsCalls engineAgents() {
        return engineAgents;
    }

    public NativeEngineCoordinationCalls engineCoordination() {
        return engineCoordination;
    }

    public NativeEngineModelsCalls engineModels() {
        return engineModels;
    }

    public NativeEnginePlaybackCalls enginePlayback() {
        return enginePlayback;
    }

    public NativeEngineQueriesCalls engineQueries() {
        return engineQueries;
    }

    public NativeEngineWorldCalls engineWorld() {
        return engineWorld;
    }

    public NativeEventsCalls events() {
        return events;
    }

    public NativeExecutionCalls execution() {
        return execution;
    }

    public NativeFormationCalls formation() {
        return formation;
    }

    public NativeGroundCalls ground() {
        return ground;
    }

    public NativeIncrementalCalls incremental() {
        return incremental;
    }

    public NativeInspectionCalls inspection() {
        return inspection;
    }

    public NativeMapfCalls mapf() {
        return mapf;
    }

    public NativeModelCalls model() {
        return model;
    }

    public NativeModifiersCalls modifiers() {
        return modifiers;
    }

    public NativeMovementCalls movement() {
        return movement;
    }

    public NativeNavigatorCalls navigator() {
        return navigator;
    }

    public NativeObserverCalls observer() {
        return observer;
    }

    public NativePathCalls path() {
        return path;
    }

    public NativePlannerCalls planner() {
        return planner;
    }

    public NativePlaybackCalls playback() {
        return playback;
    }

    public NativePolicyCalls policy() {
        return policy;
    }

    public NativeProviderCalls provider() {
        return provider;
    }

    public NativeReservationCalls reservation() {
        return reservation;
    }

    public NativeResolutionCalls resolution() {
        return resolution;
    }

    public NativeSchedulerCalls scheduler() {
        return scheduler;
    }

    public NativeSemanticsCalls semantics() {
        return semantics;
    }

    public NativeSpatialCalls spatial() {
        return spatial;
    }

    public NativeSteeringCalls steering() {
        return steering;
    }

    public NativeStreamingCalls streaming() {
        return streaming;
    }

    public NativeSurfaceCalls surface() {
        return surface;
    }

    public NativeTacticalCalls tactical() {
        return tactical;
    }

    public NativeTopologyCalls topology() {
        return topology;
    }

    public NativeTrackingCalls tracking() {
        return tracking;
    }

    public NativeTrajectoryCalls trajectory() {
        return trajectory;
    }

    public NativeVolumeCalls volume() {
        return volume;
    }

    public NativeWorldCalls world() {
        return world;
    }

    public NativeVersion version() {
        return context.version();
    }

    public Path library() {
        return context.library();
    }

    public void check(int status) {
        context.check(status);
    }
}
