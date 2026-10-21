package fr.vriege.rgn;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.NavigationTransform;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.internal.archive.NativeArchiveIO;
import fr.vriege.rgn.internal.archive.NativeArchiveMemory;
import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.coordination.arrival.NativeArrivalLayout;
import fr.vriege.rgn.internal.coordination.arrival.NativeArrivalPlacement;
import fr.vriege.rgn.internal.coordination.arrival.NativeRestedArrivals;
import fr.vriege.rgn.internal.coordination.formation.NativeFormation;
import fr.vriege.rgn.internal.coordination.formation.NativeMovingFormation;
import fr.vriege.rgn.internal.coordination.guidance.NativeStationaryCohort;
import fr.vriege.rgn.internal.coordination.guidance.NativeStationaryGround;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.loading.NativeLibraryLoader;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.framework.ownership.NativeHandles;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.internal.ground.NativeGroundCodec;
import fr.vriege.rgn.internal.motion.action.NativeActionTrajectories;
import fr.vriege.rgn.internal.motion.action.NativeActionTrajectoryStrategy;
import fr.vriege.rgn.internal.motion.avoidance.NativeAvoidanceMemory;
import fr.vriege.rgn.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.rgn.internal.motion.control.NativeControllerCodec;
import fr.vriege.rgn.internal.motion.profile.NativeAgentProfileCodec;
import fr.vriege.rgn.internal.motion.steering.NativeSteeringCodec;
import fr.vriege.rgn.internal.motion.trajectory.NativeSmoothingStrategy;
import fr.vriege.rgn.internal.planning.compute.NativeCompute;
import fr.vriege.rgn.internal.query.observer.NativeQueryObserver;
import fr.vriege.rgn.internal.query.path.NativePathData;
import fr.vriege.rgn.internal.query.provider.NativeProvider;
import fr.vriege.rgn.internal.query.services.NativeQueryCapabilities;
import fr.vriege.rgn.internal.surface.streaming.NativeSurfaceStreaming;
import fr.vriege.rgn.internal.world.NativeVolumeCodec;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.avoidance.AvoidanceSystem;
import fr.vriege.rgn.navigation.avoidance.ContextConfig;
import fr.vriege.rgn.navigation.avoidance.ContextSetup;
import fr.vriege.rgn.navigation.avoidance.ContextSteering;
import fr.vriege.rgn.navigation.avoidance.OrcaAvoidance;
import fr.vriege.rgn.navigation.avoidance.OrcaConfig;
import fr.vriege.rgn.navigation.avoidance.OrcaSetup;
import fr.vriege.rgn.navigation.coordination.Congestion;
import fr.vriege.rgn.navigation.coordination.CongestionConfig;
import fr.vriege.rgn.navigation.coordination.CongestionSetup;
import fr.vriege.rgn.navigation.coordination.FormationConfig;
import fr.vriege.rgn.navigation.coordination.FormationJob;
import fr.vriege.rgn.navigation.coordination.FormationLayout;
import fr.vriege.rgn.navigation.coordination.FormationSetup;
import fr.vriege.rgn.navigation.coordination.ReservationConfig;
import fr.vriege.rgn.navigation.coordination.ReservationSetup;
import fr.vriege.rgn.navigation.coordination.Reservations;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutAlgorithm;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutParticipant;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutResult;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalPlacementAlgorithm;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalPlacementResult;
import fr.vriege.rgn.navigation.coordination.arrival.RestedArrivalParticipant;
import fr.vriege.rgn.navigation.coordination.arrival.RestedArrivalResult;
import fr.vriege.rgn.navigation.coordination.guidance.PreparedStationaryCohort;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortGrant;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortMember;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundBody;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundQuery;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundResult;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundWork;
import fr.vriege.rgn.navigation.engine.NavigationEngine;
import fr.vriege.rgn.navigation.engine.NavigationEngineConfig;
import fr.vriege.rgn.navigation.engine.NavigationLinkConstraint;
import fr.vriege.rgn.navigation.engine.NavigationLinkPhysics;
import fr.vriege.rgn.navigation.events.NavigationEvents;
import fr.vriege.rgn.navigation.ground.GroundNavigation;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.models.MotionModels;
import fr.vriege.rgn.navigation.movement.MovementController;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovingFormationAgent;
import fr.vriege.rgn.navigation.movement.MovingFormationConfig;
import fr.vriege.rgn.navigation.movement.MovingFormationProgram;
import fr.vriege.rgn.navigation.movement.MovingFormationResult;
import fr.vriege.rgn.navigation.movement.MovingFormationSetup;
import fr.vriege.rgn.navigation.planners.NavigationPlanners;
import fr.vriege.rgn.navigation.providers.NavigationProvider;
import fr.vriege.rgn.navigation.providers.ProviderSetup;
import fr.vriege.rgn.navigation.query.NavigationPath;
import fr.vriege.rgn.navigation.query.PathData;
import fr.vriege.rgn.navigation.query.QueryCapabilities;
import fr.vriege.rgn.navigation.query.QueryExpansionListener;
import fr.vriege.rgn.navigation.query.QueryObserver;
import fr.vriege.rgn.navigation.scheduler.NavigationScheduler;
import fr.vriege.rgn.navigation.scheduler.SchedulerConfig;
import fr.vriege.rgn.navigation.steering.SteeringConfig;
import fr.vriege.rgn.navigation.steering.SteeringObservation;
import fr.vriege.rgn.navigation.steering.SteeringSetup;
import fr.vriege.rgn.navigation.trajectory.ActionTrajectory;
import fr.vriege.rgn.navigation.trajectory.ActionTrajectoryStrategy;
import fr.vriege.rgn.navigation.trajectory.RetainedTrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.navigation.world.ChunkLimits;
import fr.vriege.rgn.navigation.world.ComputeBackend;
import fr.vriege.rgn.navigation.world.ComputeCapabilities;
import fr.vriege.rgn.navigation.world.DomainRoutes;
import fr.vriege.rgn.navigation.world.IncrementalAlgorithm;
import fr.vriege.rgn.navigation.world.IncrementalConfig;
import fr.vriege.rgn.navigation.world.IncrementalSetup;
import fr.vriege.rgn.navigation.world.NavigationChunk;
import fr.vriege.rgn.navigation.world.NavigationConnectivity;
import fr.vriege.rgn.navigation.world.NavigationModifiers;
import fr.vriege.rgn.navigation.world.NavigationResolution;
import fr.vriege.rgn.navigation.world.NavigationSemantics;
import fr.vriege.rgn.navigation.world.NavigationStreaming;
import fr.vriege.rgn.navigation.world.NavigationVolume;
import fr.vriege.rgn.navigation.world.NavigationWorld;
import fr.vriege.rgn.navigation.world.NavigationWorldArchive;
import fr.vriege.rgn.navigation.world.StreamingConfig;
import fr.vriege.rgn.navigation.world.StreamingSetup;
import fr.vriege.rgn.navigation.world.SurfaceStreaming;
import fr.vriege.rgn.navigation.world.SurfaceStreamingConfig;
import fr.vriege.rgn.navigation.world.SurfaceStreamingSetup;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import fr.vriege.rgn.navigation.world.WorldArchiveLimits;
import fr.vriege.rgn.runtime.CancellationToken;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeVersion;
import fr.vriege.rgn.runtime.RetainedMemoryBudget;
import java.io.IOException;
import java.io.InputStream;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.Objects;
import java.util.function.BiConsumer;
import java.util.function.BiFunction;
import java.util.function.Consumer;
import java.util.function.Function;

/**
 * Root of the Java SDK and capability boundary for one native library instance.
 *
 * <p>Loading resolves every required ABI 1.54 function, reads the native version structure and rejects an
 * incompatible binary immediately. The object itself owns no closeable native handle and is
 * intended to live for the duration of the process. Native libraries loaded by the JVM cannot be
 * reliably unloaded while SDK objects may still exist.</p>
 *
 * <p>Resources created by different {@code RGN} instances must not be mixed, even when
 * both instances resolve to the same file. The SDK checks this for relationships such as adding a
 * volume to a world or assigning a path to a controller.</p>
 *
 * @see #load(Path)
 * @see #loadDefault()
 */
public final class RGN {
    /** Builds synchronized native physical trajectories without publishing reservations.
     * @param agents individual body/support/capability observations
     * @param guide continuous action-free guide frames
     * @param config layout, timing and terrain measurement policy
     * @return complete physical result or explicit refusal */
    public MovingFormationResult movingFormation(
            List<MovingFormationAgent> agents, List<NavigationTransform> guide, MovingFormationConfig config) {
        return NativeMovingFormation.build(nativeFunctions, agents, guide, config, null, 0);
    }
    /** Builds a group using shared chained configuration.
     * @param agents individual observations
     * @param guide guide frames
     * @param configure configuration
     * @return physical result */
    public MovingFormationResult movingFormation(
            List<MovingFormationAgent> agents,
            List<NavigationTransform> guide,
            Consumer<MovingFormationSetup> configure) {
        return movingFormation(agents, guide, MovingFormationConfig.configure(configure));
    }

    /** Generates native target geometry before querying per-agent terrain costs.
     * @param count number of targets
     * @param radius largest reserved body radius
     * @param frame world-space placement
     * @param configure shared formation settings; custom slots are supplied directly instead
     * @return bounded layout result; this does not certify reachability
     */
    public FormationLayout formationLayout(
            int count, float radius, NavigationTransform frame, Consumer<FormationSetup> configure) {
        return formationLayout(count, radius, frame, FormationConfig.configure(configure));
    }

    /** Generates native target geometry before querying per-agent terrain costs.
     * @param count number of targets
     * @param radius largest reserved body radius
     * @param frame world-space placement
     * @param config shared formation settings
     * @return bounded layout result
     */
    public FormationLayout formationLayout(int count, float radius, NavigationTransform frame, FormationConfig config) {
        return NativeFormation.layout(
                nativeFunctions, Objects.requireNonNull(config), Objects.requireNonNull(frame), count, radius);
    }
    /**
     * Creates an independently owned formation placement job.
     *
     * @param configure fluent formation limits/layout
     * @return owned placement job
     */
    public FormationJob formation(Consumer<FormationSetup> configure) {
        return formation(FormationConfig.configure(configure));
    }
    /**
     * Creates an independently owned formation placement job.
     *
     * @param config formation limits/layout
     * @return owned placement job
     */
    public FormationJob formation(FormationConfig config) {
        return FormationJob.create(nativeFunctions, config);
    }
    /**
     * Creates the native congestion service.
     * @param configure settings
     * @return owned service
     */
    public Congestion congestion(Consumer<CongestionSetup> configure) {
        return congestion(CongestionConfig.configure(configure));
    }
    /**
     * Creates the native congestion service.
     * @param config settings
     * @return owned service
     */
    public Congestion congestion(CongestionConfig config) {
        return Congestion.create(nativeFunctions, config);
    }
    /**
     * Creates the native reservations service.
     * @param configure settings
     * @return owned service
     */
    public Reservations reservations(Consumer<ReservationSetup> configure) {
        return reservations(ReservationConfig.configure(configure));
    }
    /**
     * Creates the native reservations service.
     * @param config settings
     * @return owned service
     */
    public Reservations reservations(ReservationConfig config) {
        return Reservations.create(nativeFunctions, config);
    }

    /** Proposes a contained native arrival region without planning or publishing a route.
     * All controls are explicit; the original region, terrain and physical checks stay with the caller.
     * @param algorithm geometric policy
     * @param participants immutable body observations and user precisions
     * @param self participant index
     * @param option positive proposal index; zero belongs to the original route
     * @param maximumOptions upper exclusive proposal bound
     * @param margin user tracking separation
     * @return geometric result only, without an arrival guarantee
     */
    public ArrivalLayoutResult proposeArrivalRegion(
            ArrivalLayoutAlgorithm algorithm,
            List<ArrivalLayoutParticipant> participants,
            long self,
            long option,
            long maximumOptions,
            float margin) {
        return NativeArrivalLayout.propose(
                nativeFunctions, algorithm, participants, self, option, maximumOptions, margin);
    }

    /** Prepares a complete native cohort without publishing motion.
     * @param algorithm explicit geometry/assignment policy
     * @param participants immutable body observations and user precisions
     * @param option positive orientation option
     * @param maximumOptions exclusive option bound and orientation period
     * @param margin user body/tracking separation
     * @param maximumBytes admitted native scratch bound
     * @param control cancellation, deadline and optional shared admission ledger
     * @return input-ordered subsets or an explicit refusal, with peak admitted scratch
     */
    public ArrivalPlacementResult prepareArrivalPlacement(
            ArrivalPlacementAlgorithm algorithm,
            List<ArrivalLayoutParticipant> participants,
            long option,
            long maximumOptions,
            float margin,
            long maximumBytes,
            ExecutionControl control) {
        return NativeArrivalPlacement.prepare(
                nativeFunctions, algorithm, participants, option, maximumOptions, margin, maximumBytes, control);
    }

    /** Proposes own generated endpoints only when the complete cohort is at exact rest
     * in its original regions. Precision is unchanged; no arrival or motion is published.
     * The owner must deny obligatory route/action replacement and still validate revisions,
     * certify support/dynamics/separation and atomically install any replacement plans.
     * @param participants complete immutable request snapshot, including completed members
     * @param maximumParticipants explicit cohort quota
     * @param maximumBytes explicit admitted native scratch bound, excluding Java transport
     * @param control cancellation, deadline and optional shared admission ledger
     * @return pending input indices and contained subsets, or an explicit refusal */
    public RestedArrivalResult proposeRestedArrivals(
            List<RestedArrivalParticipant> participants,
            long maximumParticipants,
            long maximumBytes,
            ExecutionControl control) {
        return NativeRestedArrivals.propose(nativeFunctions, participants, maximumParticipants, maximumBytes, control);
    }

    /** Proposes a bounded Ground route around immutable stationary observations.
     * This grants no movement, body ownership, controller replacement or arrival.
     * The owner validates revisions, fits/certifies motion and publishes atomically.
     * A NO_PATH result concerns the finite candidate graph, not geometric impossibility.
     * @param query complete immutable observations, explicit geometry and routing quotas
     * @param terrain borrowed full swept terrain oracle; unknown space must be rejected
     * @param work cumulative work for the proposal quota, returned even on refusal
     * @param control cooperative cancellation/deadline and same optional admission ledger
     * @return native chords or explicit refusal, with no retained inputs or callbacks */
    public StationaryGroundResult proposeStationaryGroundRoute(
            StationaryGroundQuery query,
            TrajectoryConstraint terrain,
            StationaryGroundWork work,
            ExecutionControl control) {
        return NativeStationaryGround.propose(nativeFunctions, query, terrain, work, control);
    }

    /** Prepares an explicitly granted stationary Ground cohort without publication or movement.
     * All requests are captured before world callbacks. The finite native search is incomplete;
     * refusal yields a diagnostic owner, and no margin, order or budget is silently changed.
     * @param members complete controllable members at exact rest
     * @param fixed complete immutable fixed observations, excluding members
     * @param grant explicit collective ceilings, margin and forecast settings
     * @param control required shared native ledger, cancellation and deadline
     * @return closeable native preparation; candidates close independently
     */
    public PreparedStationaryCohort prepareStationaryGroundCohort(
            List<StationaryCohortMember> members,
            List<StationaryGroundBody> fixed,
            StationaryCohortGrant grant,
            ExecutionControl control) {
        return NativeStationaryCohort.prepare(nativeFunctions, members, fixed, grant, control);
    }

    /** Retains an immutable host/native collision oracle independently of its originating handle.
     * @param constraint immutable, thread-safe collision snapshot
     * @return owned oracle */
    public RetainedTrajectoryConstraint retainConstraint(TrajectoryConstraint constraint) {
        return NativeHandles.create(
                arena -> NativeTrajectoryConstraint.retain(nativeFunctions, constraint, arena),
                value -> new RetainedTrajectoryConstraint(nativeFunctions, value),
                nativeFunctions.constraints()::constraintDestroy);
    }

    /** Creates retained routing for fine provider paths, shareable by compatible agents.
     * @param configure native limits and LPA-star/D-star Lite strategy
     * @param flow repair every landing state for a shared goal
     * @return owned native context */
    public DomainRoutes domainRoutes(Consumer<IncrementalSetup> configure, boolean flow) {
        return domainRoutes(IncrementalConfig.configure(configure), flow);
    }

    /** Creates retained routing from an immutable configuration.
     * @param config native limits and strategy
     * @param flow repair the complete goal field
     * @return owned context */
    public DomainRoutes domainRoutes(IncrementalConfig config, boolean flow) {
        return DomainRoutes.create(nativeFunctions, config, flow);
    }

    /** Creates an empty native coarse graph.
     * @return owned graph */
    public NavigationConnectivity connectivity() {
        return NativeHandles.create(
                nativeFunctions.topology()::connectivityCreate,
                h -> new NavigationConnectivity(nativeFunctions, h),
                nativeFunctions.topology()::connectivityDestroy);
    }

    /** Returns owned empty native archive.
     * @return owned empty native archive */
    public NavigationWorldArchive worldArchive() {
        return NativeHandles.create(
                nativeFunctions.archive()::worldArchiveCreate,
                h -> new NavigationWorldArchive(nativeFunctions, h),
                nativeFunctions.archive()::worldArchiveDestroy);
    }
    /** Reads the existing native binary format.
     * @param input bytes or borrowed host stream
     * @param limits native allocation limits
     * @return owned decoded resource
     */
    public NavigationChunk readChunk(byte[] input, ChunkLimits limits) {
        return NativeHandles.create(
                arena -> nativeFunctions
                        .archive()
                        .chunkRead(
                                NativeArchiveIO.input(input, arena), NativeArchiveMemory.limits(arena, limits), arena),
                h -> new NavigationChunk(nativeFunctions, h),
                nativeFunctions.archive()::chunkDestroy);
    }
    /** Reads the existing native binary format.
     * @param input bytes or borrowed host stream
     * @param limits native allocation limits
     * @return owned decoded resource
     * @throws IOException host I/O failure
     */
    public NavigationChunk readChunk(InputStream input, ChunkLimits limits) throws IOException {
        return NativeArchiveIO.io(() -> NativeHandles.create(
                arena -> NativeArchiveIO.input(
                        input,
                        arena,
                        descriptor -> nativeFunctions
                                .archive()
                                .chunkRead(descriptor, NativeArchiveMemory.limits(arena, limits), arena)),
                h -> new NavigationChunk(nativeFunctions, h),
                nativeFunctions.archive()::chunkDestroy));
    }
    /** Reads the existing native binary format.
     * @param input bytes or borrowed host stream
     * @param limits native allocation limits
     * @return owned decoded resource
     */
    public NavigationWorldArchive readWorldArchive(byte[] input, WorldArchiveLimits limits) {
        return NativeHandles.create(
                arena -> nativeFunctions
                        .archive()
                        .worldArchiveRead(
                                NativeArchiveIO.input(input, arena), NativeArchiveMemory.limits(arena, limits), arena),
                h -> new NavigationWorldArchive(nativeFunctions, h),
                nativeFunctions.archive()::worldArchiveDestroy);
    }
    /** Reads the existing native binary format.
     * @param input bytes or borrowed host stream
     * @param limits native allocation limits
     * @return owned decoded resource
     * @throws IOException host I/O failure
     */
    public NavigationWorldArchive readWorldArchive(InputStream input, WorldArchiveLimits limits) throws IOException {
        return NativeArchiveIO.io(() -> NativeHandles.create(
                arena -> NativeArchiveIO.input(
                        input,
                        arena,
                        descriptor -> nativeFunctions
                                .archive()
                                .worldArchiveRead(descriptor, NativeArchiveMemory.limits(arena, limits), arena)),
                h -> new NavigationWorldArchive(nativeFunctions, h),
                nativeFunctions.archive()::worldArchiveDestroy));
    }

    /** Retains volumes as a streamable native chunk.
     * @param volumes unique open volumes belonging to this runtime
     * @return owned chunk */
    public NavigationChunk chunk(List<NavigationVolume> volumes) {
        var selected = List.copyOf(volumes);
        if (selected.isEmpty()) throw new IllegalArgumentException("chunk requires volumes");
        return NativeHandles.create(
                arena -> {
                    var handles = arena.allocate(
                            Math.multiplyExact((long) selected.size(), ADDRESS.byteSize()), ADDRESS.byteAlignment());
                    for (int i = 0; i < selected.size(); i++) {
                        long offset = (long) i * ADDRESS.byteSize();
                        selected.get(i).borrow(nativeFunctions, value -> {
                            handles.set(ADDRESS, offset, value);
                            return null;
                        });
                    }
                    return nativeFunctions.archive().chunkCreate(handles, selected.size(), arena);
                },
                handle -> new NavigationChunk(nativeFunctions, handle),
                nativeFunctions.archive()::chunkDestroy);
    }
    /** Creates a shared retained-storage admission ledger.
     * @param maximumBytes nonnegative limit
     * @return owned ledger */
    public RetainedMemoryBudget retainedMemoryBudget(long maximumBytes) {
        if (maximumBytes < 0) throw new IllegalArgumentException("negative memory budget");
        return NativeHandles.create(
                arena -> nativeFunctions.execution().retainedBudgetCreate(maximumBytes, arena),
                value -> new RetainedMemoryBudget(nativeFunctions, value),
                nativeFunctions.execution()::retainedBudgetDestroy);
    }
    /** Creates a native area store with retained semantic policies.
     * @return owned store */
    public NavigationSemantics semantics() {
        return NativeHandles.create(
                nativeFunctions.semantics()::semanticCreate,
                value -> new NavigationSemantics(nativeFunctions, value),
                nativeFunctions.semantics()::semanticDestroy);
    }
    /** Creates a semantic store with bounded path-invalidation history.
     * @param maximumHistory record budget; zero invalidates conservatively
     * @return owned store */
    public NavigationModifiers modifiers(long maximumHistory) {
        if (maximumHistory < 0) throw new IllegalArgumentException("negative history capacity");
        return NativeHandles.create(
                arena -> nativeFunctions.modifiers().modifiersCreate(maximumHistory, arena),
                value -> new NavigationModifiers(nativeFunctions, value),
                nativeFunctions.modifiers()::modifiersDestroy);
    }
    /** Creates an empty native variable-resolution world.
     * @return owned runtime */
    public NavigationResolution resolution() {
        return NativeHandles.create(
                nativeFunctions.resolution()::resolutionCreate,
                value -> new NavigationResolution(nativeFunctions, value),
                nativeFunctions.resolution()::resolutionDestroy);
    }
    /** Configures the retained Surface runtime.
     * @param configure settings
     * @return runtime */
    public SurfaceStreaming surfaceStreaming(Consumer<SurfaceStreamingSetup> configure) {
        var setup = new SurfaceStreamingSetup();
        Objects.requireNonNull(configure).accept(setup);
        return createSurfaceStreaming(setup.config());
    }
    /** Creates a Surface runtime with a complete policy.
     * @param config residency and connection settings
     * @return owned runtime */
    public SurfaceStreaming createSurfaceStreaming(SurfaceStreamingConfig config) {
        return NativeHandles.create(
                arena -> nativeFunctions
                        .surface()
                        .surfaceStreamingCreate(NativeSurfaceStreaming.settings(arena, config), arena),
                owner -> new SurfaceStreaming(nativeFunctions, owner),
                nativeFunctions.surface()::surfaceStreamingDestroy);
    }
    /** Configures native Volume streaming without a terminal builder call.
     * @param configure synchronous setup
     * @return owned system */
    public NavigationStreaming streaming(Consumer<StreamingSetup> configure) {
        var setup = new StreamingSetup();
        Objects.requireNonNull(configure).accept(setup);
        return createStreaming(setup.config(), setup.events());
    }
    /** Creates native Volume streaming without event capture.
     * @param config residency policy
     * @return owned system */
    public NavigationStreaming createStreaming(StreamingConfig config) {
        return createStreaming(config, null);
    }
    /** Creates native streaming with an optional retained event stream.
     * @param config residency policy
     * @param events event sink, or null
     * @return owned system */
    public NavigationStreaming createStreaming(StreamingConfig config, NavigationEvents events) {
        Objects.requireNonNull(config);
        Function<MemorySegment, NavigationStreaming> create = eventHandle -> NativeHandles.create(
                arena -> {
                    var settings = NativeStructures.structure(arena, NativeAbi.StreamingSettings.SIZE);
                    settings.set(
                            JAVA_LONG, NativeAbi.StreamingSettings.MAXIMUM_LOADED_CHUNKS, config.maximumLoadedChunks());
                    settings.set(
                            JAVA_LONG, NativeAbi.StreamingSettings.MEMORY_BUDGET_BYTES, config.memoryBudgetBytes());
                    settings.set(
                            JAVA_FLOAT,
                            NativeAbi.StreamingSettings.MAXIMUM_CONNECTION_GAP,
                            config.maximumConnectionGap());
                    settings.set(ADDRESS, NativeAbi.StreamingSettings.EVENTS, eventHandle);
                    return nativeFunctions.streaming().streamingCreate(settings, arena);
                },
                handle -> new NavigationStreaming(nativeFunctions, handle),
                nativeFunctions.streaming()::streamingDestroy);
        return events == null ? create.apply(MemorySegment.NULL) : events.borrow(nativeFunctions, create);
    }
    /** Copies complete host-authored path data into native ownership. No collision certification.
     * @param data complete immutable value
     * @return owned path */
    public NavigationPath createPath(PathData data) {
        Objects.requireNonNull(data);
        return NativeHandles.create(
                arena -> nativeFunctions.path().pathCreateData(NativePathData.write(arena, data), arena),
                handle -> new NavigationPath(nativeFunctions, handle),
                nativeFunctions.path()::pathDestroy);
    }
    /** Configures a complete path without a terminal builder call.
     * @param configure synchronous setup
     * @return owned path */
    public NavigationPath createPath(Consumer<PathData.Setup> configure) {
        return createPath(PathData.configure(configure));
    }

    /** Creates a bounded native event stream.
     * @param maximumBuffered positive retention capacity
     * @return owned stream */
    public NavigationEvents events(long maximumBuffered) {
        if (maximumBuffered <= 0) throw new IllegalArgumentException("event capacity must be positive");
        return NativeHandles.create(
                arena -> nativeFunctions.events().eventsCreate(maximumBuffered, arena),
                handle -> new NavigationEvents(nativeFunctions, handle),
                nativeFunctions.events()::eventsDestroy);
    }

    /** Retains a thread-safe search expansion listener.
     * @param listener callback, invoked on the query thread
     * @return owned observer
     */
    public QueryObserver observer(QueryExpansionListener listener) {
        return NativeQueryObserver.create(nativeFunctions, listener);
    }

    /** Returns planner factories for this runtime.
     * @return planner factories */
    public NavigationPlanners planners() {
        return new NavigationPlanners(nativeFunctions);
    }

    /** Configures and retains a host provider.
     * @param configure synchronous setup callback
     * @return owned provider
     */
    public NavigationProvider provider(Consumer<ProviderSetup> configure) {
        var setup = new ProviderSetup();
        Objects.requireNonNull(configure).accept(setup);
        var handle = NativeProvider.create(nativeFunctions, setup);
        try {
            return new NavigationProvider(nativeFunctions, handle);
        } catch (RuntimeException | Error failure) {
            nativeFunctions.provider().providerDestroy(handle);
            throw failure;
        }
    }

    /** Creates an owned native OrcaAvoidance simulation.
     * @param config complete solver policy
     * @return empty native simulation
     */
    public OrcaAvoidance createOrcaAvoidance(OrcaConfig config) {
        return createAvoidance(
                config,
                NativeAvoidanceMemory::writeOrcaConfig,
                nativeFunctions.avoidance()::orcaCreate,
                OrcaAvoidance::new);
    }

    /** Creates a native ORCA simulation.
     * @param configure solver settings
     * @return empty native simulation
     */
    public OrcaAvoidance createOrcaAvoidance(Consumer<OrcaSetup> configure) {
        return createOrcaAvoidance(OrcaConfig.configured(configure));
    }
    /** Creates a native ORCA simulation.
     * @return empty simulation with native defaults */
    public OrcaAvoidance createOrcaAvoidance() {
        return createOrcaAvoidance(OrcaConfig.defaults());
    }
    /** Creates an owned native ContextSteering simulation.
     * @param config complete solver policy
     * @return empty native simulation
     */
    public ContextSteering createContextSteering(ContextConfig config) {
        return createAvoidance(
                config,
                NativeAvoidanceMemory::writeContextConfig,
                nativeFunctions.avoidance()::contextSteeringCreate,
                ContextSteering::new);
    }

    /** Creates a native ContextSteering simulation.
     * @param configure solver settings
     * @return empty native simulation
     */
    public ContextSteering createContextSteering(Consumer<ContextSetup> configure) {
        return createContextSteering(ContextConfig.configured(configure));
    }
    /** Creates a native ContextSteering simulation.
     * @return empty simulation with native defaults */
    public ContextSteering createContextSteering() {
        return createContextSteering(ContextConfig.defaults());
    }

    private <C, T extends AvoidanceSystem> T createAvoidance(
            C config,
            BiFunction<Arena, C, MemorySegment> write,
            BiConsumer<MemorySegment, MemorySegment> create,
            BiFunction<NativeFunctions, MemorySegment, T> wrap) {
        Objects.requireNonNull(config);
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(ADDRESS);
            create.accept(write.apply(arena, config), output);
            var handle = output.get(ADDRESS, 0);
            try {
                return wrap.apply(nativeFunctions, handle);
            } catch (RuntimeException | Error failure) {
                nativeFunctions.avoidance().avoidanceDestroy(handle);
                throw failure;
            }
        }
    }

    /**
     * Reads a built-in backend profile from the loaded binary.
     * @param domain stable identifier from NavigationDomains
     * @return native feature and algorithm applicability
     */
    public QueryCapabilities queryCapabilities(long domain) {
        return NativeQueryCapabilities.read(
                (output, arena) -> nativeFunctions.provider().queryCapabilities(domain, output));
    }

    /** Returns model factories and registries backed by this runtime.
     * @return dynamics factories */
    public MotionModels motionModels() {
        return new MotionModels(nativeFunctions);
    }

    /** Prepares an immutable native ballistic/guided curve, without creating a link.
     * @param from takeoff position
     * @param to landing position
     * @param maximumGuidePoints retained guide budget
     * @param configure chained physical envelope
     * @return owned pure curve */
    public ActionTrajectory actionTrajectory(
            Vec3 from, Vec3 to, int maximumGuidePoints, Consumer<NavigationLinkPhysics> configure) {
        return actionTrajectory(from, to, maximumGuidePoints, NavigationLinkConstraint.configure(configure));
    }
    /** Prepares a curve from an existing action envelope.
     * @param from takeoff position
     * @param to landing position
     * @param maximumGuidePoints retained guide budget
     * @param constraint physical envelope
     * @return owned pure curve */
    public ActionTrajectory actionTrajectory(
            Vec3 from, Vec3 to, int maximumGuidePoints, NavigationLinkConstraint constraint) {
        return NativeActionTrajectories.create(nativeFunctions, from, to, constraint, maximumGuidePoints);
    }

    /** Retains a host-defined pure continuous action curve with the native ownership contract.
     * @param duration positive finite duration
     * @param strategy immutable/thread-safe sampling; never mutate a live body
     * @return owned curve */
    public ActionTrajectory actionTrajectory(float duration, ActionTrajectoryStrategy strategy) {
        return NativeActionTrajectoryStrategy.create(nativeFunctions, duration, strategy);
    }

    private final NativeFunctions nativeFunctions;
    private final NativeVersion version;

    private RGN(Path loadedLibrary) {
        nativeFunctions = new NativeFunctions(loadedLibrary);
        version = nativeFunctions.version();
    }

    /**
     * Loads and validates an explicitly selected native library.
     *
     * <p>This is the preferred production entry point because deployment code controls the exact
     * binary. The path is canonicalized before it is passed to the JVM loader. The native-access
     * launch option described in the package documentation is still required.</p>
     *
     * @param library path to the platform shared library, never a directory
     * @return a ready SDK instance bound to that library
     * @throws NullPointerException if {@code library} is null
     * @throws IllegalArgumentException if the path does not identify a regular file
     * @throws UnsatisfiedLinkError if the operating system cannot load the binary or a required ABI
     *     symbol is missing
     * @throws IllegalStateException if the library implements an incompatible ABI
     */
    public static RGN load(Path library) {
        Objects.requireNonNull(library, "library");
        return new RGN(NativeLibraryLoader.load(library));
    }

    /**
     * Locates, loads and validates a native library using the development search policy.
     *
     * <p>The system property {@code rgn.native.library} has precedence over the
     * {@code RGN_NATIVE_LIBRARY} environment variable. Conventional build directories
     * are considered only when neither configured path resolves to a file.</p>
     * @return a ready SDK instance
     * @throws IllegalStateException if no library can be found or its ABI is incompatible
     * @throws UnsatisfiedLinkError if the selected binary cannot be loaded
     */
    public static RGN loadDefault() {
        return new RGN(NativeLibraryLoader.loadDefault());
    }

    /**
     * Returns the immutable version and capability snapshot captured during loading.
     *
     * @return native ABI, product version and capabilities; never null
     */
    public NativeVersion version() {
        return version;
    }

    /** Checks the same backend/algorithm admission used when creating native routes.
     * @param backend requested execution backend
     * @param algorithm requested field strategy
     * @return supported capabilities or explicit refusal reason */
    public ComputeCapabilities computeCapabilities(ComputeBackend backend, IncrementalAlgorithm algorithm) {
        return NativeCompute.capabilities(nativeFunctions, backend, algorithm);
    }

    /**
     * Returns the canonical file loaded by this SDK instance.
     *
     * @return absolute native-library path
     */
    public Path nativeLibrary() {
        return nativeFunctions.library();
    }

    /**
     * Creates the high-level navigation composition root recommended for applications.
     *
     * @param config diagnostics and engine-level resource policy
     * @return owned navigation engine
     */
    public NavigationEngine createNavigationEngine(NavigationEngineConfig config) {
        Objects.requireNonNull(config, "config");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeConfig = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_CREATE_INFO);
            nativeConfig.set(
                    JAVA_LONG,
                    NativeAbi.EngineCreateInfo.MAXIMUM_DIAGNOSTIC_RECORDS,
                    config.maximumDiagnosticRecords());
            nativeConfig.set(JAVA_LONG, NativeAbi.EngineCreateInfo.WORKER_COUNT, config.workerCount());
            nativeConfig.set(JAVA_LONG, NativeAbi.EngineCreateInfo.MAXIMUM_QUEUED_JOBS, config.maximumQueuedJobs());
            nativeConfig.set(JAVA_LONG, NativeAbi.EngineCreateInfo.MAXIMUM_CACHED_PATHS, config.maximumCachedPaths());
            nativeConfig.set(
                    JAVA_LONG, NativeAbi.EngineCreateInfo.MAXIMUM_CACHED_PATH_BYTES, config.maximumCachedPathBytes());
            nativeConfig.set(
                    JAVA_LONG, NativeAbi.EngineCreateInfo.MAXIMUM_RETAINED_BYTES, config.maximumRetainedBytes());
            nativeConfig.set(
                    JAVA_INT, NativeAbi.EngineCreateInfo.LOCAL_REBUILD_PRIORITY, config.localRebuildPriority());
            nativeConfig.set(
                    JAVA_INT, NativeAbi.EngineCreateInfo.NEAR_AGENT_PRIORITY_BOOST, config.nearAgentPriorityBoost());
            nativeConfig.set(JAVA_FLOAT, NativeAbi.EngineCreateInfo.NEAR_AGENT_DISTANCE, config.nearAgentDistance());
            nativeConfig.set(
                    JAVA_FLOAT, NativeAbi.EngineCreateInfo.STATIONARY_OBSTACLE_SPEED, config.stationaryObstacleSpeed());
            nativeConfig.set(
                    JAVA_FLOAT,
                    NativeAbi.EngineCreateInfo.STATIONARY_OBSTACLE_SECONDS,
                    config.stationaryObstacleSeconds());
            nativeConfig.set(
                    JAVA_FLOAT,
                    NativeAbi.EngineCreateInfo.TEMPORARY_OBSTACLE_PADDING,
                    config.temporaryObstaclePadding());
            return new NavigationEngine(
                    nativeFunctions, nativeFunctions.engine().engineCreate(nativeConfig, arena));
        }
    }

    /**
     * Creates a navigation engine with bounded production defaults.
     *
     * @return owned navigation engine
     */
    public NavigationEngine createNavigationEngine() {
        return createNavigationEngine(NavigationEngineConfig.defaults());
    }

    /**
     * Creates an initially empty navigation volume.
     *
     * <p>Geometry importers normally use {@link NavigationVolume#replaceOccupied(Bounds3,
     * List)} for regional ingestion and reserve single-cell mutations for small dynamic
     * changes. Allocation and distance-field limits are enforced natively; exceeding them is
     * reported with {@link NativeException}.</p>
     * @param config bounds, resolution and memory limits
     * @return an owned mutable volume
     * @throws NullPointerException if {@code config} is null
     * @throws NativeException if native construction fails
     */
    public NavigationVolume createVolume(VolumeConfig config) {
        Objects.requireNonNull(config, "config");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeConfig = NativeStructures.structure(arena, NativeAbi.Size.VOLUME_CONFIG);
            NativeVolumeCodec.writeVolumeConfig(nativeConfig, config);
            return new NavigationVolume(
                    nativeFunctions, nativeFunctions.volume().volumeCreate(nativeConfig, arena));
        }
    }

    /**
     * Creates an empty mutable world used to assemble volumes and capture snapshots.
     *
     * @return an owned world
     * @throws NativeException if native construction fails
     */
    public NavigationWorld createWorld() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment config = NativeStructures.structure(arena, NativeAbi.Size.WORLD_CONFIG);
            return new NavigationWorld(nativeFunctions, nativeFunctions.world().worldCreate(config, arena));
        }
    }

    /**
     * Creates a bounded asynchronous query scheduler.
     *
     * <p>Schedulers own native worker threads and should normally be scoped to an application,
     * server world or simulation partition rather than to an individual request.</p>
     *
     * @param config worker and queue limits
     * @return an owned scheduler
     * @throws NullPointerException if {@code config} is null
     * @throws NativeException if worker creation fails
     */
    public NavigationScheduler createScheduler(SchedulerConfig config) {
        return createScheduler(config, MemorySegment.NULL);
    }
    /** Creates a scheduler publishing native lifecycle events.
     * @param config worker and queue limits
     * @param events optional stream from this SDK, retained by the scheduler
     * @return owned scheduler */
    public NavigationScheduler createScheduler(SchedulerConfig config, NavigationEvents events) {
        return events == null
                ? createScheduler(config, MemorySegment.NULL)
                : events.borrow(nativeFunctions, owner -> createScheduler(config, owner));
    }

    private NavigationScheduler createScheduler(SchedulerConfig config, MemorySegment events) {
        Objects.requireNonNull(config, "config");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeConfig = NativeStructures.structure(arena, NativeAbi.Size.SCHEDULER_CONFIG);
            nativeConfig.set(ADDRESS, NativeAbi.SchedulerConfig.EVENTS, events);
            nativeConfig.set(JAVA_INT, NativeAbi.SchedulerConfig.WORKER_COUNT, config.workerCount());
            nativeConfig.set(
                    JAVA_LONG, NativeAbi.SchedulerConfig.MAXIMUM_QUEUED_QUERIES, config.maximumQueuedQueries());
            return new NavigationScheduler(
                    nativeFunctions, nativeFunctions.scheduler().schedulerCreate(nativeConfig, arena));
        }
    }

    /** Evaluates native local intent; the caller feeds it to avoidance and world constraints.
     * @param observation current host state
     * @param config local intent policy
     * @return native preferred velocity before collision avoidance
     */
    public Vec3 steer(SteeringObservation observation, SteeringConfig config) {
        Objects.requireNonNull(observation);
        Objects.requireNonNull(config);
        try (Arena arena = Arena.ofConfined()) {
            var input = NativeStructures.structure(arena, NativeAbi.SteeringObservation.SIZE);
            var policy = NativeStructures.structure(arena, NativeAbi.SteeringIntent.SIZE);
            var output = arena.allocate(NativeAbi.Size.VEC3, 4);
            NativeGeometry.writeVec3(input, NativeAbi.SteeringObservation.POSITION, observation.position());
            NativeGeometry.writeVec3(input, NativeAbi.SteeringObservation.VELOCITY, observation.velocity());
            NativeGeometry.writeVec3(input, NativeAbi.SteeringObservation.FORWARD, observation.forward());
            NativeSteeringCodec.writeSteering(policy, config);
            nativeFunctions.steering().steeringEvaluate(input, policy, output);
            return NativeGeometry.readVec3(output, 0);
        }
    }
    /** Configures and evaluates one intent without a terminal build call.
     * @param observation current host state
     * @param configure configuration callback
     * @return native preferred velocity before collision avoidance
     */
    public Vec3 steer(SteeringObservation observation, Consumer<SteeringSetup> configure) {
        return steer(observation, SteeringSetup.configured(configure));
    }

    /**
     * Creates a stateful path-following controller for one logical agent.
     *
     * <p>The profile describes traversal and kinematic constraints. It is copied during native
     * construction, so caller-owned domain/action lists may be discarded after this method returns.
     * The returned controller is not a rigid-body simulator; see {@link MovementController}.</p>
     * @param agent dimensions, kinematic limits and application-defined traversal identifiers
     * @param config path-following tolerances
     * @return an owned movement controller
     * @throws NullPointerException if either argument is null
     * @throws NativeException if native construction fails
     */
    public MovementController createMovementController(AgentProfile agent, MovementControllerConfig config) {
        Objects.requireNonNull(agent, "agent");
        Objects.requireNonNull(config, "config");
        try (NativeSmoothingStrategy strategy = new NativeSmoothingStrategy(
                        nativeFunctions, config.motionPlan().smoothing());
                Arena arena = Arena.ofConfined()) {
            MemorySegment nativeAgent = NativeStructures.structure(arena, NativeAbi.Size.AGENT_PROFILE);
            MemorySegment nativeConfig = NativeStructures.structure(arena, NativeAbi.Size.CONTROLLER_CONFIG);
            NativeAgentProfileCodec.writeAgentProfile(arena, nativeAgent, agent);
            NativeControllerCodec.writeControllerConfig(nativeConfig, config);
            strategy.attachController(nativeConfig);
            return new MovementController(
                    nativeFunctions, nativeFunctions.movement().movementCreate(nativeAgent, nativeConfig, arena));
        }
    }

    /**
     * Rasterizes immutable triangle geometry into a walkable ground navigation mesh.
     *
     * <p>This operation can be expensive and should not run on a render, simulation or network
     * event thread. Agent radius, height, climb and slope are baked into the result. Building a new
     * instance does not mutate existing meshes, enabling hosts to publish replacements atomically
     * while concurrent readers finish against the previous generation.</p>
     *
     * @param geometry packed finite triangle geometry
     * @param bounds world-space rasterization bounds enclosing the geometry of interest
     * @param config resolution, agent envelope, polygonization policy and defensive budgets
     * @return an owned immutable ground navigation mesh
     * @throws NullPointerException if an argument is null
     * @throws NativeException if ground navigation is unavailable, the geometry is invalid, a
     *     budget is exceeded or rasterization fails
     */
    public GroundNavigation createGroundNavigation(
            TriangleMesh geometry, Bounds3 bounds, GroundNavigationConfig config) {
        Objects.requireNonNull(geometry, "geometry");
        Objects.requireNonNull(bounds, "bounds");
        Objects.requireNonNull(config, "config");
        float[] coordinates = geometry.coordinates();
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment triangles = coordinates.length == 0
                    ? MemorySegment.NULL
                    : arena.allocate((long) coordinates.length * Float.BYTES, Float.BYTES);
            if (coordinates.length != 0) {
                triangles.copyFrom(MemorySegment.ofArray(coordinates));
            }
            MemorySegment nativeBounds = arena.allocate(NativeAbi.Size.AABB, Float.BYTES);
            NativeGeometry.writeBounds(nativeBounds, 0, bounds);
            MemorySegment nativeConfig = NativeStructures.structure(arena, NativeAbi.Size.GROUND_SETTINGS);
            NativeGroundCodec.writeGroundConfig(nativeConfig, config);
            return new GroundNavigation(
                    nativeFunctions,
                    nativeFunctions
                            .ground()
                            .groundCreate(triangles, geometry.triangleCount(), nativeBounds, nativeConfig, arena));
        }
    }
    /** Creates a monotonic cancellation token for shared native execution control.
     * @return owned token */
    public CancellationToken cancellationToken() {
        try (var arena = Arena.ofConfined()) {
            var output = arena.allocate(ADDRESS);
            nativeFunctions.execution().cancellationCreate(output);
            return new CancellationToken(nativeFunctions, output.get(ADDRESS, 0));
        }
    }
    /** Retains native group geometry and support for exact common execution.
     * @param agents members with individual capabilities and retained supports
     * @param guide ordered formation guide frames
     * @param config native settings
     * @param control shared execution control
     * @return owned program containing success or failure diagnostics */
    public MovingFormationProgram prepareMovingFormation(
            List<MovingFormationAgent> agents,
            List<NavigationTransform> guide,
            MovingFormationConfig config,
            ExecutionControl control) {
        return NativeMovingFormation.prepare(nativeFunctions, agents, guide, config, null, 0, control);
    }
}
