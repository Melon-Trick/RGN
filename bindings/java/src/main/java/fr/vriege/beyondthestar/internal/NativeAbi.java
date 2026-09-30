package fr.vriege.beyondthestar.internal;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceAgentState;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceMotionIntent;
import fr.vriege.beyondthestar.navigation.coordination.CongestionObservation;
import fr.vriege.beyondthestar.navigation.coordination.FormationAgent;
import fr.vriege.beyondthestar.navigation.coordination.FormationAssignment;
import fr.vriege.beyondthestar.navigation.coordination.FormationInfo;
import fr.vriege.beyondthestar.navigation.coordination.FormationSlot;
import fr.vriege.beyondthestar.navigation.coordination.MapfAgent;
import fr.vriege.beyondthestar.navigation.coordination.MapfInfo;
import fr.vriege.beyondthestar.navigation.coordination.MapfStep;
import fr.vriege.beyondthestar.navigation.coordination.PreparedReservation;
import fr.vriege.beyondthestar.navigation.coordination.PreparedReservationCatalog;
import fr.vriege.beyondthestar.navigation.coordination.PreparedTrafficAgent;
import fr.vriege.beyondthestar.navigation.coordination.ReservationConflict;
import fr.vriege.beyondthestar.navigation.coordination.ReservationInfo;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRequest;
import fr.vriege.beyondthestar.navigation.coordination.ReservationSample;
import fr.vriege.beyondthestar.navigation.coordination.TimedPoint;
import fr.vriege.beyondthestar.navigation.engine.TemporaryObstacleObservation;
import fr.vriege.beyondthestar.navigation.engine.TrafficForecast;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugLink;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugPolygon;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugTile;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingState;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import fr.vriege.beyondthestar.navigation.inspection.InspectionPrimitive;
import fr.vriege.beyondthestar.navigation.models.DrivenMovement;
import fr.vriege.beyondthestar.navigation.models.DrivenState;
import fr.vriege.beyondthestar.navigation.models.MotionControl;
import fr.vriege.beyondthestar.navigation.models.MotionDriverResult;
import fr.vriege.beyondthestar.navigation.models.MotionEnvironment;
import fr.vriege.beyondthestar.navigation.models.MotionState;
import fr.vriege.beyondthestar.navigation.models.MotionStep;
import fr.vriege.beyondthestar.navigation.models.ReservedDrivenMovement;
import fr.vriege.beyondthestar.navigation.movement.MovementCommand;
import fr.vriege.beyondthestar.navigation.movement.MovementProgress;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.movement.MovingFormationAgent;
import fr.vriege.beyondthestar.navigation.navigator.NavigationMoveEvent;
import fr.vriege.beyondthestar.navigation.navigator.NavigatorInfo;
import fr.vriege.beyondthestar.navigation.navigator.NavigatorOutput;
import fr.vriege.beyondthestar.navigation.query.PathData;
import fr.vriege.beyondthestar.navigation.query.PathInfo;
import fr.vriege.beyondthestar.navigation.query.PathPoint;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryCapabilities;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyContext;
import fr.vriege.beyondthestar.navigation.scheduler.SchedulerConfig;
import fr.vriege.beyondthestar.navigation.scheduler.SchedulerStats;
import fr.vriege.beyondthestar.navigation.steering.SteeringObservation;
import fr.vriege.beyondthestar.navigation.tactical.TacticalQuery;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanConfig;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanDiagnostics;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanSegmentInfo;
import fr.vriege.beyondthestar.navigation.trajectory.RoutePreferences;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingContext;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryInfo;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectorySample;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryTrackingInfo;
import fr.vriege.beyondthestar.navigation.world.ChunkBuildStats;
import fr.vriege.beyondthestar.navigation.world.ChunkInfo;
import fr.vriege.beyondthestar.navigation.world.ChunkLimits;
import fr.vriege.beyondthestar.navigation.world.ChunkUpdateStats;
import fr.vriege.beyondthestar.navigation.world.ComputeCapabilities;
import fr.vriege.beyondthestar.navigation.world.ConeCastQuery;
import fr.vriege.beyondthestar.navigation.world.FlowEntry;
import fr.vriege.beyondthestar.navigation.world.IncrementalInfo;
import fr.vriege.beyondthestar.navigation.world.ModifierVolume;
import fr.vriege.beyondthestar.navigation.world.PathValidation;
import fr.vriege.beyondthestar.navigation.world.RaycastQuery;
import fr.vriege.beyondthestar.navigation.world.ReachablePoint;
import fr.vriege.beyondthestar.navigation.world.ResolutionBuildResult;
import fr.vriege.beyondthestar.navigation.world.ResolutionInfo;
import fr.vriege.beyondthestar.navigation.world.ResolutionRegion;
import fr.vriege.beyondthestar.navigation.world.SegmentEvaluation;
import fr.vriege.beyondthestar.navigation.world.SemanticArea;
import fr.vriege.beyondthestar.navigation.world.SnapshotInfo;
import fr.vriege.beyondthestar.navigation.world.SpatialProjection;
import fr.vriege.beyondthestar.navigation.world.StreamingStats;
import fr.vriege.beyondthestar.navigation.world.SurfaceProjection;
import fr.vriege.beyondthestar.navigation.world.SurfaceStreamingStats;
import fr.vriege.beyondthestar.navigation.world.TopologyInfo;
import fr.vriege.beyondthestar.navigation.world.TopologyNode;
import fr.vriege.beyondthestar.navigation.world.TopologyPortal;
import fr.vriege.beyondthestar.navigation.world.UsagePolicy;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeVoxel;
import fr.vriege.beyondthestar.navigation.world.WorldArchiveInfo;
import fr.vriege.beyondthestar.navigation.world.WorldArchiveLimits;
import fr.vriege.beyondthestar.navigation.world.WorldDelta;
import fr.vriege.beyondthestar.navigation.world.WorldDeltaStats;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import java.util.Map;

/** Canonical 64-bit memory contract for native ABI 1.120. */
public final class NativeAbi {
    public static final class ReservationRecoveryBuffer {
        public static final int SIZE = 48;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long SCHEDULES = 8;
        public static final long SCHEDULE_CAPACITY = 16;
        public static final long POINTS = 24;
        public static final long POINT_CAPACITY = 32;
        public static final long INFO = 40;

        private ReservationRecoveryBuffer() {}
    }

    public static final class FormationLayoutInfo {
        public static final int SIZE = 48;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long SHAPE = 12;
        public static final long NARROWED = 16;
        public static final long RESERVED = 20;
        public static final long COLUMNS = 24;
        public static final long EVALUATIONS = 32;
        public static final long SLOT_COUNT = 40;

        private FormationLayoutInfo() {}
    }

    public static final class TrafficSettings {
        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long ENABLED = 8;
        public static final long RESERVED = 12;
        public static final long INTERVAL_SECONDS = 16;
        public static final long COOLDOWN_SECONDS = 24;
        public static final long MINIMUM_GAIN_SECONDS = 32;
        public static final long MINIMUM_GAIN_RATIO = 40;
        public static final long FORECAST_TIME_STEP = 48;
        public static final long RESERVED2 = 52;
        public static final long MAXIMUM_FORECAST_STEPS = 56;

        private TrafficSettings() {}
    }

    public static final class TrafficForecast {
        public static final int SIZE = 72;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long PATH_STATUS = 8;
        public static final long RESERVED = 12;
        public static final long SCHEDULE = 16;
        public static final long POINTS = 24;
        public static final long POINT_COUNT = 32;
        public static final long STAMPS = 40;
        public static final long STAMP_COUNT = 48;
        public static final long MAXIMUM_SPEED = 56;
        public static final long DESTINATION = 60;

        private TrafficForecast() {}
    }

    public static final class TrafficInfo {
        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long DECISION = 8;
        public static final long STATUS = 12;
        public static final long CURRENT_SECONDS = 16;
        public static final long CANDIDATE_SECONDS = 24;
        public static final long FORECAST_STEPS = 32;

        private TrafficInfo() {}
    }

    public static final class ReservationCbsSettings {
        public static final int SIZE = 48;
        public static final long STRUCT_SIZE = 0,
                STRUCT_VERSION = 4,
                MAXIMUM_NODES = 8,
                MAXIMUM_EXPANSIONS = 16,
                MAXIMUM_BYTES = 24,
                MEMORY_BUDGET = 32,
                EXECUTION = 40;

        private ReservationCbsSettings() {}
    }

    public static final class ReservationRecoverySettings {
        public static final int SIZE = 88;
        public static final long ALGORITHM = 72, RESERVED5 = 76, CBS_SETTINGS = 80;
        public static final long MAXIMUM_PRIORITY_ORDERS = 64;
        public static final long DELAY_DEPARTURE = 56;
        public static final long RESERVED4 = 60;
        public static final long BRAKING = 48;
        public static final long RESERVED3 = 52;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long TIME_STEP = 8;
        public static final long TRACKING_MARGIN = 12;
        public static final long MAXIMUM_STEPS = 16;
        public static final long GOAL_HOLD_SECONDS = 24;
        public static final long MAXIMUM_AGENTS = 32;
        public static final long MAXIMUM_POINTS = 40;

        private ReservationRecoverySettings() {}
    }

    public static final class ReservationModelObservation {
        public static final int SIZE = 88;
        public static final long BASE = 0;
        public static final long DYNAMICS = 80;

        private ReservationModelObservation() {}
    }

    public static final class ReservationRecoveryObservation {
        public static final int SIZE = 80;
        public static final long AGENT = 0;
        public static final long OBSERVED = 8;

        private ReservationRecoveryObservation() {}
    }

    public static final class ReservationRecoverySchedule {
        public static final int SIZE = 96;
        public static final long POINT_OFFSET = 0;
        public static final long POINT_COUNT = 8;
        public static final long STEPS = 16;
        public static final long TERMINAL = 24;

        private ReservationRecoverySchedule() {}
    }

    public static final class ReservationRecoveryInfo {
        public static final int SIZE = 56;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long PATH_STATUS = 8;
        public static final long RESERVATION_STATUS = 12;
        public static final long FAILED_AGENT = 16;
        public static final long OTHER_AGENT = 24;
        public static final long CONFLICT_SECONDS = 32;
        public static final long SCHEDULE_COUNT = 40;
        public static final long POINT_COUNT = 48;

        private ReservationRecoveryInfo() {}
    }

    public static final class MotionScheduleSettings {
        public static final int SIZE = 64;
        public static final long BRAKING = 56;
        public static final long RESERVED3 = 60;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long START_SECONDS = 8;
        public static final long TIME_STEP = 16;
        public static final long RESERVED = 20;
        public static final long MAXIMUM_STEPS = 24;
        public static final long GOAL_HOLD_SECONDS = 32;
        public static final long CENTER_OFFSET = 40;
        public static final long RESERVED2 = 52;

        private MotionScheduleSettings() {}
    }

    public static final class ObservationSettings {
        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long NO_LOCOMOTION = 8;
        public static final long REPLAN_ON_DEVIATION = 12;
        public static final long MAXIMUM_DEVIATION = 16;
        public static final long REPLAN_INTERVAL_SECONDS = 20;

        private ObservationSettings() {}
    }

    public static final class FormationSettings {
        public static final int SIZE = 80;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_AGENTS = 8;
        public static final long MAXIMUM_SLOTS = 16;
        public static final long MAXIMUM_EVALUATIONS = 24;
        public static final long SHAPE = 32;
        public static final long RESERVED = 36;
        public static final long COLUMNS = 40;
        public static final long SPACING = 48;
        public static final long CORRIDOR_WIDTH = 52;
        public static final long CLEARANCE_MARGIN = 56;
        public static final long RESERVED2 = 60;
        public static final long SWITCH_PENALTY = 64;

        public static final long MAXIMUM_ASSIGNMENTS = 72;

        private FormationSettings() {}
    }

    public static final class FormationAgent {
        public static final int SIZE = 40;
        public static final long ID = 0;
        public static final long POSITION = 8;
        public static final long RADIUS = 20;
        public static final long MAXIMUM_SPEED = 24;
        public static final long RESERVED = 28;
        public static final long PREVIOUS_SLOT = 32;

        private FormationAgent() {}
    }

    public static final class FormationSlot {
        public static final int SIZE = 24;
        public static final long ID = 0;
        public static final long POSITION = 8;
        public static final long CLEARANCE = 20;

        private FormationSlot() {}
    }

    public static final class FormationAssignment {
        public static final int SIZE = 40;
        public static final long AGENT = 0;
        public static final long SLOT = 8;
        public static final long POSITION = 16;
        public static final long RESERVED = 28;
        public static final long COST = 32;

        private FormationAssignment() {}
    }

    public static final class FormationInfo {
        public static final int SIZE = 56;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long SHAPE = 12;
        public static final long NARROWED = 16;
        public static final long RESERVED = 20;
        public static final long COLUMNS = 24;
        public static final long EVALUATIONS = 32;
        public static final long ASSIGNMENT_COUNT = 40;
        public static final long TOTAL_COST = 48;

        private FormationInfo() {}
    }

    public static final class MapfStep {
        private MapfStep() {}

        public static final int SIZE = 40;
        public static final long FROM = 0;
        public static final long TO = 8;
        public static final long PORTAL_INDEX = 16;
        public static final long BEGIN_SECONDS = 24;
        public static final long END_SECONDS = 32;
    }

    public static final class MapfSettings {
        private MapfSettings() {}

        public static final int SIZE = 80;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_AGENTS = 8;
        public static final long MAXIMUM_NODES = 16;
        public static final long MAXIMUM_PORTALS = 24;
        public static final long MAXIMUM_TIME_STEPS = 32;
        public static final long MAXIMUM_HIGH_LEVEL_NODES = 40;
        public static final long MAXIMUM_LOW_LEVEL_STATES = 48;
        public static final long MAXIMUM_EXPANSIONS = 56;
        public static final long MAXIMUM_RETAINED_STEPS = 64;
        public static final long TIME_STEP_SECONDS = 72;
    }

    public static final class MapfAgent {
        private MapfAgent() {}

        public static final int SIZE = 32;
        public static final long ID = 0;
        public static final long START = 8;
        public static final long GOAL = 16;
        public static final long RADIUS = 24;
        public static final long MAXIMUM_SPEED = 28;
    }

    public static final class MapfInfo {
        private MapfInfo() {}

        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long RESERVED = 12;
        public static final long GENERATION = 16;
        public static final long HIGH_LEVEL_NODES = 24;
        public static final long EXPANDED_STATES = 32;
        public static final long CONFLICTS = 40;
        public static final long ROUTE_COUNT = 48;
        public static final long SUM_ARRIVAL_SECONDS = 56;
    }

    public static final class MapfRouteInfo {
        private MapfRouteInfo() {}

        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long AGENT = 8;
        public static final long ARRIVAL_SECONDS = 16;
        public static final long POINT_COUNT = 24;
        public static final long STEP_COUNT = 32;
    }

    public static final class IncrementalSettings {
        private IncrementalSettings() {}

        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_NODES = 8;
        public static final long MAXIMUM_PORTALS = 16;
        public static final long MAXIMUM_EXPANSIONS = 24;
        public static final long ALGORITHM = 32;
        public static final long RESERVED = 36;
        public static final long FINE_GRAPH = 40;
        public static final long RESERVED2 = 44;
        public static final long MEMORY_BUDGET = 48;
        public static final long COMPUTE_BACKEND = 56;
        public static final long RESERVED3 = 60;
    }

    public static final class ComputeCapabilities {
        private ComputeCapabilities() {}

        public static final int SIZE = 544;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long BACKEND = 8;
        public static final long STATUS = 12;
        public static final long FLAGS = 16;
        public static final long ALGORITHM = 20;
        public static final long MAXIMUM_STORAGE_BYTES = 24;
        public static final long DEVICE = 32;
        public static final long MESSAGE = 288;
    }

    public static final class IncrementalInfo {
        private IncrementalInfo() {}

        public static final int SIZE = 72;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long RESERVED = 12;
        public static final long GENERATION = 16;
        public static final long GOAL = 24;
        public static final long NODE_COUNT = 32;
        public static final long PORTAL_COUNT = 40;
        public static final long EXPANDED_NODES = 48;
        public static final long REUSED_NODES = 56;
        public static final long QUEUED_NODES = 64;
    }

    public static final class FlowEntry {
        private FlowEntry() {}

        public static final int SIZE = 48;
        public static final long NODE = 0;
        public static final long NEXT = 8;
        public static final long COST = 16;
        public static final long DIRECTION = 24;
        public static final long REACHABLE = 36;
        public static final long PORTAL_INDEX = 40;
    }

    public static final class CongestionSettings {
        private CongestionSettings() {}

        public static final int SIZE = 48;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_OBSERVATIONS = 8;
        public static final long HALF_LIFE_SECONDS = 16;
        public static final long EXPIRY_SECONDS = 24;
        public static final long BLEND_FACTOR = 32;
        public static final long DEADBAND = 36;
        public static final long MAXIMUM_PENALTY = 40;
        public static final long SCOPE = 44;
    }

    public static final class ReservationRequest {
        private ReservationRequest() {}

        public static final int SIZE = 32;
        public static final long AGENT = 0;
        public static final long RADIUS = 8;
        public static final long RESERVED = 12;
        public static final long POINTS = 16;
        public static final long POINT_COUNT = 24;
    }

    public static final class ReservationSample {
        private ReservationSample() {}

        public static final int SIZE = 56;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long RESERVED = 12;
        public static final long POSITION = 16;
        public static final long VELOCITY = 28;
        public static final long NEXT_SECONDS = 40;
        public static final long RADIUS = 48;
        public static final long RESERVED2 = 52;
    }

    public static final class ReservationSettings {
        private ReservationSettings() {}

        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_AGENTS = 8;
        public static final long MAXIMUM_POINTS = 16;
        public static final long DELAY_STEP_SECONDS = 24;
        public static final long MAXIMUM_DELAY_STEPS = 32;
    }

    public static final class TimedPoint {
        private TimedPoint() {}

        public static final int SIZE = 24;
        public static final long POSITION = 0;
        public static final long RESERVED = 12;
        public static final long SECONDS = 16;
    }

    public static final class CongestionObservation {
        private CongestionObservation() {}

        public static final int SIZE = 48;
        public static final long ID = 0;
        public static final long BOUNDS = 8;
        public static final long PRESSURE = 32;
        public static final long RESERVED = 36;
        public static final long SECONDS = 40;
    }

    public static final class ReservationConflict {
        private ReservationConflict() {}

        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long RESERVED = 12;
        public static final long OTHER_AGENT = 16;
        public static final long SECONDS = 24;
    }

    public static final class ReservationInfo {
        private ReservationInfo() {}

        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long REVISION = 8;
        public static final long SECONDS = 16;
        public static final long AGENTS = 24;
        public static final long POINTS = 32;
    }

    public static final class SegmentEvaluation {
        private SegmentEvaluation() {}

        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long VALID = 8;
        public static final long COST = 12;
        public static final long MINIMUM_CLEARANCE = 16;
        public static final long RESERVED = 20;
        public static final long VALIDATION_SAMPLES = 24;
    }

    public static final class PathValidation {
        private PathValidation() {}

        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long VALID = 8;
        public static final long RESERVED = 12;
        public static final long VALIDATION_SAMPLES = 16;
    }

    public static final class RetainedConstraintSettings {
        private RetainedConstraintSettings() {}

        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long CALLBACKS = 8;
        public static final long USER_DATA = 16;
        public static final long RETAIN = 24;
        public static final long RELEASE = 32;
    }

    public static final class NavigationMoveSettings {
        private NavigationMoveSettings() {}

        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long QUERY = 8;
        public static final long USAGE = 16;
        public static final long MAXIMUM_INTER_VOLUME_GAP = 24;
        public static final long ARRIVAL_DISTANCE = 28;
        public static final long TRACKED_TARGET_REPATH_DISTANCE = 32;
        public static final long REPLAN_CHECK_INTERVAL = 36;
        public static final long QUERY_PRIORITY = 40;
        public static final long RESERVED = 44;
        public static final long MAXIMUM_REPLANS = 48;
        public static final long MAXIMUM_QUERY_RUNTIME_MS = 56;
    }

    public static final class NavigatorInfo {
        private NavigatorInfo() {}

        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATE = 8;
        public static final long RESERVED = 12;
        public static final long REQUEST = 16;
    }

    public static final class NavigatorOutput {
        private NavigatorOutput() {}

        public static final int SIZE = 176;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATE = 8;
        public static final long RESERVED = 12;
        public static final long REQUEST = 16;
        public static final long MOVEMENT = 24;
        public static final long DESTINATION = 144;
        public static final long RESERVED2 = 156;
        public static final long DESTINATIONS_REMAINING = 160;
        public static final long REPLAN_COUNT = 168;
    }

    public static final class NavigationMoveEvent {
        private NavigationMoveEvent() {}

        public static final int SIZE = 32;
        public static final long TYPE = 0;
        public static final long PATH_STATUS = 4;
        public static final long REQUEST = 8;
        public static final long DESTINATION = 16;
        public static final long RESERVED = 28;
    }

    public static final class TrajectoryTrackingSettings {
        private TrajectoryTrackingSettings() {}

        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_DEVIATION = 8;
        public static final long TARGET_MOVEMENT_THRESHOLD = 12;
        public static final long PROJECTION_SPACING = 16;
        public static final long RESERVED = 20;
        public static final long MAXIMUM_PROJECTION_SAMPLES = 24;
    }

    public static final class TrajectoryTrackingInfo {
        private TrajectoryTrackingInfo() {}

        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long PROJECTED_DISTANCE = 12;
        public static final long DEVIATION = 16;
        public static final long RESERVED = 20;
    }

    public static final class TacticalSettings {
        private TacticalSettings() {}

        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_ENUMERATED_VOXELS = 8;
        public static final long MAXIMUM_REGIONS = 16;
        public static final long MAXIMUM_VISIBILITY_PAIRS = 24;
        public static final long BUILD_VISIBILITY = 32;
        public static final long RESERVED = 36;
    }

    public static final class TacticalInfo {
        private TacticalInfo() {}

        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long RESERVED = 12;
        public static final long VOLUME = 16;
        public static final long REVISION = 24;
        public static final long REGION_COUNT = 32;
    }

    public static final class TacticalRegion {
        private TacticalRegion() {}

        public static final int SIZE = 80;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long ID = 8;
        public static final long RESERVED = 12;
        public static final long BOUNDS = 16;
        public static final long CENTER = 40;
        public static final long RESERVED2 = 52;
        public static final long VOXEL_COUNT = 56;
        public static final long ADJACENT_COUNT = 64;
        public static final long VISIBLE_COUNT = 72;
    }

    public static final class TacticalQuery {
        private TacticalQuery() {}

        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long ORIGIN = 8;
        public static final long VISIBILITY = 20;
        public static final long OBSERVERS = 24;
        public static final long OBSERVER_COUNT = 32;
        public static final long DISTANCE_WEIGHT = 40;
        public static final long VISIBILITY_WEIGHT = 44;
        public static final long SPACE_WEIGHT = 48;
        public static final long RESERVED = 52;
        public static final long MAXIMUM_RESULTS = 56;
    }

    public static final class TacticalCandidate {
        private TacticalCandidate() {}

        public static final int SIZE = 32;
        public static final long REGION = 0;
        public static final long RESERVED = 4;
        public static final long POSITION = 8;
        public static final long SCORE = 20;
        public static final long VISIBLE_OBSERVER_COUNT = 24;
    }

    public static final class ReachabilityDistance {
        private ReachabilityDistance() {}

        public static final int SIZE = 8;
        public static final long LENGTH = 0;
        public static final long FOUND = 4;
    }

    public static final class ReachablePoint {
        private ReachablePoint() {}

        public static final int SIZE = 16;
        public static final long POSITION = 0;
        public static final long PATH_LENGTH = 12;
    }

    public static final class RaycastQuery {
        private RaycastQuery() {}

        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long START = 8;
        public static final long END = 20;
        public static final long RADIUS = 32;
        public static final long COLLECT_TRAVERSAL = 36;
    }

    public static final class VolumeVoxel {
        private VolumeVoxel() {}

        public static final int SIZE = 24;
        public static final long VOLUME = 0;
        public static final long VOXEL = 8;
        public static final long RESERVED = 20;
    }

    public static final class RaycastInfo {
        private RaycastInfo() {}

        public static final int SIZE = 88;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long BLOCKED = 8;
        public static final long FRACTION = 12;
        public static final long POSITION = 16;
        public static final long NORMAL = 28;
        public static final long VOXEL = 40;
        public static final long RESERVED = 52;
        public static final long VISITED_VOXEL_COUNT = 56;
        public static final long VOLUME = 64;
        public static final long TRAVERSAL_COUNT = 72;
        public static final long HIT_TRAVERSAL_COUNT = 80;
    }

    public static final class ConeCastQuery {
        private ConeCastQuery() {}

        public static final int SIZE = 48;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long ORIGIN = 8;
        public static final long DIRECTION = 20;
        public static final long LENGTH = 32;
        public static final long HALF_ANGLE_RADIANS = 36;
        public static final long MAXIMUM_RESULTS = 40;
    }

    public static final class ConeCastInfo {
        private ConeCastInfo() {}

        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long TESTED_VOXEL_COUNT = 8;
        public static final long VOXEL_COUNT = 16;
        public static final long TRUNCATED = 24;
        public static final long RESERVED = 28;
    }

    public static final class SpatialQuerySettings {
        private SpatialQuerySettings() {}

        public static final int SIZE = 48;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long AGENT_RADIUS = 8;
        public static final long MAXIMUM_PROJECTION_DISTANCE = 12;
        public static final long MAXIMUM_VISITED_VOXELS = 16;
        public static final long RANDOM_ATTEMPT_BUDGET = 24;
        public static final long RANDOM_SEED = 32;
        public static final long SCRATCH_BUDGET = 40;
    }

    public static final class SpatialProjection {
        private SpatialProjection() {}

        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long POSITION = 8;
        public static final long VOXEL = 20;
        public static final long DISTANCE = 32;
        public static final long FOUND = 36;
    }

    public static final class SemanticArea {
        private SemanticArea() {}

        public static final int SIZE = 72;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long ID = 8;
        public static final long BOUNDS = 16;
        public static final long ACTION = 40;
        public static final long USER_DATA = 48;
        public static final long SEMANTIC = 56;
        public static final long TRAVERSAL_COST_MULTIPLIER = 60;
        public static final long PRIORITY = 64;
        public static final long BLOCKED = 68;
    }

    public static final class SemanticAnnotation {
        private SemanticAnnotation() {}

        public static final int SIZE = 80;
        public static final long PATH_POINT_INDEX = 0;
        public static final long AREA = 8;
    }

    public static final class SemanticPolicySettings {
        private SemanticPolicySettings() {}

        public static final int SIZE = 16;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long ALLOWED_SEMANTICS_MASK = 8;
        public static final long ALLOW_BLOCKED_AREAS = 12;
    }

    public static final class ReplanSettings {
        private ReplanSettings() {}

        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_VALIDATED_SEGMENTS = 8;
        public static final long MAXIMUM_REPAIR_CANDIDATES = 16;
        public static final long ENABLE_PARTIAL_REPLAN = 24;
        public static final long RESERVED = 28;
    }

    public static final class ReplanInfo {
        private ReplanInfo() {}

        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long LEVEL = 8;
        public static final long STATUS = 12;
        public static final long REJOIN_POINT_INDEX = 16;
        public static final long VALIDATED_SEGMENTS = 24;
        public static final long REPAIR_CANDIDATES_EVALUATED = 32;
        public static final long REUSED_PATH_POINTS = 40;
        public static final long SEARCHED_NODES = 48;
        public static final long HAS_PATH = 56;
        public static final long RESERVED = 60;
    }

    public static final class ProviderInfo {
        private ProviderInfo() {}

        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long DOMAIN = 8;
        public static final long BOUNDS = 16;
        public static final long REVISION = 40;
        public static final long QUERY_REVISION = 48;
        public static final long VALID = 56;
        public static final long HAS_QUERY_REVISION = 60;
    }

    public static final class EstimateInfo {
        private EstimateInfo() {}

        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long COST = 12;
        public static final long ENDPOINT = 16;
        public static final long ENDPOINT_PROJECTION_TOLERANCE = 28;
        public static final long HAS_PATH = 32;
        public static final long RESERVED = 36;
    }

    public static final class Transform {
        private Transform() {}

        public static final int SIZE = 36;
        public static final long TRANSLATION = 0, FORWARD = 12, UP = 24;
    }

    public static final class RetainedBudgetInfo {
        private RetainedBudgetInfo() {}

        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_BYTES = 8;
        public static final long USED_BYTES = 16;
    }

    public static final class OcclusionInfo {
        private OcclusionInfo() {}

        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long VOLUME_ID = 8;
        public static final long VOXEL_COUNT = 16;
    }

    public static final class ModifierVolume {
        private ModifierVolume() {}

        public static final int SIZE = 56;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long ID = 8;
        public static final long BOUNDS = 16;
        public static final long COST_MULTIPLIER = 40;
        public static final long USAGE_FLAGS = 44;
        public static final long ENABLED = 48;
        public static final long RESERVED = 52;
    }

    public static final class UsagePolicy {
        private UsagePolicy() {}

        public static final int SIZE = 20;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long ALLOWED = 8;
        public static final long REQUIRED = 12;
        public static final long BLOCKED = 16;
    }

    public static final class ModifierSnapshotInfo {
        private ModifierSnapshotInfo() {}

        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long REVISION = 8;
        public static final long COUNT = 16;
    }

    public static final class ResolutionSettings {
        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_REGIONS = 8;
        public static final long MAXIMUM_CONNECTION_GAP = 16;
        public static final long REJECT_OVERLAPS = 20;
    }

    public static final class ResolutionRegion {
        public static final int SIZE = 96;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long VOLUME = 8;
        public static final long NAME = 80;
        public static final long NAME_LENGTH = 88;
    }

    public static final class ResolutionBuildResult {
        public static final int SIZE = 280;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long RESERVED = 12;
        public static final long BUILT_REGIONS = 16;
        public static final long MESSAGE = 24;
    }

    public static final class ResolutionInfo {
        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long REGION_COUNT = 8;
        public static final long GENERATION = 16;
    }

    public static final class TransitionGenerationSettings {
        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_GAP = 8;
        public static final long ENDPOINT_INSET = 12;
        public static final long BASE_TRAVERSAL_COST = 16;
        public static final long COST_PER_UNIT = 20;
        public static final long MAXIMUM_PROVIDER_PAIRS = 24;
        public static final long MAXIMUM_GENERATED_TRANSITIONS = 32;
        public static final long ACTION = 40;
        public static final long BIDIRECTIONAL = 48;
        public static final long VALIDATE_ENDPOINTS = 52;
        public static final long REQUIRE_MATCHING_DOMAINS = 56;
        public static final long RESERVED = 60;
    }

    public static final class SurfaceStreamingSettings {
        public static final int SIZE = 88;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_LOADED_TILES = 8;
        public static final long MEMORY_BUDGET_BYTES = 16;
        public static final long TRANSITIONS = 24;
    }

    public static final class SurfaceTileSettings {
        public static final int SIZE = 120;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long ID = 8;
        public static final long BOUNDS = 16;
        public static final long ESTIMATED_BYTES = 40;
        public static final long BUILD = 48;
        public static final long USER_DATA = 88;
        public static final long LOAD = 96;
        public static final long RETAIN = 104;
        public static final long RELEASE = 112;
    }

    public static final class SurfaceStreamingStats {
        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long REGISTERED_TILES = 8;
        public static final long LOADED_TILES = 16;
        public static final long LOADED_BYTES = 24;
        public static final long LOAD_COUNT = 32;
        public static final long UNLOAD_COUNT = 40;
        public static final long REBUILD_COUNT = 48;
        public static final long FAILED_BUILD_COUNT = 56;
    }

    public static final class SurfaceProjection {
        public static final int SIZE = 48;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long PATCH = 8;
        public static final long POSITION = 16;
        public static final long NORMAL = 28;
        public static final long DISTANCE = 40;
        public static final long FOUND = 44;
    }

    public static final class TopologyNode {
        public static final int SIZE = 32;
        public static final long ID = 0;
        public static final long BOUNDS = 8;
    }

    public static final class TopologyPortal {
        public static final int SIZE = 56;
        public static final long TO = 8;
        public static final long EXIT = 16;
        public static final long ENTRY = 28;
        public static final long TRAVERSAL_COST = 40;
        public static final long RESERVED = 44;
        public static final long USER_DATA = 48;
        public static final long FROM = 0;
    }

    public static final class ConnectivityInput {
        public static final int SIZE = 48;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_CONNECTION_GAP = 8;
        public static final long MODE = 12;
        public static final long NODE_COUNT = 16;
        public static final long NODES = 24;
        public static final long PORTAL_COUNT = 32;
        public static final long PORTALS = 40;
    }

    public static final class TopologyInfo {
        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long NODE_COUNT = 8;
        public static final long PORTAL_COUNT = 16;
        public static final long GENERATION = 24;
    }

    public static final class CoarseRouteInfo {
        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long NODE_COUNT = 8;
        public static final long PORTAL_COUNT = 16;
        public static final long GENERATION = 24;
        public static final long ESTIMATED_COST = 32;
        public static final long RESERVED = 36;
    }

    public static final class ReadStream {
        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long USER_DATA = 8;
        public static final long READ = 16;
        public static final long DATA = 24;
        public static final long DATA_SIZE = 32;
    }

    public static final class WriteStream {
        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long USER_DATA = 8;
        public static final long WRITE = 16;
    }

    public static final class ChunkLimits {
        public static final int SIZE = 48;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_VOLUMES = 8;
        public static final long MAXIMUM_BOUNDARY_VOXELS = 16;
        public static final long MAXIMUM_ADJACENCY_ENTRIES = 24;
        public static final long MAXIMUM_VOXEL_COUNT = 32;
        public static final long MAXIMUM_OCCUPIED_VOXEL_COUNT = 40;
    }

    public static final class WorldArchiveLimits {
        public static final int SIZE = 88;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_ARCHIVE_BYTES = 8;
        public static final long MAXIMUM_CHUNKS = 16;
        public static final long MAXIMUM_DELTAS = 24;
        public static final long MAXIMUM_DELTA_VOXELS = 32;
        public static final long CHUNK_LIMITS = 40;
    }

    public static final class ChunkBuildSettings {
        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_CONNECTION_GAP = 8;
        public static final long RESERVED = 12;
        public static final long MAXIMUM_BOUNDARY_VOXELS_PER_CHUNK = 16;
        public static final long MAXIMUM_NEIGHBOURS_PER_VOXEL = 24;
        public static final long WORKER_COUNT = 32;
    }

    public static final class ChunkBuildStats {
        public static final int SIZE = 88;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long CHUNKS = 8;
        public static final long CHUNKS_EVALUATED = 16;
        public static final long CHUNKS_REBUILT = 24;
        public static final long CHUNKS_REUSED = 32;
        public static final long VOLUMES = 40;
        public static final long BOUNDARY_VOXELS = 48;
        public static final long CONNECTIONS = 56;
        public static final long SPATIAL_BUCKETS = 64;
        public static final long CANDIDATE_PAIRS_TESTED = 72;
        public static final long WORKERS_USED = 80;
    }

    public static final class ChunkUpdateStats {
        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long VOLUMES_TOUCHED = 8;
        public static final long VOXELS_CHANGED = 16;
        public static final long HIERARCHY_NODES_TOUCHED = 24;
    }

    public static final class WorldDeltaStats {
        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long DELTAS_APPLIED = 8;
        public static final long VOLUMES_TOUCHED = 16;
        public static final long VOXELS_CHANGED = 24;
        public static final long HIERARCHY_NODES_TOUCHED = 32;
    }

    public static final class ChunkInfo {
        public static final int SIZE = 56;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long VOLUME_COUNT = 8;
        public static final long BOUNDARY_COUNT = 16;
        public static final long BOUNDS = 24;
        public static final long HAS_BOUNDS = 48;
        public static final long RESERVED = 52;
    }

    public static final class ChunkAdjacentVoxel {
        public static final int SIZE = 16;
        public static final long VOLUME = 0;
        public static final long SPATIAL_CODE = 8;
    }

    public static final class ChunkBoundaryVoxel {
        public static final int SIZE = 48;
        public static final long SPATIAL_CODE = 0;
        public static final long VOLUME_INDEX = 8;
        public static final long LAYER = 16;
        public static final long BOUNDARY_FACES = 20;
        public static final long NAVIGABLE = 24;
        public static final long RESERVED = 28;
        public static final long ADJACENCY_COUNT = 32;
        public static final long ADJACENT = 40;
    }

    public static final class WorldChunkRecord {
        public static final int SIZE = 24;
        public static final long ID = 0;
        public static final long ESTIMATED_BYTES = 8;
        public static final long DATA = 16;
    }

    public static final class WorldDelta {
        public static final int SIZE = 56;
        public static final long SEQUENCE = 0;
        public static final long CHUNK = 8;
        public static final long BOUNDS = 16;
        public static final long OCCUPIED_COUNT = 40;
        public static final long OCCUPIED = 48;
    }

    public static final class WorldArchiveInfo {
        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long CHUNK_COUNT = 8;
        public static final long DELTA_COUNT = 16;
    }

    public static final class StreamingSettings {
        public static final int SIZE = 40;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_LOADED_CHUNKS = 8;
        public static final long MEMORY_BUDGET_BYTES = 16;
        public static final long MAXIMUM_CONNECTION_GAP = 24;
        public static final long RESERVED = 28;
        public static final long EVENTS = 32;
    }

    public static final class ChunkLoaderSettings {
        public static final int SIZE = 80;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long ID = 8;
        public static final long BOUNDS = 16;
        public static final long ESTIMATED_BYTES = 40;
        public static final long USER_DATA = 48;
        public static final long LOAD = 56;
        public static final long RETAIN = 64;
        public static final long RELEASE = 72;
    }

    public static final class StreamingInvoker {
        public static final int SIZE = 32;
        public static final long ID = 0;
        public static final long POSITION = 8;
        public static final long LOAD_RADIUS = 20;
        public static final long UNLOAD_RADIUS = 24;
        public static final long RESERVED = 28;
    }

    public static final class StreamingStats {
        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long REGISTERED_CHUNKS = 8;
        public static final long LOADED_CHUNKS = 16;
        public static final long LOADED_VOLUMES = 24;
        public static final long ESTIMATED_LOADED_BYTES = 32;
        public static final long LOAD_COUNT = 40;
        public static final long UNLOAD_COUNT = 48;
        public static final long FAILED_LOAD_COUNT = 56;
    }

    public static final class PathDataPoint {
        public static final int SIZE = 80;
        public static final long POSITION = 0;
        public static final long VOXEL = 12;
        public static final long VOLUME = 24;
        public static final long DIRECTION = 32;
        public static final long FACING_DIRECTION = 44;
        public static final long CLEARANCE = 56;
        public static final long CURVATURE = 60;
        public static final long RECOMMENDED_SPEED = 64;
        public static final long RESERVED = 68;
        public static final long REFERENCE_FRAME = 72;
    }

    public static final class PathDataSample {
        public static final int SIZE = 48;
        public static final long CENTER = 0;
        public static final long VOXEL = 12;
        public static final long AVAILABLE_RADIUS = 24;
        public static final long RESERVED = 28;
        public static final long VOLUME = 32;
        public static final long REFERENCE_FRAME = 40;
    }

    public static final class PathDataRevision {
        public static final int SIZE = 16;
        public static final long VOLUME = 0;
        public static final long REVISION = 8;
    }

    public static final class PathDataFrame {
        public static final int SIZE = 56;
        public static final long FRAME = 0;
        public static final long REVISION = 8;
        public static final long TRANSLATION = 16;
        public static final long FORWARD = 28;
        public static final long UP = 40;
        public static final long RESERVED = 52;
    }

    public static final class PathDataPortal {
        public static final int SIZE = 64;
        public static final long FROM = 0;
        public static final long TO = 8;
        public static final long EXIT = 16;
        public static final long ENTRY = 28;
        public static final long TRAVERSAL_COST = 40;
        public static final long RESERVED = 44;
        public static final long USER_DATA = 48;
        public static final long PATH_POINT = 56;
    }

    public static final class PathDataDiscontinuity {
        public static final int SIZE = 32;
        public static final long SOURCE = 0;
        public static final long REFERENCE = 8;
        public static final long ENTRY_PATH_POINT = 16;
        public static final long EXIT_PATH_POINT = 24;
    }

    public static final class PathDataSummary {
        public static final int SIZE = 120;
        public static final long COST = 0;
        public static final long LENGTH = 4;
        public static final long MINIMUM_CLEARANCE = 8;
        public static final long HIERARCHY_LAYER = 12;
        public static final long EXPANDED_NODES = 16;
        public static final long LINE_OF_SIGHT_CHECKS = 24;
        public static final long VOLUME_REVISION = 32;
        public static final long HIERARCHY_EXPANDED_NODES = 40;
        public static final long HIERARCHY_FALLBACK = 48;
        public static final long RESERVED = 52;
        public static final long RAW_POINT_COUNT = 56;
        public static final long FINAL_POINT_COUNT = 64;
        public static final long SHORTCUT_ATTEMPTS = 72;
        public static final long ACCEPTED_SHORTCUTS = 80;
        public static final long SMOOTHING_ATTEMPTS = 88;
        public static final long ACCEPTED_SMOOTH_SEGMENTS = 96;
        public static final long VALIDATION_SAMPLES = 104;
        public static final long REVERTED_TO_RAW_PATH = 112;
    }

    public static final class PathDataSnapshot {
        public static final int SIZE = 104;
        public static final long DOMAIN = 0;
        public static final long SOURCE = 8;
        public static final long REVISION = 16;
        public static final long REFERENCE_FRAME = 24;
        public static final long FRAME_REVISION = 32;
        public static final long BAKED_AGENT_RADIUS = 40;
        public static final long BAKED_AGENT_HEIGHT = 44;
        public static final long BAKED_VERTICAL_RESOLUTION = 48;
        public static final long GEOMETRY = 52;
        public static final long VERTEX_COUNT = 56;
        public static final long VERTICES = 64;
        public static final long TRIANGLE_COUNT = 72;
        public static final long TRIANGLES = 80;
        public static final long CELL_COUNT = 88;
        public static final long CELLS = 96;
    }

    public static final class PathDataSpan {
        public static final int SIZE = 40;
        public static final long SNAPSHOT = 0;
        public static final long FIRST_CELL = 8;
        public static final long CELL_COUNT = 16;
        public static final long FIRST_PATH_POINT = 24;
        public static final long LAST_PATH_POINT = 32;
    }

    public static final class PathData {
        public static final int SIZE = 240;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long SUMMARY = 8;
        public static final long POINT_COUNT = 128;
        public static final long POINTS = 136;
        public static final long SAMPLE_COUNT = 144;
        public static final long SAMPLES = 152;
        public static final long VOLUME_REVISION_COUNT = 160;
        public static final long VOLUME_REVISIONS = 168;
        public static final long FRAME_REVISION_COUNT = 176;
        public static final long FRAME_REVISIONS = 184;
        public static final long PORTAL_COUNT = 192;
        public static final long PORTALS = 200;
        public static final long SPAN_COUNT = 208;
        public static final long SPANS = 216;
        public static final long DISCONTINUITY_COUNT = 224;
        public static final long DISCONTINUITIES = 232;
    }

    public static final class PluginQueryServices {
        public static final int SIZE = 48;
        public static final long CONTEXT = 8;
        public static final long AVAILABLE_FEATURES = 16;
        public static final long EVALUATE_POLICY = 24;
        public static final long EVALUATE_VOXEL = 32;
        public static final long EXPANDED = 40;
    }

    public static final class PlannerSettings {
        public static final int SIZE = 40;
        public static final long DESCRIPTOR = 8;
        public static final long USER_DATA = 16;
        public static final long RETAIN = 24;
        public static final long RELEASE = 32;
    }

    public static final class PluginPlannerDescriptor {
        public static final long QUERY_SERVICES = 40;
        public static final int SIZE = 48;
        public static final long NAME = 8;
        public static final long USER_DATA = 24;
        public static final long PLAN = 32;
    }

    public static final class PluginVolumeView {
        public static final int SIZE = 96;
        public static final long CONTEXT = 8;
        public static final long BOUNDS = 16;
        public static final long DIMENSIONS = 40;
        public static final long VOXEL_SIZE = 52;
        public static final long REVISION = 56;
        public static final long CONTAINS = 64;
        public static final long OCCUPIED = 72;
        public static final long CLEARANCE = 80;
        public static final long VOXEL_CENTER = 88;
    }

    public static final class ProviderSettings {
        public static final int SIZE = 56;
        public static final long DESCRIPTOR = 8;
        public static final long USER_DATA = 16;
        public static final long RETAIN = 24;
        public static final long RELEASE = 32;
        public static final long INSPECT = 40;
        public static final long CAPTURE_CONSTRAINT = 48;
    }

    public static final class PluginProviderDescriptor {
        public static final long QUERY_SERVICES = 128;
        public static final long CHECKED_REVISION = 120;
        public static final int SIZE = 136;
        public static final long NAME = 8;
        public static final long DOMAIN = 24;
        public static final long BOUNDS = 32;
        public static final long USER_DATA = 56;
        public static final long PLAN = 64;
        public static final long QUERY_CAPABILITIES = 72;
        public static final long REVISION = 112;
    }

    public static final class PluginPathRequest {
        public static final long SERVICES = 152;
        public static final long VOLUME = 104;
        public static final int SIZE = 160;
        public static final long START = 8;
        public static final long GOAL = 20;
        public static final long CONTROL = 72;
        public static final long WRITER = 112;
        public static final long CONFIGURATION = 144;
    }

    public static final class PluginQueryConfiguration {
        public static final int SIZE = 224;
        public static final long PATH = 8;
        public static final long SLOPE_WEIGHT = 208;
        public static final long ACTION_WEIGHT = 212;
        public static final long ATTACHED_FEATURES = 216;
    }

    public static final class PluginQueryControl {
        public static final int SIZE = 32;
        public static final long CONTEXT = 8;
        public static final long CANCELLED = 16;
        public static final long REMAINING_TIME_NANOSECONDS = 24;
    }

    public static final class PluginPathWriter {
        public static final int SIZE = 32;
        public static final long CONTEXT = 8;
        public static final long APPEND = 16;
        public static final long SET_SUMMARY = 24;
    }

    public static final class PluginPathSummary {
        public static final int SIZE = 32;
        public static final long COST = 0;
        public static final long EXPANDED_NODES = 8;
        public static final long LINE_OF_SIGHT_CHECKS = 16;
        public static final long MINIMUM_CLEARANCE = 24;
    }

    public static final int POINTER_SIZE = 8;

    private NativeAbi() {}

    public static final class MotionState {
        public static final int SIZE = 76;
        public static final long TRANSFORM = 8;
        public static final long LINEAR_VELOCITY = 44;
        public static final long ANGULAR_VELOCITY = 56;
        public static final long ENGINE_SPEED_RADIANS = 68;
        public static final long GEAR = 72;

        private MotionState() {}
    }

    public static final class MotionControl {
        public static final int SIZE = 36;
        public static final long THROTTLE = 8;
        public static final long BRAKE = 12;
        public static final long STEERING = 16;
        public static final long PITCH = 20;
        public static final long YAW = 24;
        public static final long ROLL = 28;
        public static final long LIFT = 32;

        private MotionControl() {}
    }

    public static final class MotionEnvironment {
        public static final int SIZE = 44;
        public static final long GRAVITY = 8;
        public static final long SURFACE_NORMAL = 20;
        public static final long SURFACE_FRICTION = 32;
        public static final long FLUID_DENSITY = 36;
        public static final long GROUNDED = 40;

        private MotionEnvironment() {}
    }

    public static final class DrivenSettings {
        public static final int SIZE = 120;
        public static final long DRIVER = 8;
        public static final long ENVIRONMENT = 48;
        public static final long PARKING_ENABLED = 92;
        public static final long PARKING_SPEED = 96;
        public static final long PARKING_ANGULAR_SPEED = 100;
        public static final long ACTION_PREDICTION = 104;
        public static final long ACTION_CONTEXT = 112;

        private DrivenSettings() {}
    }

    public static final class DrivenState {
        public static final int SIZE = 180;
        public static final long MOTION = 8;
        public static final long CONTROL = 128;
        public static final long OBSERVED_ACCELERATION = 164;
        public static final long SUPPORT = 176;

        private DrivenState() {}
    }

    public static final class DrivenInput {
        public static final int SIZE = 40;
        public static final long CONTROLLER = 8;
        public static final long MODEL = 16;
        public static final long SETTINGS = 24;
        public static final long OBSERVED = 32;

        private DrivenInput() {}
    }

    public static final class DrivenMovement {
        public static final int SIZE = 328;
        public static final long STATUS = 8;
        public static final long NEXT = 16;
        public static final long MOVEMENT = 200;
        public static final long MODEL_STEPS = 320;

        private DrivenMovement() {}
    }

    public static final class DrivenScheduleInfo {
        public static final int SIZE = 224;
        public static final long PATH_STATUS = 8;
        public static final long STEPS = 16;
        public static final long MODEL_STEPS = 24;
        public static final long POINT_COUNT = 32;
        public static final long TERMINAL = 40;

        private DrivenScheduleInfo() {}
    }

    public static final class PreparedTrafficAgent {
        private PreparedTrafficAgent() {}

        public static final long SIZE = 80;
        public static final long CURRENT = 0;
        public static final long CANDIDATE = 8;
        public static final long CURRENT_STAMPS = 16;
        public static final long CURRENT_STAMP_COUNT = 24;
        public static final long CANDIDATE_STAMPS = 32;
        public static final long CANDIDATE_STAMP_COUNT = 40;
        public static final long MAXIMUM_SPEED = 48;
        public static final long RESERVED = 52;
        public static final long CURRENT_DESTINATION = 56;
        public static final long CANDIDATE_DESTINATION = 68;
    }

    public static final class PreparedReservation {
        public static final int SIZE = 72;
        public static final long BODY = 0;
        public static final long OBSERVED = 32;
        public static final long SCHEDULE = 40;
        public static final long POINTS = 48;
        public static final long POINT_COUNT = 56;
        public static final long CAN_WAIT = 64;
        public static final long RESERVED = 68;

        private PreparedReservation() {}
    }

    public static final class DrivenReservationBody {
        public static final int SIZE = 32;
        public static final long REVISION = 0;
        public static final long IDENTITY = 8;
        public static final long RADIUS = 16;
        public static final long CENTER_OFFSET = 20;

        private DrivenReservationBody() {}
    }

    public static final class ReservedDrivenMovement {
        public static final int SIZE = 376;
        public static final long DRIVEN = 8;
        public static final long RESERVATION = 336;
        public static final long WAITING = 368;

        private ReservedDrivenMovement() {}
    }

    public static final class DrivenReservationAgent {
        public static final int SIZE = 72;
        public static final long INPUT = 0;
        public static final long BODY = 40;

        private DrivenReservationAgent() {}
    }

    public static final class MotionDriverSettings {
        public static final int SIZE = 40;
        public static final long HORIZON = 8;
        public static final long PREDICTION_STEPS = 12;
        public static final long SWEEPS = 16;
        public static final long ORIENTATION_WEIGHT = 24;
        public static final long ANGULAR_VELOCITY_WEIGHT = 32;

        private MotionDriverSettings() {}
    }

    public static final class MotionDriverResult {
        public static final int SIZE = 176;
        public static final long MOTION = 8;
        public static final long CONTROL = 128;
        public static final long MODEL_STEPS = 168;

        private MotionDriverResult() {}
    }

    public static final class MotionStep {
        public static final int SIZE = 120;
        public static final long STATE = 8;
        public static final long LINEAR_ACCELERATION = 84;
        public static final long ANGULAR_ACCELERATION = 96;
        public static final long TRACTION_USAGE = 108;
        public static final long ROLLOVER_RISK = 112;
        public static final long STALLED = 116;

        private MotionStep() {}
    }

    public static final class MotionModelSettings {
        public static final int SIZE = 56;
        public static final long NAME = 8;
        public static final long NAME_SIZE = 16;
        public static final long USER_DATA = 24;
        public static final long STEP = 32;
        public static final long RETAIN = 40;
        public static final long RELEASE = 48;

        private MotionModelSettings() {}
    }

    public static final class GroundVehicleMotionSettings {
        public static final int SIZE = 80;
        public static final long MASS = 8;
        public static final long WHEEL_BASE = 12;
        public static final long TRACK_WIDTH = 16;
        public static final long CENTER_OF_MASS_HEIGHT = 20;
        public static final long WHEEL_RADIUS = 24;
        public static final long MAXIMUM_ENGINE_FORCE = 28;
        public static final long MAXIMUM_BRAKE_FORCE = 32;
        public static final long AERODYNAMIC_DRAG = 36;
        public static final long ROLLING_RESISTANCE = 40;
        public static final long MAXIMUM_STEERING_RADIANS = 44;
        public static final long FINAL_DRIVE_RATIO = 48;
        public static final long IDLE_ENGINE_SPEED = 52;
        public static final long REDLINE_ENGINE_SPEED = 56;
        public static final long GEAR_RATIOS = 64;
        public static final long GEAR_COUNT = 72;

        private GroundVehicleMotionSettings() {}
    }

    public static final class SixDofMotionSettings {
        public static final int SIZE = 64;
        public static final long MASS = 8;
        public static final long INERTIA = 12;
        public static final long MAXIMUM_THRUST = 24;
        public static final long MAXIMUM_LIFT = 28;
        public static final long WING_AREA = 32;
        public static final long LIFT_COEFFICIENT = 36;
        public static final long DRAG_COEFFICIENT = 40;
        public static final long MAXIMUM_CONTROL_TORQUE = 44;
        public static final long STALL_SPEED = 56;
        public static final long GRAVITY_SCALE = 60;

        private SixDofMotionSettings() {}
    }

    public static final class Collision {
        public static final long PREFERRED_ROOM = 40;
        public static final long USER_DATA = 8;
        public static final long STAMP = 16;
        public static final long CONTAINS = 24;
        public static final long PERMITS_SEGMENT = 32;

        private Collision() {}
    }

    public static final class CollisionStamp {
        public static final long DOMAIN = 0;
        public static final long SOURCE = 8;
        public static final long REVISION = 16;

        private CollisionStamp() {}
    }

    public static final class GroundLodLevelRequest {
        public static final long GROUND = 8;
        public static final long STREAMING = 16;
        public static final long OUTPUT_REGION = 24;
        public static final long OUTPUT_UPDATE = 32;

        private GroundLodLevelRequest() {}
    }

    public static final class GroundLodResultInfo {
        public static final long STAGE = 8;
        public static final long RESERVED = 12;
        public static final long FAILED_LEVEL = 16;
        public static final long ATTEMPTED_LEVEL_COUNT = 24;
        public static final long INPUT_TRIANGLE_COUNT = 32;

        private GroundLodResultInfo() {}
    }

    public static final class Size {
        public static final int STRUCTURE_HEADER = 8;
        public static final int VEC3 = 12;
        public static final int INT3 = 12;
        public static final int AABB = 24;
        public static final int TRIANGLE = 36;
        public static final int PATH_POINT = 44;
        public static final int NATIVE_API = 4440;
        public static final int GROUND_LOD_LEVEL_REQUEST = 40;
        public static final int GROUND_LOD_RESULT_INFO = 40;
        public static final int TRAJECTORY_CONSTRAINT = 48;
        public static final int TRAJECTORY_CONSTRAINT_STAMP = 24;
        public static final int CORRIDOR_INFO = 120;
        public static final int CORRIDOR_CELL = 56;
        public static final int CORRIDOR_TRIANGLE = 24;
        public static final int MOTION_PLAN_SEGMENT_INFO = 48;
        public static final int ACTION_POLICY = 32;
        public static final int ACTION_INFO = 48;
        public static final int MOTION_PLAN_ACTION_INFO = 176;
        public static final int MOTION_PLAN_DIAGNOSTICS = 40;
        public static final int VERSION_INFO = 48;
        public static final int ERROR_INFO = 268;
        public static final int VOLUME_CONFIG = 72;
        public static final int AGENT_PROFILE = 72;
        public static final int PATH_QUERY = 200;
        public static final int PATH_POINT_INFO = 52;
        public static final int PATH_INFO = 48;
        public static final int WORLD_CONFIG = 8;
        public static final int SNAPSHOT_INFO = 24;
        public static final int SCHEDULER_CONFIG = 32;
        public static final int SCHEDULER_STATS = 88;
        public static final int ASYNC_QUERY = 248;
        public static final int TRAJECTORY_CONFIG = 40;
        public static final int TRAJECTORY_INFO = 40;
        public static final int TRAJECTORY_SAMPLE = 64;
        public static final int MOTION_PLAN_CONFIG = 112;
        public static final int CONTROLLER_CONFIG = 168;
        public static final int MOVEMENT_PROGRESS = 32;
        public static final int MOVEMENT_STATE = 72;
        public static final int MOVEMENT_COMMAND = 120;
        public static final int GROUND_SETTINGS = 160;
        public static final int GROUND_STREAMING_SETTINGS = 80;
        public static final int GROUND_STREAMING_UPDATE = 96;
        public static final int GROUND_STREAMING_STATE = 48;
        public static final int GROUND_INFO = 152;
        public static final int GROUND_DEBUG_INFO = 104;
        public static final int GROUND_DEBUG_TILE = 64;
        public static final int GROUND_DEBUG_POLYGON = 104;
        public static final int GROUND_DEBUG_LINK = 48;
        public static final int ENGINE_HANDLE = 8;
        public static final int ENGINE_CREATE_INFO = 80;
        public static final int SURFACE_SETTINGS = 40;
        public static final int ENGINE_REGION_INFO = 48;
        public static final int ENGINE_START_INFO = 24;
        public static final int ENGINE_FRAME = 224;
        public static final int NAVIGATION_CONNECTION = 152;
        public static final int ENGINE_RUNTIME_STATS = 120;
        public static final int TEMPORARY_OBSTACLE_OBSERVATION = 56;

        private Size() {}
    }

    public static final class StructureHeader {
        public static final long SIZE = 0;
        public static final long VERSION = 4;

        private StructureHeader() {}
    }

    public static final class Vec3 {
        public static final long X = 0;
        public static final long Y = 4;
        public static final long Z = 8;

        private Vec3() {}
    }

    public static final class Int3 {
        public static final long X = 0;
        public static final long Y = 4;
        public static final long Z = 8;

        private Int3() {}
    }

    public static final class Aabb {
        public static final long MIN = 0;
        public static final long MAX = 12;

        private Aabb() {}
    }

    public static final class Triangle {
        public static final long A = 0;
        public static final long B = 12;
        public static final long C = 24;

        private Triangle() {}
    }

    public static final class AvoidanceShape {
        public static final long SIZE = 56;
        public static final long TYPE = 8;
        public static final long RADIUS = 12;
        public static final long HALF_HEIGHT = 16;
        public static final long HALF_EXTENTS = 20;
        public static final long FORWARD = 32;
        public static final long UP = 44;

        private AvoidanceShape() {}
    }

    public static final class OrcaSettings {
        public static final int SIZE = 40;
        public static final long TIME_STEP = 8;
        public static final long NEIGHBOUR_DISTANCE = 12;
        public static final long MAXIMUM_NEIGHBOURS = 16;
        public static final long TIME_HORIZON = 24;
        public static final long DEFAULT_RADIUS = 28;
        public static final long DEFAULT_MAXIMUM_SPEED = 32;

        private OrcaSettings() {}
    }

    public static final class OrcaAgentSettings {
        public static final long SIZE = 112;
        public static final long VELOCITY_PLANE_NORMAL = 96;
        public static final long SHAPE = 8;
        public static final long NEIGHBOUR_DISTANCE = 64;
        public static final long TIME_HORIZON = 68;
        public static final long MAXIMUM_SPEED = 72;
        public static final long VELOCITY = 76;
        public static final long MAXIMUM_NEIGHBOURS = 88;

        private OrcaAgentSettings() {}
    }

    public static final class ContextPairParameters {
        public static final long SIZE = 32;
        public static final long AVOIDANCE_WEIGHT = 8;
        public static final long REPULSION_WEIGHT = 12;
        public static final long COHESION_WEIGHT = 16;
        public static final long REPULSION_DISTANCE = 20;
        public static final long COHESION_DISTANCE = 24;
        public static final long IGNORE = 28;

        private ContextPairParameters() {}
    }

    public static final class ContextSteeringSettings {
        public static final long SIZE = 80;
        public static final long TIME_STEP = 8;
        public static final long PREDICTION_TIME = 12;
        public static final long WALL_PADDING = 16;
        public static final long PATH_WEIGHT = 20;
        public static final long VELOCITY_CONTINUITY_WEIGHT = 24;
        public static final long STUCK_SPEED_THRESHOLD = 28;
        public static final long STUCK_DURATION = 32;
        public static final long RECOVERY_DURATION = 36;
        public static final long MAXIMUM_NEIGHBOURS = 40;
        public static final long DEFAULT_PAIR = 48;

        private ContextSteeringSettings() {}
    }

    public static final class ContextAgentSettings {
        public static final long SIZE = 88;
        public static final long SHAPE = 8;
        public static final long MAXIMUM_SPEED = 64;
        public static final long MAXIMUM_ACCELERATION = 68;
        public static final long PRIORITY = 72;
        public static final long EXTERNALLY_CONTROLLED = 76;
        public static final long GROUP = 80;

        private ContextAgentSettings() {}
    }

    public static final class AvoidanceAgentState {
        public static final long SIZE = 52;
        public static final long POSITION = 8;
        public static final long VELOCITY = 20;
        public static final long PREFERRED_VELOCITY = 32;
        public static final long STUCK_TIME = 44;
        public static final long RECOVERING = 48;

        private AvoidanceAgentState() {}
    }

    public static final class SteeringIntent {
        public static final int SIZE = 80;
        public static final long MODE = 8;
        public static final long TARGET = 12;
        public static final long TARGET_VELOCITY = 24;
        public static final long UP = 36;
        public static final long MAXIMUM_SPEED = 48;
        public static final long STOPPING_DISTANCE = 52;
        public static final long SLOWING_DISTANCE = 56;
        public static final long SAFE_DISTANCE = 60;
        public static final long PREDICTION_SECONDS = 64;
        public static final long ORBIT_RADIUS = 68;
        public static final long RESPONSE_SECONDS = 72;
        public static final long CLOCKWISE = 76;

        private SteeringIntent() {}
    }

    public static final class SteeringObservation {
        public static final int SIZE = 44;
        public static final long POSITION = 8;
        public static final long VELOCITY = 20;
        public static final long FORWARD = 32;

        private SteeringObservation() {}
    }

    public static final class QueryPolicyContext {
        public static final int SIZE = 96;
        public static final long DOMAIN = 8;
        public static final long SOURCE = 16;
        public static final long REVISION = 24;
        public static final long REFERENCE_FRAME = 32;
        public static final long FRAME_REVISION = 40;
        public static final long FROM = 48;
        public static final long TO = 60;
        public static final long FROM_REFERENCE = 72;
        public static final long TO_REFERENCE = 80;
        public static final long OPERATION = 88;
        public static final long DEFAULT_VALUE = 92;

        private QueryPolicyContext() {}
    }

    public static final class QueryPolicySettings {
        public static final int SIZE = 48;
        public static final long OPERATIONS = 8;
        public static final long RESERVED = 12;
        public static final long USER_DATA = 16;
        public static final long EVALUATE = 24;
        public static final long RETAIN = 32;
        public static final long RELEASE = 40;

        private QueryPolicySettings() {}
    }

    public static final class QueryCapabilities {
        public static final int SIZE = 40;
        public static final long NATIVE_ALGORITHMS = 8;
        public static final long ADAPTED_ALGORITHMS = 12;
        public static final long SUPPORTED_FEATURES = 16;
        public static final long ADAPTED_FEATURES = 24;
        public static final long UNAVAILABLE_FEATURES = 32;

        private QueryCapabilities() {}
    }

    public static final class InspectionSettings {
        public static final int SIZE = 40;
        public static final int LAYERS = 8;
        public static final int RESERVED = 12;
        public static final int MAXIMUM_PRIMITIVES = 16;

        public static final int MAXIMUM_WORK_ITEMS = 24;
        public static final int MAXIMUM_SCRATCH_BYTES = 32;

        private InspectionSettings() {}
    }

    public static final class InspectionInfo {
        public static final int SIZE = 80;
        public static final int STATUS = 8;
        public static final int SUPPORTED_LAYERS = 12;
        public static final int AVAILABLE_LAYERS = 16;
        public static final int TRUNCATED_LAYERS = 20;
        public static final int DOMAIN = 24;
        public static final int SOURCE = 32;
        public static final int REVISION = 40;
        public static final int REFERENCE_FRAME = 48;
        public static final int FRAME_REVISION = 56;
        public static final int PRIMITIVE_COUNT = 64;

        public static final int WORK_ITEMS = 72;

        private InspectionInfo() {}
    }

    public static final class InspectionPrimitive {
        public static final int SIZE = 136;
        public static final int KIND = 8;
        public static final int LAYER = 12;
        public static final int REFERENCE = 16;
        public static final int SOURCE = 24;
        public static final int REGION = 32;
        public static final int RESERVED = 36;
        public static final int POINTS = 40;

        private InspectionPrimitive() {}
    }

    public static final class PathBatchSettings {
        public static final int SIZE = 32;
        public static final long MAXIMUM_QUERIES = 8;
        public static final long MAXIMUM_RESULT_BYTES = 16;
        public static final long WORKER_COUNT = 24;

        private PathBatchSettings() {}
    }

    public static final class NavigationResidencySettings {
        private NavigationResidencySettings() {}

        public static final int SIZE = 24;
        public static final long PREDICTION_SECONDS = 8;
        public static final long RETENTION_DISTANCE = 12;
        public static final long REBUILD_COST_WEIGHT = 16;
        public static final long EVICT_UNDER_PRESSURE = 20;
    }

    public static final class NavigationResidencyHint {
        private NavigationResidencyHint() {}

        public static final int SIZE = 16;
        public static final long REBUILD_COST_MS = 8;
        public static final long PINNED = 12;
    }

    public static final class ActionTrajectoryCallbacks {
        private ActionTrajectoryCallbacks() {}

        public static final int SIZE = 48;
        public static final long DURATION = 8, USER_DATA = 16, SAMPLE = 24, RETAIN = 32, RELEASE = 40;
    }

    public static final class ExecutionControl {
        private ExecutionControl() {}

        public static final int SIZE = 32;
        public static final long MEMORY_BUDGET = 8;
        public static final long CANCELLATION = 16;
        public static final long MAXIMUM_SECONDS = 24;
    }

    public static final class MovingFormationStepInfo {
        private MovingFormationStepInfo() {}

        public static final int SIZE = 48;
        public static final long STATUS = 8;
        public static final long FAILURE = 12;
        public static final long NEXT_POINT = 16;
        public static final long SECONDS = 24;
        public static final long COMPLETED = 32;
        public static final long RESERVED = 36;
        public static final long OUTPUT_COUNT = 40;
    }

    public static final class AvoidanceMotionIntent {
        private AvoidanceMotionIntent() {}

        public static final int SIZE = 32;
        public static final long AGENT = 8;
        public static final long CONTROLLER = 16;
        public static final long REVISION = 24;
    }

    public static final class AvoidanceIntentSettings {
        private AvoidanceIntentSettings() {}

        public static final int SIZE = 56;
        public static final long MAXIMUM_AGENTS = 8;
        public static final long MAXIMUM_FORECAST_STEPS = 16;
        public static final long MAXIMUM_PAIR_CHECKS = 24;
        public static final long MAXIMUM_BYTES = 32;
        public static final long RETRY_STEPS = 40;
        public static final long EXECUTION = 48;
    }

    public static final class AvoidanceIntentInfo {
        private AvoidanceIntentInfo() {}

        public static final int SIZE = 96;
        public static final long ADMISSION = 8;
        public static final long STATUS = 12;
        public static final long FORECAST_STATUS = 16;
        public static final long REACTIVE_STATUS = 20;
        public static final long AGENT = 24;
        public static final long OTHER_AGENT = 32;
        public static final long REACTIVE_AGENT = 40;
        public static final long FORECAST_STEPS = 48;
        public static final long PAIR_CHECKS = 56;
        public static final long RETAINED_BYTES = 64;
        public static final long CONFLICT_SECONDS = 72;
        public static final long REACTIVE_ITERATIONS = 80;
        public static final long REUSED_REFUSAL = 88;
        public static final long RESERVED = 92;
    }

    public static final class AvoidanceMotionSettings {
        private AvoidanceMotionSettings() {}

        public static final int SIZE = 48;
        public static final long ALGORITHM = 8;
        public static final long RESERVED = 12;
        public static final long MAXIMUM_ITERATIONS = 16;
        public static final long TERRAIN = 24;
        public static final long CLEARANCE_RADIUS = 32;
        public static final long CENTER_OFFSET = 36;
    }

    public static final class AvoidanceStepInfo {
        private AvoidanceStepInfo() {}

        public static final int SIZE = 32;
        public static final long STATUS = 8;
        public static final long RESERVED = 12;
        public static final long AGENT = 16;
        public static final long ITERATIONS = 24;
    }

    public static final class MovingFormationSettings {
        public static final int SIZE = 120;
        public static final long MODE = 8,
                FORMATION = 16,
                SCHEDULE = 24,
                MAXIMUM_PROBE_DISTANCE = 32,
                PROBE_RESOLUTION = 36,
                LOOK_AHEAD_DISTANCE = 40,
                MAXIMUM_FRAMES = 48,
                MAXIMUM_CHECKS = 56;
        public static final long EXECUTION_MODE = 64;
        public static final long RESERVED3 = 68;
        public static final long FITTING = 72;
        public static final long SMOOTHING = 80;
        public static final long MAXIMUM_RETIMING_PASSES = 88;
        public static final long RETIMING_SCALE = 96;
        public static final long RESERVED4 = 100;
        public static final long RESERVATION_OFFSETS = 104;

        private MovingFormationSettings() {}

        public static final long EXECUTION = 112;
    }

    public static final class MovingFormationAgent {
        public static final int SIZE = 40;
        public static final long ID = 0,
                PROFILE = 8,
                OBSERVED = 16,
                TERRAIN = 24,
                CLEARANCE_RADIUS = 32,
                RESERVATION_RADIUS = 36;

        private MovingFormationAgent() {}
    }

    public static final class MovingFormationInfo {
        public static final int SIZE = 120;
        public static final long STATUS = 8,
                FAILURE = 12,
                CHECKS = 16,
                STEPS = 24,
                LEGS = 32,
                FAILED_AGENT = 40,
                FAILED_FRAME = 48,
                FRAME_COUNT = 56,
                TRACK_COUNT = 64,
                ADMISSION = 72,
                RESTORATION_ATTEMPTED = 104,
                RESTORATION_STATUS = 108,
                RESTORATION_FAILURE = 112,
                RESERVED = 116;

        private MovingFormationInfo() {}
    }

    public static final class MovingFormationFrame {
        public static final int SIZE = 72;
        public static final long FRAME = 0,
                MEASURED_WIDTH = 36,
                SELECTED_WIDTH = 40,
                SHAPE = 44,
                NARROWED = 48,
                COLUMNS = 56,
                SECONDS = 64;

        private MovingFormationFrame() {}
    }

    public static final class MovingFormationTrack {
        public static final int SIZE = 24;
        public static final long AGENT = 0, POINT_COUNT = 8, RADIUS = 16;

        private MovingFormationTrack() {}
    }

    public static final class PreparedReservationCatalog {
        public static final int SIZE = 24;
        public static final long ROUTES = 0, ROUTE_COUNT = 8, DESTINATION = 16;

        private PreparedReservationCatalog() {}
    }

    public static final class ReservationCatalogDestination {
        public static final int SIZE = 16;
        public static final long POSITION = 0, TOLERANCE = 12;

        private ReservationCatalogDestination() {}
    }

    public static final class ReservationRouteCatalogSettings {
        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0, STRUCT_VERSION = 4;
        public static final long ALGORITHM = 8, EXCLUSION_RADIUS = 12, MAXIMUM_ROUTES = 16, MAXIMUM_BYTES = 24;

        private ReservationRouteCatalogSettings() {}
    }

    public static final class ReservationCatalogBuffer {
        public static final int SIZE = 104;
        public static final long STRUCT_SIZE = 0, STRUCT_VERSION = 4;
        public static final long RECOVERY = 8,
                SELECTED_ROUTES = 16,
                SELECTED_CAPACITY = 24,
                SELECTED_COUNT = 32,
                HIGH_LEVEL_ADMISSIONS = 40,
                EXPANSIONS = 48,
                CONFLICT_WITNESSES = 56,
                PEAK_ADMITTED_BYTES = 64,
                TOTAL_ARRIVAL_SECONDS = 72,
                FINE_QUERIES = 80,
                PREPARED_ROUTES = 88,
                PEAK_RETAINED_PREPARATION_BYTES = 96;

        private ReservationCatalogBuffer() {}
    }

    public static final class Api {
        public static final long RESERVATIONS_PREVIEW_CATALOG = 4232;
        public static final long RESERVATIONS_PUBLISH_CATALOG = 4240;
        public static final long ENGINE_REPLAN_CATALOG = 4248;
        public static final long ENGINE_NAVIGATE_CATALOG = 4256;
        public static final long CANCELLATION_CREATE = 4264;
        public static final long CANCELLATION_CANCEL = 4272;
        public static final long CANCELLATION_DESTROY = 4280;
        public static final long MOVING_FORMATION_STEP = 4288;
        public static final long TRAJECTORY_SAMPLE_SPAN = 4296;
        public static final long ENGINE_PREPARE_MOVING_FORMATION = 4304;
        public static final long ENGINE_UPDATE_MOVING_FORMATION = 4312;
        public static final long AVOIDANCE_OBSERVE_MOTION = 4320;
        public static final long AVOIDANCE_UPDATE_MOTION = 4328;
        public static final long AVOIDANCE_CLEAR_MOTION = 4336;
        public static final long AVOIDANCE_LAST_STEP = 4344;
        public static final long AVOIDANCE_MOTION_STATE = 4352;
        public static final long TRAFFIC_COMPARE_FORECASTS = 4360;
        public static final long AVOIDANCE_STEP_INTENTS = 4368;
        public static final long AVOIDANCE_CAPTURE_INTENTS = 4376;
        public static final long PREPARED_AVOIDANCE_INTENTS_EXECUTE = 4384;
        public static final long PREPARED_AVOIDANCE_INTENTS_INFO = 4392;
        public static final long PREPARED_AVOIDANCE_INTENTS_DESTROY = 4400;
        public static final long AVOIDANCE_RETAIN_PREPARED_INTENTS = 4408;
        public static final long AVOIDANCE_ADMIT_PREPARED_INTENTS = 4416;
        public static final long AVOIDANCE_BEGIN_INTENT_STEP = 4424;
        public static final long AVOIDANCE_FINISH_INTENT_STEP = 4432;

        public static final long RESERVATIONS_PREVIEW_CBS = 4208;
        public static final long COMPUTE_CAPABILITIES = 4216;
        public static final long MOVING_FORMATION_COPY_OFFSETS = 4224;
        public static final long MOVING_FORMATION_BUILD = 4160;
        public static final long MOVING_FORMATION_DESTROY = 4168;
        public static final long MOVING_FORMATION_INFO = 4176;
        public static final long MOVING_FORMATION_COPY_FRAMES = 4184;
        public static final long MOVING_FORMATION_COPY_TRACKS = 4192;
        public static final long MOVING_FORMATION_COPY_POINTS = 4200;

        public static final long ACTION_TRAJECTORY_CUSTOM = 3872;
        public static final long ACTION_TRAJECTORY_ADVANCE = 3880;
        public static final long ENGINE_CAPTURE_PLAYBACK = 3904;
        public static final long PLAYBACK_DESTROY = 3912;
        public static final long PLAYBACK_UPDATE = 3920;
        public static final long PLAYBACK_STATUS = 3928;
        public static final long PLAYBACK_CAPTURE_ACTION = 3936;
        public static final long PLAYBACK_COMPLETE_ACTION = 3944;
        public static final long PLAYBACK_MOTION_PLAN = 3952;
        public static final long RESERVATIONS_PUBLISH_PREPARED = 3960;
        public static final long ENGINE_UPDATE_ACTION = 3968;
        public static final long RESERVATIONS_COMPARE_PREPARED = 4056;
        public static final long ENGINE_SET_BRAKING = 4064;
        public static final long PROVIDER_ROUTES_CREATE = 4072;
        public static final long PROVIDER_ROUTES_DESTROY = 4080;
        public static final long PROVIDER_ROUTES_FIND = 4088;
        public static final long PROVIDER_ROUTES_FIELD = 4096;
        public static final long PROVIDER_ROUTES_INFO = 4104;
        public static final long PROVIDER_ROUTES_CLEAR = 4112;
        public static final long DOMAIN_ROUTES_PROVIDER_INFO = 4120;
        public static final long PROVIDER_ROUTES_SOURCE = 4128;
        public static final long PROVIDER_ROUTES_COPY = 4136;
        public static final long FLOW_COPY_POSITIONS = 4144;
        public static final long FORMATION_NEXT = 4152;

        public static final long ENGINE_TRAFFIC_PLAYBACK = 4048;
        public static final long ENGINE_FORMATION_PLAYBACK = 4040;
        public static final long ENGINE_REPLAN_PLAYBACK = 4032;
        public static final long ENGINE_RECOVER_PLAYBACK = 4024;
        public static final long PLAYBACK_SCHEDULE = 4016;
        public static final long DOMAIN_ROUTES_CREATE = 3976;
        public static final long DOMAIN_ROUTES_DESTROY = 3984;
        public static final long DOMAIN_ROUTES_CLEAR = 3992;
        public static final long DOMAIN_ROUTES_INFO = 4000;
        public static final long ENGINE_SET_DOMAIN_ROUTES = 4008;

        public static final long ACTION_TRAJECTORY_RESERVED_STEP = 3896;
        public static final long ACTION_TRAJECTORY_SCHEDULE = 3888;
        public static final long DRIVEN_RECOVER = 3784;
        public static final long ENGINE_MODEL_RECOVER_RESERVATIONS = 3792;
        public static final long ENGINE_MODEL_REPLAN_RESERVATIONS = 3800;
        public static final long ENGINE_MODEL_NAVIGATE_RESERVATIONS = 3808;
        public static final long ENGINE_MODEL_NAVIGATE_FORMATION = 3816;
        public static final long ENGINE_MODEL_RECONSIDER_RESERVATIONS = 3824;
        public static final long ENGINE_DRIVEN_STEP = 3832;
        public static final long ENGINE_DRIVEN_SCHEDULE = 3840;
        public static final long ACTION_TRAJECTORY_CREATE = 3848;
        public static final long ACTION_TRAJECTORY_DESTROY = 3856;
        public static final long ACTION_TRAJECTORY_SAMPLE = 3864;
        public static final long DRIVEN_RESERVED_STEP = 3776;
        public static final long DRIVEN_SCHEDULE = 3768;
        public static final long DRIVEN_STEP = 3760;
        public static final long MAPF_COPY_STEPS = 3488;
        public static final long FORMATION_CREATE = 3496;
        public static final long FORMATION_DESTROY = 3504;
        public static final long FORMATION_FRAME = 3512;
        public static final long FORMATION_ADD = 3520;
        public static final long FORMATION_SLOTS = 3528;
        public static final long FORMATION_COSTS = 3536;
        public static final long FORMATION_EXECUTE = 3544;
        public static final long FORMATION_CANCEL = 3552;
        public static final long FORMATION_INFO = 3560;
        public static final long FORMATION_COPY_ASSIGNMENTS = 3568;
        public static final long ENGINE_SET_CONGESTION = 3576;
        public static final long ENGINE_AGENT_CREATE_CONFIGURED = 3584;
        public static final long CONGESTION_COLLECT = 3592;
        public static final long ENGINE_COLLECT_CONGESTION = 3600;
        public static final long RESERVATIONS_RESERVE_ALL = 3608;
        public static final long RESERVATIONS_SAMPLE = 3616;
        public static final long RESERVATIONS_CHECK_STEP = 3624;
        public static final long ENGINE_SET_RESERVATION_EXECUTION = 3632;
        public static final long ENGINE_RESERVATION_EXECUTION_STATUS = 3640;
        public static final long ENGINE_RESERVATION_TRAJECTORY = 3648;
        public static final long ENGINE_RECOVER_RESERVATIONS = 3656;
        public static final long MOVEMENT_SET_BRAKING = 3664;
        public static final long MOVEMENT_GET_BRAKING = 3672;
        public static final long ENGINE_REPLAN_RESERVATIONS = 3680;
        public static final long ENGINE_NAVIGATE_RESERVATIONS = 3688;
        public static final long ENGINE_NAVIGATE_FORMATION = 3696;
        public static final long ENGINE_SET_TRAFFIC = 3704;
        public static final long ENGINE_GET_TRAFFIC = 3712;
        public static final long FORMATION_LAYOUT = 3720;
        public static final long ENGINE_RECONSIDER_RESERVATIONS = 3728;
        public static final long MOVEMENT_SNAPSHOT = 3736;
        public static final long MOVEMENT_SET_MOTION_PLAN = 3744;
        public static final long MOTION_MODEL_DRIVE = 3752;
        public static final long MAPF_CREATE = 3424;
        public static final long MAPF_DESTROY = 3432;
        public static final long MAPF_ADD = 3440;
        public static final long MAPF_EXECUTE = 3448;
        public static final long MAPF_CANCEL = 3456;
        public static final long MAPF_INFO = 3464;
        public static final long MAPF_ROUTE_INFO = 3472;
        public static final long MAPF_COPY_POINTS = 3480;

        public static final long INCREMENTAL_CREATE = 3352;
        public static final long INCREMENTAL_DESTROY = 3360;
        public static final long INCREMENTAL_REFRESH = 3368;
        public static final long INCREMENTAL_FIND = 3376;
        public static final long INCREMENTAL_FLOW = 3384;
        public static final long INCREMENTAL_INFO = 3392;
        public static final long FLOW_DESTROY = 3400;
        public static final long FLOW_INFO = 3408;
        public static final long FLOW_COPY_ENTRIES = 3416;

        public static final long STREAMING_RESIDENCY = 3192;
        public static final long STREAMING_RESIDENCY_HINT = 3200;
        public static final long STREAMING_INVOKER_VELOCITY = 3208;
        public static final long SURFACE_STREAMING_RESIDENCY = 3216;
        public static final long SURFACE_STREAMING_RESIDENCY_HINT = 3224;
        public static final long SURFACE_STREAMING_INVOKER_VELOCITY = 3232;

        public static final long BATCH_CREATE = 3128;
        public static final long BATCH_ADD = 3136;
        public static final long BATCH_EXECUTE = 3144;
        public static final long BATCH_CANCEL = 3152;
        public static final long BATCH_COUNT = 3160;
        public static final long BATCH_RESULT = 3168;
        public static final long BATCH_DESTROY = 3176;
        public static final long GROUND_CAPTURE_PROVIDER = 3184;
        public static final long VOLUME_SPATIAL_QUERIES = 2656;
        public static final long PROVIDER_SPATIAL_QUERIES = 2664;
        public static final long SPATIAL_DESTROY = 2672;
        public static final long SPATIAL_NAVIGABLE = 2680;
        public static final long SPATIAL_NAVIGABLE_BATCH = 2688;
        public static final long SPATIAL_PROJECT = 2696;
        public static final long SPATIAL_PROJECT_BATCH = 2704;
        public static final long SPATIAL_RANDOM = 2712;
        public static final long SPATIAL_TRACE = 2720;
        public static final long SPATIAL_TRACE_MANY = 2728;
        public static final long RAYCAST_DESTROY = 2736;
        public static final long RAYCAST_INFO = 2744;
        public static final long RAYCAST_TRAVERSAL = 2752;
        public static final long SPATIAL_CONE = 2760;
        public static final long SPATIAL_CONE_MANY = 2768;
        public static final long CONE_DESTROY = 2776;
        public static final long CONE_INFO = 2784;
        public static final long CONE_VOXELS = 2792;
        public static final long SPATIAL_PATH_LENGTH = 2800;
        public static final long SPATIAL_PATH_LENGTHS = 2808;
        public static final long SPATIAL_RANDOM_REACHABLE = 2816;
        public static final long PATH_SAMPLE = 2824;
        public static final long PATH_SAMPLES_DESTROY = 2832;
        public static final long PATH_SAMPLES_COUNT = 2840;
        public static final long PATH_SAMPLES_COPY = 2848;
        public static final long TACTICAL_CREATE = 2856;
        public static final long TACTICAL_DESTROY = 2864;
        public static final long TACTICAL_INFO = 2872;
        public static final long TACTICAL_MESSAGE = 2880;
        public static final long TACTICAL_REGION = 2888;
        public static final long TACTICAL_REGION_INDICES = 2896;
        public static final long TACTICAL_FIND_BEST = 2904;
        public static final long TRACKER_CREATE = 2912;
        public static final long TRACKER_DESTROY = 2920;
        public static final long TRACKER_UPDATE = 2928;
        public static final long TRACKER_INFO = 2936;
        public static final long TRACKER_RESET = 2944;
        public static final long NAVIGATOR_CREATE = 2952;
        public static final long NAVIGATOR_DESTROY = 2960;
        public static final long NAVIGATOR_REQUEST = 2968;
        public static final long NAVIGATOR_UPDATE_TARGET = 2976;
        public static final long NAVIGATOR_APPEND_DESTINATION = 2984;
        public static final long NAVIGATOR_LOOK_TARGET = 2992;
        public static final long NAVIGATOR_STOP = 3000;
        public static final long NAVIGATOR_CANCEL = 3008;
        public static final long NAVIGATOR_RESET = 3016;
        public static final long NAVIGATOR_UPDATE = 3024;
        public static final long NAVIGATOR_INFO = 3032;
        public static final long NAVIGATOR_DRAIN_EVENTS = 3040;
        public static final long NAVIGATOR_EVENTS_DESTROY = 3048;
        public static final long NAVIGATOR_EVENTS_COUNT = 3056;
        public static final long NAVIGATOR_EVENT = 3064;
        public static final long NAVIGATOR_EVENT_MESSAGE = 3072;
        public static final long INSPECTION_CREATE = 3080;
        public static final long CONSTRAINT_CREATE = 3088;
        public static final long CONSTRAINT_RETAIN = 3096;
        public static final long SPATIAL_EVALUATE_SEGMENT = 3104;
        public static final long SPATIAL_VALIDATE_PATH = 3112;
        public static final long SPATIAL_PROCESS_PATH = 3120;
        public static final long SEMANTIC_CREATE = 2544;
        public static final long SEMANTIC_DESTROY = 2552;
        public static final long SEMANTIC_PUT = 2560;
        public static final long SEMANTIC_REMOVE = 2568;
        public static final long SEMANTIC_CLEAR = 2576;
        public static final long SEMANTIC_REVISION = 2584;
        public static final long SEMANTIC_SNAPSHOT = 2592;
        public static final long SEMANTIC_SNAPSHOT_DESTROY = 2600;
        public static final long SEMANTIC_SNAPSHOT_INFO = 2608;
        public static final long SEMANTIC_SNAPSHOT_AREA = 2616;
        public static final long SEMANTIC_SNAPSHOT_FIND = 2624;
        public static final long SEMANTIC_SNAPSHOT_RESOLVE = 2632;
        public static final long SEMANTIC_SNAPSHOT_ANNOTATE = 2640;
        public static final long SEMANTIC_SNAPSHOT_POLICY = 2648;
        public static final long VOLUME_REPAIR = 2504;
        public static final long REPLAN_DESTROY = 2512;
        public static final long REPLAN_INFO = 2520;
        public static final long REPLAN_PATH = 2528;
        public static final long REPLAN_MESSAGE = 2536;

        public static final long CONSTRAINT_CALLBACKS = 2496;
        public static final long PROVIDER_INFO = 2384;
        public static final long PROVIDER_QUERY_CAPABILITIES = 2392;
        public static final long PROVIDER_INSPECT = 2400;
        public static final long PROVIDER_CAPTURE_CONSTRAINT = 2408;
        public static final long CONSTRAINT_DESTROY = 2416;
        public static final long CONSTRAINT_STAMP = 2424;
        public static final long CONSTRAINT_CONTAINS = 2432;
        public static final long CONSTRAINT_PERMITS_SEGMENT = 2440;
        public static final long CONSTRAINT_PREFERRED_ROOM = 2448;
        public static final long PROVIDER_ESTIMATE = 2456;
        public static final long ESTIMATE_DESTROY = 2464;
        public static final long ESTIMATE_INFO = 2472;
        public static final long ESTIMATE_PATH = 2480;
        public static final long ESTIMATE_MESSAGE = 2488;

        public static final long RETAINED_BUDGET_CREATE = 2304;
        public static final long RETAINED_BUDGET_DESTROY = 2312;
        public static final long RETAINED_BUDGET_INFO = 2320;
        public static final long OCCLUSION_CREATE = 2328;
        public static final long OCCLUSION_DESTROY = 2336;
        public static final long OCCLUSION_UPDATE = 2344;
        public static final long OCCLUSION_UPDATE_SHAPE = 2352;
        public static final long OCCLUSION_CLEAR = 2360;
        public static final long OCCLUSION_INFO = 2368;
        public static final long OCCLUSION_COPY_VOXELS = 2376;

        public static final long MODIFIERS_CREATE = 2176;
        public static final long MODIFIERS_DESTROY = 2184;
        public static final long MODIFIERS_ADD = 2192;
        public static final long MODIFIERS_UPDATE = 2200;
        public static final long MODIFIERS_REMOVE = 2208;
        public static final long MODIFIERS_CLEAR = 2216;
        public static final long MODIFIERS_REVISION = 2224;
        public static final long MODIFIERS_PATH_AFFECTED = 2232;
        public static final long MODIFIERS_SNAPSHOT = 2240;
        public static final long MODIFIER_SNAPSHOT_DESTROY = 2248;
        public static final long MODIFIER_SNAPSHOT_INFO = 2256;
        public static final long MODIFIER_SNAPSHOT_VOLUME = 2264;
        public static final long MODIFIER_SNAPSHOT_SAMPLE = 2272;
        public static final long MODIFIER_SNAPSHOT_POLICY = 2280;
        public static final long QUERY_POLICY_RETAIN = 2288;
        public static final long QUERY_POLICY_EVALUATE = 2296;

        public static final long STREAMING_ROUTE = 1856;
        public static final long CONNECTIVITY_CREATE = 1864;
        public static final long CONNECTIVITY_DESTROY = 1872;
        public static final long CONNECTIVITY_REBUILD = 1880;
        public static final long CONNECTIVITY_CLEAR = 1888;
        public static final long CONNECTIVITY_GET_INFO = 1896;
        public static final long CONNECTIVITY_COPY_NODES = 1904;
        public static final long CONNECTIVITY_COPY_PORTALS = 1912;
        public static final long CONNECTIVITY_ROUTE_NODES = 1920;
        public static final long CONNECTIVITY_ROUTE_POINTS = 1928;
        public static final long COARSE_ROUTE_DESTROY = 1936;
        public static final long COARSE_ROUTE_GET_INFO = 1944;
        public static final long COARSE_ROUTE_COPY_NODES = 1952;
        public static final long COARSE_ROUTE_COPY_PORTALS = 1960;
        public static final long SURFACE_STREAMING_CREATE = 1968;
        public static final long SURFACE_STREAMING_DESTROY = 1976;
        public static final long SURFACE_STREAMING_REGISTER = 1984;
        public static final long SURFACE_STREAMING_UNREGISTER = 1992;
        public static final long SURFACE_STREAMING_ADD_INVOKER = 2000;
        public static final long SURFACE_STREAMING_UPDATE_INVOKER = 2008;
        public static final long SURFACE_STREAMING_REMOVE_INVOKER = 2016;
        public static final long SURFACE_STREAMING_UPDATE = 2024;
        public static final long SURFACE_STREAMING_CLEAR = 2032;
        public static final long SURFACE_STREAMING_REBUILD = 2040;
        public static final long SURFACE_STREAMING_FIND_PATH = 2048;
        public static final long SURFACE_STREAMING_PROJECT = 2056;
        public static final long SURFACE_STREAMING_TILE = 2064;
        public static final long SURFACE_STREAMING_STATS = 2072;
        public static final long SURFACE_LOAD_COMPLETE = 2080;
        public static final long VOLUME_CAPTURE_PROVIDER = 2088;
        public static final long PROVIDER_VOLUME_VIEW = 2096;
        public static final long RESOLUTION_CREATE = 2104;
        public static final long RESOLUTION_DESTROY = 2112;
        public static final long RESOLUTION_BUILD = 2120;
        public static final long RESOLUTION_FIND_PATH = 2128;
        public static final long RESOLUTION_CLEAR = 2136;
        public static final long RESOLUTION_INFO = 2144;
        public static final long RESOLUTION_REGION = 2152;
        public static final long RESOLUTION_PROVIDER = 2160;
        public static final long RESOLUTION_PROVIDER_AT = 2168;

        public static final long CHUNK_READ = 1680;
        public static final long CHUNK_WRITE = 1688;
        public static final long CHUNK_GET_INFO = 1696;
        public static final long CHUNK_GET_VOLUME = 1704;
        public static final long CHUNK_ADD_VOLUME = 1712;
        public static final long CHUNK_CLEAR_VOLUMES = 1720;
        public static final long CHUNK_SET_BOUNDARIES = 1728;
        public static final long CHUNK_GET_BOUNDARY = 1736;
        public static final long CHUNK_REPLACE_OCCUPIED = 1744;
        public static final long WORLD_ARCHIVE_CREATE = 1752;
        public static final long WORLD_ARCHIVE_DESTROY = 1760;
        public static final long WORLD_ARCHIVE_READ = 1768;
        public static final long WORLD_ARCHIVE_WRITE = 1776;
        public static final long WORLD_ARCHIVE_ADD_CHUNK = 1784;
        public static final long WORLD_ARCHIVE_PREPARE = 1792;
        public static final long WORLD_ARCHIVE_ADD_DELTA = 1800;
        public static final long WORLD_ARCHIVE_APPLY_DELTAS = 1808;
        public static final long WORLD_ARCHIVE_INSTALL = 1816;
        public static final long WORLD_ARCHIVE_CLEAR = 1824;
        public static final long WORLD_ARCHIVE_GET_INFO = 1832;
        public static final long WORLD_ARCHIVE_GET_CHUNK = 1840;
        public static final long WORLD_ARCHIVE_GET_DELTA = 1848;

        public static final long CHUNK_CREATE = 1560;
        public static final long CHUNK_DESTROY = 1568;
        public static final long CHUNK_LOAD_COMPLETE = 1576;
        public static final long STREAMING_CREATE = 1584;
        public static final long STREAMING_DESTROY = 1592;
        public static final long STREAMING_REGISTER_CHUNK = 1600;
        public static final long STREAMING_UNREGISTER_CHUNK = 1608;
        public static final long STREAMING_ADD_INVOKER = 1616;
        public static final long STREAMING_UPDATE_INVOKER = 1624;
        public static final long STREAMING_REMOVE_INVOKER = 1632;
        public static final long STREAMING_UPDATE = 1640;
        public static final long STREAMING_CLEAR = 1648;
        public static final long STREAMING_GET_STATS = 1656;
        public static final long STREAMING_LOADED_CHUNKS = 1664;
        public static final long STREAMING_CAPTURE_SNAPSHOT = 1672;

        public static final long PATH_CREATE_DATA = 1536, PATH_CAPTURE_DATA = 1544, PATH_DATA_DESTROY = 1552;
        public static final long PLANNER_BUILTIN = 1336;
        public static final long PLANNER_CREATE = 1344;
        public static final long PLANNER_DESTROY = 1352;
        public static final long PLANNER_FIND_PATH = 1360;
        public static final long PLANNER_GET_ALGORITHM = 1368;
        public static final long PLANNER_COPY_NAME = 1376;
        public static final long PLANNER_REGISTRY_CREATE = 1384;
        public static final long PLANNER_REGISTRY_DESTROY = 1392;
        public static final long PLANNER_REGISTRY_REGISTER = 1400;
        public static final long PLANNER_REGISTRY_UNREGISTER = 1408;
        public static final long PLANNER_REGISTRY_RESOLVE = 1416;
        public static final long PLANNER_REGISTRY_CONTAINS = 1424;
        public static final long PLANNER_REGISTRY_GET_COUNT = 1432;
        public static final long PLANNER_REGISTRY_CLEAR = 1440;
        public static final long PATH_WRITE_RESULT = 1448;
        public static final long EVENTS_CREATE = 1496;
        public static final long EVENTS_DESTROY = 1504;
        public static final long EVENTS_DRAIN = 1512;
        public static final long EVENTS_GET_STATS = 1520;
        public static final long PLANNER_REGISTRY_CREATE_WITH_EVENTS = 1528;

        public static final long QUERY_OBSERVER_CREATE = 1456;
        public static final long QUERY_OBSERVER_DESTROY = 1464;
        public static final long PIPELINE_CREATE = 1472, PIPELINE_DESTROY = 1480, PIPELINE_FIND_PATH = 1488;

        public static final long ENGINE_ADD_PROVIDER = 1328;
        public static final long PROVIDER_FIND_PATH = 1320;
        public static final long PROVIDER_DESTROY = 1312;
        public static final long PROVIDER_CREATE = 1304;
        public static final long ABI_MAJOR = 8;
        public static final long ABI_MINOR = 12;
        public static final long API_VERSION = 32;
        public static final long GET_VERSION = 40;
        public static final long GET_LAST_ERROR = 48;
        public static final long VOLUME_CREATE = 56;
        public static final long VOLUME_DESTROY = 64;
        public static final long VOLUME_ID = 72;
        public static final long VOLUME_SET_OCCUPIED = 80;
        public static final long PATH_FIND = 88;
        public static final long PATH_DESTROY = 96;
        public static final long PATH_GET_COUNT = 104;
        public static final long PATH_GET_POINT = 112;
        public static final long PATH_GET_INFO = 120;
        public static final long WORLD_CREATE = 128;
        public static final long WORLD_DESTROY = 136;
        public static final long WORLD_ADD_VOLUME = 144;
        public static final long WORLD_REMOVE_VOLUME = 152;
        public static final long WORLD_CAPTURE_SNAPSHOT = 160;
        public static final long SNAPSHOT_DESTROY = 168;
        public static final long SNAPSHOT_GET_INFO = 176;
        public static final long SNAPSHOT_FIND_PATH = 184;
        public static final long SCHEDULER_CREATE = 192;
        public static final long SCHEDULER_DESTROY = 200;
        public static final long SCHEDULER_SUBMIT = 208;
        public static final long SCHEDULER_GET_STATS = 216;
        public static final long QUERY_DESTROY = 224;
        public static final long QUERY_ID = 232;
        public static final long QUERY_STATE = 240;
        public static final long QUERY_CANCEL = 248;
        public static final long QUERY_WAIT = 256;
        public static final long QUERY_GET_RESULT = 264;
        public static final long TRAJECTORY_CREATE = 272;
        public static final long TRAJECTORY_DESTROY = 280;
        public static final long TRAJECTORY_GET_INFO = 288;
        public static final long TRAJECTORY_SAMPLE = 296;
        public static final long MOVEMENT_CREATE = 304;
        public static final long MOVEMENT_DESTROY = 312;
        public static final long MOVEMENT_SET_PATH = 320;
        public static final long MOVEMENT_SET_TRAJECTORY = 328;
        public static final long MOVEMENT_UPDATE = 336;
        public static final long MOVEMENT_CLEAR = 344;
        public static final long VOLUME_REPLACE_OCCUPIED = 352;
        public static final long GROUND_CREATE = 360;
        public static final long GROUND_DESTROY = 368;
        public static final long GROUND_GET_INFO = 376;
        public static final long GROUND_FIND_PATH = 384;
        public static final long GROUND_CAPTURE_DEBUG = 392;
        public static final long GROUND_DEBUG_DESTROY = 400;
        public static final long GROUND_DEBUG_GET_INFO = 408;
        public static final long GROUND_DEBUG_GET_TILE = 416;
        public static final long GROUND_DEBUG_GET_POLYGON = 424;
        public static final long GROUND_DEBUG_GET_LINK = 432;
        public static final long ENGINE_CREATE = 440;
        public static final long ENGINE_DESTROY = 448;
        public static final long ENGINE_ADD_VOLUME = 456;
        public static final long ENGINE_BUILD_SURFACE = 464;
        public static final long ENGINE_BUILD_GROUND = 472;
        public static final long ENGINE_REMOVE_REGION = 480;
        public static final long ENGINE_AGENT_CREATE = 488;
        public static final long ENGINE_AGENT_DESTROY = 496;
        public static final long ENGINE_NAVIGATE = 504;
        public static final long ENGINE_CANCEL = 512;
        public static final long ENGINE_UPDATE = 520;
        public static final long ENGINE_GET_STATUS = 528;
        public static final long ENGINE_GET_ROUTE = 536;
        public static final long ENGINE_CAPTURE_GROUND_DEBUG = 544;
        public static final long ENGINE_GET_GROUND_INFO = 552;
        public static final long ENGINE_NAVIGATE_QUERY = 560;
        public static final long ENGINE_BUILD_VOLUME = 568;
        public static final long ENGINE_CONNECT_REGIONS = 576;
        public static final long ENGINE_BUILD_GROUND_STREAM = 584;
        public static final long ENGINE_SYNCHRONIZE_GROUND_STREAM = 592;
        public static final long MOVEMENT_GET_PROGRESS = 600;
        public static final long ENGINE_NAVIGATE_ASYNC = 608;
        public static final long ENGINE_NAVIGATE_THROUGH = 616;
        public static final long ENGINE_APPEND_DESTINATION = 624;
        public static final long ENGINE_REQUEST_DESTROY = 632;
        public static final long ENGINE_REQUEST_ID = 640;
        public static final long ENGINE_REQUEST_STATE = 648;
        public static final long ENGINE_REQUEST_CANCEL = 656;
        public static final long ENGINE_REQUEST_WAIT = 664;
        public static final long ENGINE_REQUEST_GET_RESULT = 672;
        public static final long ENGINE_NOTIFY_CHANGED = 680;
        public static final long ENGINE_GET_RUNTIME_STATS = 688;
        public static final long ENGINE_OBSERVE_TEMPORARY_OBSTACLE = 696;
        public static final long ENGINE_REMOVE_TEMPORARY_OBSTACLE = 704;
        public static final long ENGINE_GET_MOTION_PLAN = 712;
        public static final long MOTION_PLAN_DESTROY = 720;
        public static final long MOTION_PLAN_GET_INFO = 728;
        public static final long MOTION_PLAN_SAMPLE = 736;
        public static final long MOTION_PLAN_GET_PATH = 744;
        public static final long MOTION_PLAN_GET_DIAGNOSTICS = 752;
        public static final long MOTION_PLAN_GET_SEGMENT_COUNT = 760;
        public static final long MOTION_PLAN_GET_SEGMENT = 768;
        public static final long MOTION_PLAN_GET_DEPARTURE = 776;
        public static final long MOTION_PLAN_GET_DEPARTURE_GUIDE_POINT = 784;
        public static final long PATH_GET_CORRIDOR_COUNT = 792;
        public static final long PATH_CAPTURE_CORRIDOR = 800;
        public static final long CORRIDOR_DESTROY = 808;
        public static final long CORRIDOR_GET_INFO = 816;
        public static final long CORRIDOR_COPY_VERTICES = 824;
        public static final long CORRIDOR_COPY_TRIANGLES = 832;
        public static final long CORRIDOR_COPY_CELLS = 840;
        public static final long ENGINE_REGISTER_EXTERNAL_ACTION = 848;
        public static final long ENGINE_UNREGISTER_EXTERNAL_ACTION = 856;
        public static final long ENGINE_CAPTURE_PENDING_ACTION = 864;
        public static final long ACTION_DESTROY = 872;
        public static final long ACTION_GET_INFO = 880;
        public static final long ACTION_COPY_GUIDE_POINTS = 888;
        public static final long ENGINE_COMPLETE_ACTION = 896;
        public static final long ENGINE_GET_GROUND_STREAM_STATE = 904;
        public static final long ENGINE_CONNECT_GUIDED_REGIONS = 912;
        public static final long ENGINE_BUILD_GROUND_LOD = 920;
        public static final long STEERING_EVALUATE = 944;
        public static final long ORCA_CREATE = 952;
        public static final long CONTEXT_STEERING_CREATE = 960;
        public static final long AVOIDANCE_DESTROY = 968;
        public static final long ORCA_ADD_AGENT = 976;
        public static final long CONTEXT_STEERING_ADD_AGENT = 984;
        public static final long CONTEXT_STEERING_ADD_OBSTACLE = 992;
        public static final long AVOIDANCE_REMOVE_AGENT = 1000;
        public static final long AVOIDANCE_GET_AGENT_COUNT = 1008;
        public static final long AVOIDANCE_SET_POSITION = 1016;
        public static final long AVOIDANCE_SET_PREFERRED_VELOCITY = 1024;
        public static final long CONTEXT_STEERING_SET_VELOCITY = 1032;
        public static final long AVOIDANCE_SET_SHAPE = 1040;
        public static final long AVOIDANCE_GET_AGENT_STATE = 1048;
        public static final long AVOIDANCE_STEP = 1056;
        public static final long CONTEXT_STEERING_SET_PAIR = 1064;
        public static final long CONTEXT_STEERING_CLEAR_PAIR = 1072;
        public static final long AVOIDANCE_SET_INTENT = 1080;

        public static final long TRAJECTORY_CREATE_CONFIGURED = 928;
        public static final long MOVEMENT_SET_TRAJECTORY_CONFIGURED = 936;

        public static final long VOLUME_INSPECT = 1088;
        public static final long GROUND_INSPECT = 1096;
        public static final long ENGINE_INSPECT = 1104;
        public static final long INSPECTION_DESTROY = 1112;
        public static final long INSPECTION_GET_INFO = 1120;
        public static final long INSPECTION_GET_PRIMITIVE = 1128;
        public static final long QUERY_CAPABILITIES = 1136;
        public static final long ENGINE_QUERY_CAPABILITIES = 1144;
        public static final long QUERY_POLICY_CREATE = 1152;
        public static final long QUERY_POLICY_DESTROY = 1160;
        public static final long SMOOTHING_STRATEGY_CREATE = 1168;
        public static final long SMOOTHING_STRATEGY_DESTROY = 1176;
        public static final long TRAJECTORY_CREATE_CUSTOM = 1184;
        public static final long MOVEMENT_SET_TRAJECTORY_CUSTOM = 1192;
        public static final long MOTION_MODEL_GROUND_VEHICLE = 1200;
        public static final long MOTION_MODEL_SIX_DOF = 1208;
        public static final long MOTION_MODEL_CUSTOM = 1216;
        public static final long MOTION_MODEL_DESTROY = 1224;
        public static final long MOTION_MODEL_STEP = 1232;
        public static final long MOTION_MODEL_REGISTRY_CREATE = 1240;
        public static final long MOTION_MODEL_REGISTRY_DESTROY = 1248;
        public static final long MOTION_MODEL_REGISTRY_REGISTER = 1256;
        public static final long MOTION_MODEL_REGISTRY_UNREGISTER = 1264;
        public static final long MOTION_MODEL_REGISTRY_RESOLVE = 1272;
        public static final long MOTION_MODEL_REGISTRY_COPY_IDS = 1280;
        public static final long MOTION_MODEL_COPY_NAME = 1296;
        public static final long MOTION_MODEL_REGISTRY_CLEAR = 1288;

        private Api() {}

        public static final long CONGESTION_CREATE = 3240;
        public static final long CONGESTION_DESTROY = 3248;
        public static final long CONGESTION_ADVANCE = 3256;
        public static final long CONGESTION_OBSERVE = 3264;
        public static final long CONGESTION_CAPTURE = 3272;
        public static final long CONGESTION_OBSERVATIONS = 3280;
        public static final long RESERVATIONS_CREATE = 3288;
        public static final long RESERVATIONS_DESTROY = 3296;
        public static final long RESERVATIONS_ADVANCE = 3304;
        public static final long RESERVATIONS_RELEASE = 3312;
        public static final long RESERVATIONS_CHECK = 3320;
        public static final long RESERVATIONS_RESERVE = 3328;
        public static final long RESERVATIONS_INFO = 3336;
        public static final long RESERVATIONS_SCHEDULE = 3344;
    }

    public static final class VersionInfo {
        public static final long API_MAJOR = 8;
        public static final long API_MINOR = 12;
        public static final long API_PATCH = 16;
        public static final long CAPABILITIES = 24;
        public static final long PRODUCT_MAJOR = 32;
        public static final long PRODUCT_MINOR = 36;
        public static final long PRODUCT_PATCH = 40;

        private VersionInfo() {}
    }

    public static final class ErrorInfo {
        public static final long STATUS = 8;
        public static final long MESSAGE = 12;
        public static final long MESSAGE_SIZE = 256;

        private ErrorInfo() {}
    }

    public static final class VolumeConfig {
        public static final long BOUNDS = 8;
        public static final long VOXEL_SIZE = 32;
        public static final long MAXIMUM_VOXELS = 40;
        public static final long MAXIMUM_DISTANCE_FIELD_VOXELS = 48;
        public static final long MAXIMUM_PROPAGATED_DISTANCE = 56;
        public static final long RESERVED = 60;
        public static final long OBSTACLE_PADDING = 64;

        private VolumeConfig() {}
    }

    public static final class AgentProfile {
        public static final long DOMAINS = 8;
        public static final long DOMAIN_COUNT = 16;
        public static final long ACTIONS = 24;
        public static final long ACTION_COUNT = 32;
        public static final long RADIUS = 40;
        public static final long HEIGHT = 44;
        public static final long MAXIMUM_SPEED = 48;
        public static final long MAXIMUM_ACCELERATION = 52;
        public static final long MAXIMUM_DECELERATION = 56;
        public static final long MAXIMUM_JERK = 60;
        public static final long MAXIMUM_TURN_RATE = 64;
        public static final long MOVE_ONLY_FORWARD = 68;

        private AgentProfile() {}
    }

    public static final class PathQuery {
        public static final long START = 8;
        public static final long GOAL = 20;
        public static final long AGENT_RADIUS = 32;
        public static final long ALGORITHM = 36;
        public static final long MAXIMUM_EXPANDED_NODES = 40;
        public static final long PREFERRED_CLEARANCE = 48;
        public static final long CLEARANCE_WEIGHT = 52;
        public static final long MAXIMUM_INTER_VOLUME_GAP = 56;
        public static final long ALLOW_PARTIAL = 60;
        public static final long SMOOTHING_SUBDIVISIONS = 64;
        public static final long INITIAL_DIRECTION = 68;
        public static final long MINIMUM_TURNING_RADIUS = 80;
        public static final long MAXIMUM_TURN_PER_STEP = 84;
        public static final long MAXIMUM_PITCH = 88;
        public static final long ALLOW_REVERSE = 92;
        public static final long HEURISTIC = 96;
        public static final long CONNECTIVITY = 100;
        public static final long HEURISTIC_WEIGHT = 104;
        public static final long FIXED_TRAVERSAL_COST = 108;
        public static final long SHORTCUT_PATH = 112;
        public static final long POST_PROCESS_COST_TOLERANCE = 116;
        public static final long CORRIDOR_SAMPLE_SPACING = 120;
        public static final long TRAJECTORY_MAXIMUM_SPEED = 124;
        public static final long TRAJECTORY_MAXIMUM_LATERAL_ACCELERATION = 128;
        public static final long HIERARCHY_ENABLED = 132;
        public static final long HIERARCHY_MINIMUM_DISTANCE_VOXELS = 136;
        public static final long HIERARCHY_MAXIMUM_EXPANDED_NODES = 144;
        public static final long VERTICAL_MOVEMENT_COST_MULTIPLIER = 152;
        public static final long REVERSE_COST_MULTIPLIER = 156;
        public static final long REQUIRE_GOAL_DIRECTION = 160;
        public static final long GOAL_DIRECTION = 164;
        public static final long GOAL_DIRECTION_TOLERANCE_RADIANS = 176;
        public static final long MAXIMUM_CORRIDOR_CELLS = 184;

        public static final long CUSTOM_POLICY = 192;

        private PathQuery() {}
    }

    public static final class PathPointInfo {
        public static final long POINT = 8;

        private PathPointInfo() {}
    }

    public static final class PathPoint {
        public static final long POSITION = 0;
        public static final long DIRECTION = 12;
        public static final long FACING_DIRECTION = 24;
        public static final long CLEARANCE = 36;
        public static final long RECOMMENDED_SPEED = 40;

        private PathPoint() {}
    }

    public static final class PathInfo {
        public static final long POINT_COUNT = 8;
        public static final long COST = 16;
        public static final long LENGTH = 20;
        public static final long MINIMUM_CLEARANCE = 24;
        public static final long EXPANDED_NODES = 32;
        public static final long LINE_OF_SIGHT_CHECKS = 40;

        private PathInfo() {}
    }

    public static final class SnapshotInfo {
        public static final long GENERATION = 8;
        public static final long VOLUME_COUNT = 16;

        private SnapshotInfo() {}
    }

    public static final class SchedulerConfig {
        public static final long EVENTS = 24;
        public static final long WORKER_COUNT = 8;
        public static final long MAXIMUM_QUEUED_QUERIES = 16;

        private SchedulerConfig() {}
    }

    public static final class SchedulerStats {
        public static final long QUEUED = 8;
        public static final long RUNNING = 16;
        public static final long SUBMITTED = 24;
        public static final long COMPLETED = 32;
        public static final long CANCELLED = 40;
        public static final long TIMED_OUT = 48;
        public static final long REJECTED = 56;
        public static final long QUEUE_HIGH_WATERMARK = 64;
        public static final long TOTAL_QUEUE_WAIT_NANOSECONDS = 72;
        public static final long TOTAL_EXECUTION_NANOSECONDS = 80;

        private SchedulerStats() {}
    }

    public static final class Event {
        public static final int SIZE = 40;
        public static final long SEQUENCE = 0;
        public static final long TIMESTAMP_NANOSECONDS = 8;
        public static final long IDENTITY = 16;
        public static final long KIND = 24;
        public static final long PHASE = 28;
        public static final long DETAIL = 32;

        private Event() {}
    }

    public static final class EventStats {
        public static final int SIZE = 32;
        public static final long BUFFERED = 8;
        public static final long PUBLISHED = 16;
        public static final long DROPPED = 24;

        private EventStats() {}
    }

    public static final class QueryObserverSettings {
        public static final int SIZE = 40;
        public static final long USER_DATA = 8, EXPANDED = 16, RETAIN = 24, RELEASE = 32;

        private QueryObserverSettings() {}
    }

    public static final class ObservedPathQuery {
        public static final int SIZE = 216;
        public static final long OBSERVER = 200;
        public static final long COSTS = 208;

        private ObservedPathQuery() {}
    }

    public static final class TraversalCosts {
        public static final int SIZE = 8;
        public static final long SLOPE_WEIGHT = 0, ACTION_WEIGHT = 4;

        private TraversalCosts() {}
    }

    public static final class AsyncQuery {
        public static final long COSTS = 240;
        public static final long OBSERVER = 232;
        public static final long PATH = 8;
        public static final long PRIORITY = 208;
        public static final long MAXIMUM_QUEUE_WAIT = 216;
        public static final long MAXIMUM_RUNTIME = 224;

        private AsyncQuery() {}
    }

    public static final class TrajectoryConfig {
        public static final long AGENT_RADIUS = 8;
        public static final long TANGENT_SCALE = 12;
        public static final long MAXIMUM_CHORD_LENGTH = 16;
        public static final long MAXIMUM_CURVE_DEVIATION = 20;
        public static final long MAXIMUM_SAMPLES = 24;
        public static final long MAXIMUM_REPAIR_ITERATIONS = 32;

        private TrajectoryConfig() {}
    }

    public static final class CorridorInfo {
        public static final long DOMAIN = 8;
        public static final long SOURCE = 16;
        public static final long FIRST_PATH_POINT = 24;
        public static final long LAST_PATH_POINT = 32;
        public static final long VERTEX_COUNT = 40;
        public static final long TRIANGLE_COUNT = 48;
        public static final long CELL_COUNT = 56;
        public static final long STORAGE_BYTES = 64;
        public static final long BAKED_AGENT_RADIUS = 72;
        public static final long BAKED_AGENT_HEIGHT = 76;
        public static final long BAKED_VERTICAL_RESOLUTION = 80;
        public static final long GEOMETRY = 88;
        public static final long REVISION = 96;
        public static final long REFERENCE_FRAME = 104;
        public static final long FRAME_REVISION = 112;

        private CorridorInfo() {}
    }

    public static final class CorridorCell {
        public static final long REFERENCE = 0;
        public static final long FIRST_VERTEX = 8;
        public static final long BOUNDARY_VERTEX_COUNT = 16;
        public static final long VERTEX_COUNT = 24;
        public static final long FIRST_TRIANGLE = 32;
        public static final long TRIANGLE_COUNT = 40;
        public static final long TRANSITION = 48;

        private CorridorCell() {}
    }

    public static final class CorridorTriangle {
        public static final long VERTICES = 0;

        private CorridorTriangle() {}
    }

    public static final class MotionPlanSegmentInfo {
        public static final long PROVIDER = 8;
        public static final long DOMAIN = 16;
        public static final long FIRST_PATH_POINT = 24;
        public static final long LAST_PATH_POINT = 32;
        public static final long HAS_DEPARTURE = 40;

        private MotionPlanSegmentInfo() {}
    }

    public static final class ActionPolicy {
        public static final long REQUIRE_LANDING_SUPPORT = 24;
        public static final long CAPACITY = 8;
        public static final long TIMEOUT_SECONDS = 16;
        public static final long RESERVED = 20;

        private ActionPolicy() {}
    }

    public static final class ActionInfo {
        public static final long BRAKING_REQUESTED = 44;
        public static final long REQUIRE_LANDING_SUPPORT = 40;
        public static final long EXECUTION_ID = 8;
        public static final long REQUEST_ID = 16;
        public static final long ELAPSED_SECONDS = 24;
        public static final long TIMEOUT_SECONDS = 28;
        public static final long SEGMENT_INDEX = 32;

        private ActionInfo() {}
    }

    public static final class MotionPlanActionInfo {
        public static final long TRANSITION = 8;
        public static final long FROM_PROVIDER = 16;
        public static final long TO_PROVIDER = 24;
        public static final long ACTION = 32;
        public static final long USER_DATA = 40;
        public static final long PATH_POINT_INDEX = 48;
        public static final long TRAVERSAL_COST = 56;
        public static final long MOTION = 60;
        public static final long ENTRY_DIRECTION = 64;
        public static final long EXIT_DIRECTION = 76;
        public static final long DIRECTION_TOLERANCE = 88;
        public static final long MINIMUM_SPEED = 92;
        public static final long MAXIMUM_SPEED = 96;
        public static final long DURATION = 100;
        public static final long GRAVITY = 104;
        public static final long TAKEOFF = 116;
        public static final long LANDING = 128;
        public static final long GUIDE_POINT_COUNT = 144;
        public static final long PROVIDER_DOMAIN = 152;
        public static final long PROVIDER_SOURCE = 160;
        public static final long PROVIDER_REFERENCE = 168;

        private MotionPlanActionInfo() {}
    }

    public static final class MotionPlanDiagnostics {
        public static final long FITTING_STATUS = 8;
        public static final long HAS_CONSTRAINT_STAMP = 12;
        public static final long CONSTRAINT_DOMAIN = 16;
        public static final long CONSTRAINT_SOURCE = 24;
        public static final long CONSTRAINT_REVISION = 32;

        private MotionPlanDiagnostics() {}
    }

    public static final class TrajectoryInfo {
        public static final long LENGTH = 8;
        public static final long SEGMENT_COUNT = 16;
        public static final long SAMPLE_COUNT = 24;
        public static final long VOLUME_REVISION = 32;

        private TrajectoryInfo() {}
    }

    public static final class TrajectorySample {
        public static final long POSITION = 8;
        public static final long TANGENT = 20;
        public static final long FACING = 32;
        public static final long DISTANCE = 44;
        public static final long NORMALIZED_DISTANCE = 48;
        public static final long CURVATURE = 52;
        public static final long SEGMENT = 56;

        private TrajectorySample() {}
    }

    public static final class RoutePreferences {
        public static final long EXTRA_CLEARANCE = 0;
        public static final long CLEARANCE_WEIGHT = 4;
        public static final long SLOPE_WEIGHT = 8;
        public static final long ACTION_WEIGHT = 12;

        private RoutePreferences() {}
    }

    public static final class SmoothingConfig {
        public static final long MODE = 0;
        public static final long MAXIMUM_KNOT_OFFSET = 4;
        public static final long PREFERRED_CLEARANCE = 8;
        public static final long CURVATURE_WEIGHT = 12;
        public static final long CLEARANCE_WEIGHT = 16;
        public static final long ITERATIONS = 20;

        private SmoothingConfig() {}
    }

    public static final class MotionPlanConfig {
        public static final long SMOOTHING = 72;
        public static final long ROUTING = 96;
        public static final long FITTING = 8;
        public static final long MAXIMUM_STEERING_REFINEMENTS = 48;
        public static final long MAXIMUM_SURFACE_DEVIATION = 56;
        public static final long MAXIMUM_CORRIDOR_TRIANGLES = 64;

        private MotionPlanConfig() {}
    }

    public static final class SmoothingContext {
        public static final int SIZE = 80;
        public static final long DOMAIN = 8, SOURCE = 16, REVISION = 24, AGENT_RADIUS = 32;
        public static final long SETTINGS = 36, SOURCE_KNOTS = 64, KNOT_COUNT = 72;

        private SmoothingContext() {}
    }

    public static final class SmoothingStrategySettings {
        public static final int SIZE = 40;
        public static final long USER_DATA = 8, PROPOSE = 16, RETAIN = 24, RELEASE = 32;

        private SmoothingStrategySettings() {}
    }

    public static final class ControllerConfig {
        public static final long MAXIMUM_PREDICTION_STEPS = 152;
        public static final long ARRIVAL_TOLERANCE = 160;
        public static final long CUSTOM_SMOOTHING = 144;
        public static final long WAYPOINT_TOLERANCE = 8;
        public static final long LOOK_AHEAD_DISTANCE = 12;
        public static final long SLOWDOWN_DISTANCE = 16;
        public static final long MINIMUM_PROGRESS_DISTANCE = 20;
        public static final long STALL_TIMEOUT_SECONDS = 24;
        public static final long MAXIMUM_PROGRESS_SAMPLE_SECONDS = 28;
        public static final long MOTION_PLAN = 32;

        private ControllerConfig() {}
    }

    public static final class MovementProgress {
        public static final long PATH_POINT_INDEX = 8;
        public static final long SECONDS_WITHOUT_PROGRESS = 16;
        public static final long REFERENCE_REMAINING_DISTANCE = 20;
        public static final long STATUS = 24;

        private MovementProgress() {}
    }

    public static final class MovementState {
        public static final long SUPPORT = 68;
        public static final long POSITION = 8;
        public static final long VELOCITY = 20;
        public static final long ACCELERATION = 32;
        public static final long FORWARD = 44;
        public static final long UP = 56;

        private MovementState() {}
    }

    public static final class MovementCommand {
        public static final long DESIRED_DIRECTION = 8;
        public static final long DESIRED_VELOCITY = 20;
        public static final long DESIRED_ACCELERATION = 32;
        public static final long DESIRED_JERK = 44;
        public static final long DESIRED_FORWARD = 56;
        public static final long DESIRED_UP = 68;
        public static final long TARGET = 80;
        public static final long DESIRED_SPEED = 92;
        public static final long REMAINING_DISTANCE = 96;
        public static final long PATH_POINT_INDEX = 104;
        public static final long REACHED_PATH_END = 112;
        public static final long VALID = 116;

        private MovementCommand() {}
    }

    public static final class GroundSettings {
        public static final long CELL_SIZE = 8;
        public static final long CELL_HEIGHT = 12;
        public static final long MAXIMUM_WALKABLE_SLOPE = 16;
        public static final long AGENT_HEIGHT = 20;
        public static final long AGENT_RADIUS = 24;
        public static final long MAXIMUM_CLIMB = 28;
        public static final long MAXIMUM_EDGE_LENGTH = 32;
        public static final long MAXIMUM_EDGE_ERROR = 36;
        public static final long MINIMUM_REGION_SIZE = 40;
        public static final long MERGED_REGION_SIZE = 44;
        public static final long MAXIMUM_VERTICES_PER_POLYGON = 48;
        public static final long DETAIL_SAMPLE_DISTANCE = 52;
        public static final long DETAIL_SAMPLE_MAXIMUM_ERROR = 56;
        public static final long SPAN_MERGE_THRESHOLD = 60;
        public static final long MAXIMUM_TRIANGLES = 64;
        public static final long MAXIMUM_CELL_COUNT = 72;
        public static final long MAXIMUM_PATH_POLYGONS = 80;
        public static final long MAXIMUM_STRAIGHT_PATH_POINTS = 88;
        public static final long MAXIMUM_JUMP_RISE = 96;
        public static final long MAXIMUM_JUMP_DISTANCE = 100;
        public static final long MAXIMUM_GENERATED_LINKS = 104;
        public static final long MAXIMUM_FALL_DISTANCE = 112;
        public static final long CANDIDATE_LINK_OVERSAMPLING = 120;
        public static final long MAXIMUM_CANDIDATE_LINKS = 128;
        public static final long MAXIMUM_REJECTED_LINK_DIAGNOSTICS = 136;
        public static final long REGION_PARTITIONING = 144;

        public static final long MAXIMUM_INSPECTION_CELLS = 152;

        private GroundSettings() {}
    }

    public static final class GroundStreamingSettings {
        public static final long TILE_SIZE = 8;
        public static final long TILE_BORDER = 12;
        public static final long COARSE_CELL_SCALE = 16;
        public static final long MAXIMUM_TILES = 24;
        public static final long MAXIMUM_INPUT_TRIANGLES = 32;
        public static final long MAXIMUM_TRIANGLE_REFERENCES = 40;
        public static final long ASYNCHRONOUS_REFINEMENT = 48;
        public static final long MINIMUM_AGENT_RADIUS = 52;
        public static final long MAXIMUM_AGENT_RADIUS = 56;
        public static final long TRAVERSAL_COST_SCALE = 60;
        public static final long DETAIL_LEVEL = 64;
        public static final long MAXIMUM_CACHED_PATHS = 72;

        private GroundStreamingSettings() {}
    }

    public static final class GroundStreamingState {
        public static final long REVISION = 8;
        public static final long ACTIVE_TILE_COUNT = 16;
        public static final long COARSE_TILE_COUNT = 24;
        public static final long PENDING_REFINEMENT_COUNT = 32;
        public static final long REFINEMENT_STATUS = 40;

        private GroundStreamingState() {}
    }

    public static final class GroundStreamingUpdate {
        public static final long REVISION = 8;
        public static final long INPUT_TRIANGLE_COUNT = 16;
        public static final long ACTIVE_TILE_COUNT = 24;
        public static final long UNCHANGED_TILE_COUNT = 32;
        public static final long REBUILT_TILE_COUNT = 40;
        public static final long REMOVED_TILE_COUNT = 48;
        public static final long PENDING_REFINEMENT_COUNT = 56;
        public static final long PARTITION_NANOSECONDS = 64;
        public static final long COARSE_BUILD_NANOSECONDS = 72;
        public static final long PUBLICATION_NANOSECONDS = 80;
        public static final long TOTAL_NANOSECONDS = 88;

        private GroundStreamingUpdate() {}
    }

    public static final class GroundInfo {
        public static final long BOUNDS = 8;
        public static final long WIDTH = 32;
        public static final long DEPTH = 36;
        public static final long TRIANGLE_COUNT = 40;
        public static final long WALKABLE_TRIANGLE_COUNT = 48;
        public static final long SPAN_COUNT = 56;
        public static final long POLYGON_COUNT = 64;
        public static final long GENERATED_LINK_COUNT = 72;
        public static final long GEOMETRY_NANOSECONDS = 80;
        public static final long RASTERIZATION_NANOSECONDS = 88;
        public static final long REGIONS_NANOSECONDS = 96;
        public static final long CONTOURS_NANOSECONDS = 104;
        public static final long POLYGON_MESH_NANOSECONDS = 112;
        public static final long DETAIL_MESH_NANOSECONDS = 120;
        public static final long LINKS_NANOSECONDS = 128;
        public static final long NAVIGATION_DATA_NANOSECONDS = 136;
        public static final long TOTAL_NANOSECONDS = 144;

        private GroundInfo() {}
    }

    public static final class GroundDebugInfo {
        public static final long QUERY_STATE = 8;
        public static final long HAS_PROJECTED_START = 12;
        public static final long HAS_PROJECTED_GOAL = 16;
        public static final long EXTRACTION_FAILURE = 20;
        public static final long QUERY_START = 24;
        public static final long QUERY_GOAL = 36;
        public static final long PROJECTED_START = 48;
        public static final long PROJECTED_GOAL = 60;
        public static final long TILE_COUNT = 72;
        public static final long POLYGON_COUNT = 80;
        public static final long LINK_COUNT = 88;
        public static final long CORRIDOR_POLYGON_COUNT = 96;

        private GroundDebugInfo() {}
    }

    public static final class GroundDebugTile {
        public static final long BOUNDS = 8;
        public static final long GRID_X = 32;
        public static final long GRID_Y = 36;
        public static final long LAYER = 40;
        public static final long FIRST_POLYGON = 48;
        public static final long POLYGON_COUNT = 56;

        private GroundDebugTile() {}
    }

    public static final class GroundDebugPolygon {
        public static final long VERTICES = 8;
        public static final long REFERENCE = 80;
        public static final long VERTEX_COUNT = 88;
        public static final long FLAGS = 92;
        public static final long AREA = 96;

        private GroundDebugPolygon() {}
    }

    public static final class GroundDebugLink {
        public static final long START = 8;
        public static final long END = 20;
        public static final long RADIUS = 32;
        public static final long IDENTIFIER = 36;
        public static final long FLAGS = 40;

        private GroundDebugLink() {}
    }

    public static final class EngineHandle {
        public static final long INDEX = 0;
        public static final long GENERATION = 4;

        private EngineHandle() {}
    }

    public static final class EngineCreateInfo {
        public static final long MAXIMUM_DIAGNOSTIC_RECORDS = 8;
        public static final long WORKER_COUNT = 16;
        public static final long MAXIMUM_QUEUED_JOBS = 24;
        public static final long MAXIMUM_CACHED_PATHS = 32;
        public static final long LOCAL_REBUILD_PRIORITY = 40;
        public static final long NEAR_AGENT_PRIORITY_BOOST = 44;
        public static final long NEAR_AGENT_DISTANCE = 48;
        public static final long STATIONARY_OBSTACLE_SPEED = 52;
        public static final long STATIONARY_OBSTACLE_SECONDS = 56;
        public static final long TEMPORARY_OBSTACLE_PADDING = 60;
        public static final long MAXIMUM_CACHED_PATH_BYTES = 64;
        public static final long MAXIMUM_RETAINED_BYTES = 72;

        private EngineCreateInfo() {}
    }

    public static final class SurfaceSettings {
        public static final long MAXIMUM_PROJECTION_DISTANCE = 8;
        public static final long EDGE_WELD_TOLERANCE = 12;
        public static final long MAXIMUM_NORMAL_ANGLE_DEGREES = 16;
        public static final long NORMAL_CHANGE_COST = 20;
        public static final long MAXIMUM_TRIANGLES = 24;
        public static final long MAXIMUM_EDGES = 32;

        private SurfaceSettings() {}
    }

    public static final class EngineRegionInfo {
        public static final long HANDLE = 8;
        public static final long DOMAIN = 16;
        public static final long BOUNDS = 24;

        private EngineRegionInfo() {}
    }

    public static final class NavigationConnection {
        public static final long FROM_REGION = 8;
        public static final long TO_REGION = 16;
        public static final long ENTRY = 24;
        public static final long EXIT = 36;
        public static final long ACTION = 48;
        public static final long USER_DATA = 56;
        public static final long TRAVERSAL_COST = 64;
        public static final long BIDIRECTIONAL = 68;
        public static final long ENABLED = 72;
        public static final long MOTION = 76;
        public static final long ENTRY_DIRECTION = 80;
        public static final long EXIT_DIRECTION = 92;
        public static final long DIRECTION_TOLERANCE_RADIANS = 104;
        public static final long MINIMUM_SPEED = 108;
        public static final long MAXIMUM_SPEED = 112;
        public static final long DURATION = 116;
        public static final long GRAVITY = 120;
        public static final long GUIDE_POINTS = 136;
        public static final long GUIDE_POINT_COUNT = 144;

        private NavigationConnection() {}
    }

    public static final class EngineStartInfo {
        public static final long REQUEST_ID = 8;
        public static final long PATH_STATUS = 16;

        private EngineStartInfo() {}
    }

    public static final class EngineFrame {
        public static final long AGENT = 8;
        public static final long REQUEST_ID = 16;
        public static final long STATE = 24;
        public static final long PATH_STATUS = 28;
        public static final long MOVEMENT = 32;
        public static final long DESTINATION = 152;
        public static final long SEGMENT_INDEX = 168;
        public static final long SEGMENT_COUNT = 176;
        public static final long HAS_TRANSITION = 184;
        public static final long PROGRESS = 192;

        private EngineFrame() {}
    }

    public static final class EngineRuntimeStats {
        public static final long QUEUED_JOBS = 8;
        public static final long RUNNING_JOBS = 16;
        public static final long SUBMITTED_JOBS = 24;
        public static final long COMPLETED_JOBS = 32;
        public static final long CANCELLED_JOBS = 40;
        public static final long AUTOMATIC_REPATHS = 48;
        public static final long LOCAL_INVALIDATIONS = 56;
        public static final long CACHED_PATHS = 64;
        public static final long CACHE_HITS = 72;
        public static final long CACHE_MISSES = 80;
        public static final long CACHE_EVICTIONS = 88;
        public static final long CACHE_INVALIDATIONS = 96;
        public static final long CACHE_RETAINED_BYTES = 104;
        public static final long RETAINED_PAYLOAD_BYTES = 112;

        private EngineRuntimeStats() {}
    }

    public static final class TemporaryObstacleObservation {
        public static final long ID = 8;
        public static final long BOUNDS = 16;
        public static final long SPEED = 40;
        public static final long DELTA_SECONDS = 44;
        public static final long ENABLED = 48;

        private TemporaryObstacleObservation() {}
    }

    /** Returns every native layout value directly consumed by the Java binding. */
    public static Map<String, Long> contract() {
        return Map.ofEntries(
                entry("BtsNativeApi.mapf_copy_steps", Api.MAPF_COPY_STEPS),
                entry("BtsMapfRouteInfo.step_count", MapfRouteInfo.STEP_COUNT),
                entry("BtsMovingFormationSettings.size", MovingFormationSettings.SIZE),
                entry("BtsMovingFormationSettings.execution", MovingFormationSettings.EXECUTION),
                entry("BtsExecutionControl.size", ExecutionControl.SIZE),
                entry("BtsExecutionControl.memory_budget", ExecutionControl.MEMORY_BUDGET),
                entry("BtsExecutionControl.cancellation", ExecutionControl.CANCELLATION),
                entry("BtsExecutionControl.maximum_seconds", ExecutionControl.MAXIMUM_SECONDS),
                entry("BtsMovingFormationStepInfo.size", MovingFormationStepInfo.SIZE),
                entry("BtsMovingFormationStepInfo.status", MovingFormationStepInfo.STATUS),
                entry("BtsMovingFormationStepInfo.failure", MovingFormationStepInfo.FAILURE),
                entry("BtsMovingFormationStepInfo.next_point", MovingFormationStepInfo.NEXT_POINT),
                entry("BtsMovingFormationStepInfo.seconds", MovingFormationStepInfo.SECONDS),
                entry("BtsMovingFormationStepInfo.completed", MovingFormationStepInfo.COMPLETED),
                entry("BtsMovingFormationStepInfo.reserved", MovingFormationStepInfo.RESERVED),
                entry("BtsMovingFormationStepInfo.output_count", MovingFormationStepInfo.OUTPUT_COUNT),
                entry("BtsAvoidanceMotionIntent.size", AvoidanceMotionIntent.SIZE),
                entry("BtsAvoidanceMotionIntent.agent", AvoidanceMotionIntent.AGENT),
                entry("BtsAvoidanceMotionIntent.controller", AvoidanceMotionIntent.CONTROLLER),
                entry("BtsAvoidanceMotionIntent.revision", AvoidanceMotionIntent.REVISION),
                entry("BtsAvoidanceIntentSettings.size", AvoidanceIntentSettings.SIZE),
                entry("BtsAvoidanceIntentSettings.maximum_agents", AvoidanceIntentSettings.MAXIMUM_AGENTS),
                entry(
                        "BtsAvoidanceIntentSettings.maximum_forecast_steps",
                        AvoidanceIntentSettings.MAXIMUM_FORECAST_STEPS),
                entry("BtsAvoidanceIntentSettings.maximum_pair_checks", AvoidanceIntentSettings.MAXIMUM_PAIR_CHECKS),
                entry("BtsAvoidanceIntentSettings.maximum_bytes", AvoidanceIntentSettings.MAXIMUM_BYTES),
                entry("BtsAvoidanceIntentSettings.retry_steps", AvoidanceIntentSettings.RETRY_STEPS),
                entry("BtsAvoidanceIntentSettings.execution", AvoidanceIntentSettings.EXECUTION),
                entry("BtsAvoidanceIntentInfo.size", AvoidanceIntentInfo.SIZE),
                entry("BtsAvoidanceIntentInfo.admission", AvoidanceIntentInfo.ADMISSION),
                entry("BtsAvoidanceIntentInfo.status", AvoidanceIntentInfo.STATUS),
                entry("BtsAvoidanceIntentInfo.forecast_status", AvoidanceIntentInfo.FORECAST_STATUS),
                entry("BtsAvoidanceIntentInfo.reactive_status", AvoidanceIntentInfo.REACTIVE_STATUS),
                entry("BtsAvoidanceIntentInfo.agent", AvoidanceIntentInfo.AGENT),
                entry("BtsAvoidanceIntentInfo.other_agent", AvoidanceIntentInfo.OTHER_AGENT),
                entry("BtsAvoidanceIntentInfo.reactive_agent", AvoidanceIntentInfo.REACTIVE_AGENT),
                entry("BtsAvoidanceIntentInfo.forecast_steps", AvoidanceIntentInfo.FORECAST_STEPS),
                entry("BtsAvoidanceIntentInfo.pair_checks", AvoidanceIntentInfo.PAIR_CHECKS),
                entry("BtsAvoidanceIntentInfo.retained_bytes", AvoidanceIntentInfo.RETAINED_BYTES),
                entry("BtsAvoidanceIntentInfo.conflict_seconds", AvoidanceIntentInfo.CONFLICT_SECONDS),
                entry("BtsAvoidanceIntentInfo.reactive_iterations", AvoidanceIntentInfo.REACTIVE_ITERATIONS),
                entry("BtsAvoidanceIntentInfo.reused_refusal", AvoidanceIntentInfo.REUSED_REFUSAL),
                entry("BtsAvoidanceIntentInfo.reserved", AvoidanceIntentInfo.RESERVED),
                entry("BtsNativeApi.avoidance_step_intents", Api.AVOIDANCE_STEP_INTENTS),
                entry("BtsNativeApi.avoidance_capture_intents", Api.AVOIDANCE_CAPTURE_INTENTS),
                entry("BtsNativeApi.prepared_avoidance_intents_execute", Api.PREPARED_AVOIDANCE_INTENTS_EXECUTE),
                entry("BtsNativeApi.prepared_avoidance_intents_info", Api.PREPARED_AVOIDANCE_INTENTS_INFO),
                entry("BtsNativeApi.prepared_avoidance_intents_destroy", Api.PREPARED_AVOIDANCE_INTENTS_DESTROY),
                entry("BtsNativeApi.avoidance_retain_prepared_intents", Api.AVOIDANCE_RETAIN_PREPARED_INTENTS),
                entry("BtsNativeApi.avoidance_admit_prepared_intents", Api.AVOIDANCE_ADMIT_PREPARED_INTENTS),
                entry("BtsNativeApi.avoidance_begin_intent_step", Api.AVOIDANCE_BEGIN_INTENT_STEP),
                entry("BtsNativeApi.avoidance_finish_intent_step", Api.AVOIDANCE_FINISH_INTENT_STEP),
                entry("BtsAvoidanceMotionSettings.size", AvoidanceMotionSettings.SIZE),
                entry("BtsAvoidanceMotionSettings.algorithm", AvoidanceMotionSettings.ALGORITHM),
                entry("BtsAvoidanceMotionSettings.reserved", AvoidanceMotionSettings.RESERVED),
                entry("BtsAvoidanceMotionSettings.maximum_iterations", AvoidanceMotionSettings.MAXIMUM_ITERATIONS),
                entry("BtsAvoidanceMotionSettings.terrain", AvoidanceMotionSettings.TERRAIN),
                entry("BtsAvoidanceMotionSettings.clearance_radius", AvoidanceMotionSettings.CLEARANCE_RADIUS),
                entry("BtsAvoidanceMotionSettings.center_offset", AvoidanceMotionSettings.CENTER_OFFSET),
                entry("BtsAvoidanceStepInfo.size", AvoidanceStepInfo.SIZE),
                entry("BtsAvoidanceStepInfo.status", AvoidanceStepInfo.STATUS),
                entry("BtsAvoidanceStepInfo.reserved", AvoidanceStepInfo.RESERVED),
                entry("BtsAvoidanceStepInfo.agent", AvoidanceStepInfo.AGENT),
                entry("BtsAvoidanceStepInfo.iterations", AvoidanceStepInfo.ITERATIONS),
                entry("BtsNativeApi.cancellation_create", Api.CANCELLATION_CREATE),
                entry("BtsNativeApi.cancellation_cancel", Api.CANCELLATION_CANCEL),
                entry("BtsNativeApi.cancellation_destroy", Api.CANCELLATION_DESTROY),
                entry("BtsNativeApi.moving_formation_step", Api.MOVING_FORMATION_STEP),
                entry("BtsNativeApi.trajectory_sample_span", Api.TRAJECTORY_SAMPLE_SPAN),
                entry("BtsNativeApi.engine_prepare_moving_formation", Api.ENGINE_PREPARE_MOVING_FORMATION),
                entry("BtsNativeApi.engine_update_moving_formation", Api.ENGINE_UPDATE_MOVING_FORMATION),
                entry("BtsNativeApi.avoidance_observe_motion", Api.AVOIDANCE_OBSERVE_MOTION),
                entry("BtsNativeApi.avoidance_update_motion", Api.AVOIDANCE_UPDATE_MOTION),
                entry("BtsNativeApi.avoidance_clear_motion", Api.AVOIDANCE_CLEAR_MOTION),
                entry("BtsNativeApi.avoidance_last_step", Api.AVOIDANCE_LAST_STEP),
                entry("BtsNativeApi.avoidance_motion_state", Api.AVOIDANCE_MOTION_STATE),
                entry("BtsNativeApi.traffic_compare_forecasts", Api.TRAFFIC_COMPARE_FORECASTS),
                entry("BtsMovingFormationSettings.mode", MovingFormationSettings.MODE),
                entry("BtsMovingFormationSettings.formation", MovingFormationSettings.FORMATION),
                entry("BtsMovingFormationSettings.schedule", MovingFormationSettings.SCHEDULE),
                entry(
                        "BtsMovingFormationSettings.maximum_probe_distance",
                        MovingFormationSettings.MAXIMUM_PROBE_DISTANCE),
                entry("BtsMovingFormationSettings.probe_resolution", MovingFormationSettings.PROBE_RESOLUTION),
                entry("BtsMovingFormationSettings.look_ahead_distance", MovingFormationSettings.LOOK_AHEAD_DISTANCE),
                entry("BtsMovingFormationSettings.maximum_frames", MovingFormationSettings.MAXIMUM_FRAMES),
                entry("BtsMovingFormationSettings.maximum_checks", MovingFormationSettings.MAXIMUM_CHECKS),
                entry("BtsMovingFormationSettings.execution_mode", MovingFormationSettings.EXECUTION_MODE),
                entry("BtsMovingFormationSettings.reserved3", MovingFormationSettings.RESERVED3),
                entry("BtsMovingFormationSettings.fitting", MovingFormationSettings.FITTING),
                entry("BtsMovingFormationSettings.smoothing", MovingFormationSettings.SMOOTHING),
                entry(
                        "BtsMovingFormationSettings.maximum_retiming_passes",
                        MovingFormationSettings.MAXIMUM_RETIMING_PASSES),
                entry("BtsMovingFormationSettings.retiming_scale", MovingFormationSettings.RETIMING_SCALE),
                entry("BtsMovingFormationSettings.reserved4", MovingFormationSettings.RESERVED4),
                entry("BtsMovingFormationSettings.reservation_offsets", MovingFormationSettings.RESERVATION_OFFSETS),
                entry("BtsMovingFormationAgent.size", MovingFormationAgent.SIZE),
                entry("BtsMovingFormationAgent.id", MovingFormationAgent.ID),
                entry("BtsMovingFormationAgent.profile", MovingFormationAgent.PROFILE),
                entry("BtsMovingFormationAgent.observed", MovingFormationAgent.OBSERVED),
                entry("BtsMovingFormationAgent.terrain", MovingFormationAgent.TERRAIN),
                entry("BtsMovingFormationAgent.clearance_radius", MovingFormationAgent.CLEARANCE_RADIUS),
                entry("BtsMovingFormationAgent.reservation_radius", MovingFormationAgent.RESERVATION_RADIUS),
                entry("BtsMovingFormationInfo.size", MovingFormationInfo.SIZE),
                entry("BtsMovingFormationInfo.status", MovingFormationInfo.STATUS),
                entry("BtsMovingFormationInfo.failure", MovingFormationInfo.FAILURE),
                entry("BtsMovingFormationInfo.checks", MovingFormationInfo.CHECKS),
                entry("BtsMovingFormationInfo.steps", MovingFormationInfo.STEPS),
                entry("BtsMovingFormationInfo.legs", MovingFormationInfo.LEGS),
                entry("BtsMovingFormationInfo.failed_agent", MovingFormationInfo.FAILED_AGENT),
                entry("BtsMovingFormationInfo.failed_frame", MovingFormationInfo.FAILED_FRAME),
                entry("BtsMovingFormationInfo.frame_count", MovingFormationInfo.FRAME_COUNT),
                entry("BtsMovingFormationInfo.track_count", MovingFormationInfo.TRACK_COUNT),
                entry("BtsMovingFormationInfo.admission", MovingFormationInfo.ADMISSION),
                entry("BtsMovingFormationInfo.restoration_attempted", MovingFormationInfo.RESTORATION_ATTEMPTED),
                entry("BtsMovingFormationInfo.restoration_status", MovingFormationInfo.RESTORATION_STATUS),
                entry("BtsMovingFormationInfo.restoration_failure", MovingFormationInfo.RESTORATION_FAILURE),
                entry("BtsMovingFormationInfo.reserved", MovingFormationInfo.RESERVED),
                entry("BtsMovingFormationFrame.size", MovingFormationFrame.SIZE),
                entry("BtsMovingFormationFrame.frame", MovingFormationFrame.FRAME),
                entry("BtsMovingFormationFrame.measured_width", MovingFormationFrame.MEASURED_WIDTH),
                entry("BtsMovingFormationFrame.selected_width", MovingFormationFrame.SELECTED_WIDTH),
                entry("BtsMovingFormationFrame.shape", MovingFormationFrame.SHAPE),
                entry("BtsMovingFormationFrame.narrowed", MovingFormationFrame.NARROWED),
                entry("BtsMovingFormationFrame.columns", MovingFormationFrame.COLUMNS),
                entry("BtsMovingFormationFrame.seconds", MovingFormationFrame.SECONDS),
                entry("BtsMovingFormationTrack.size", MovingFormationTrack.SIZE),
                entry("BtsMovingFormationTrack.agent", MovingFormationTrack.AGENT),
                entry("BtsMovingFormationTrack.point_count", MovingFormationTrack.POINT_COUNT),
                entry("BtsMovingFormationTrack.radius", MovingFormationTrack.RADIUS),
                entry("BtsNativeApi.moving_formation_build", Api.MOVING_FORMATION_BUILD),
                entry("BtsNativeApi.moving_formation_destroy", Api.MOVING_FORMATION_DESTROY),
                entry("BtsNativeApi.moving_formation_info", Api.MOVING_FORMATION_INFO),
                entry("BtsNativeApi.moving_formation_copy_frames", Api.MOVING_FORMATION_COPY_FRAMES),
                entry("BtsNativeApi.moving_formation_copy_tracks", Api.MOVING_FORMATION_COPY_TRACKS),
                entry("BtsNativeApi.moving_formation_copy_points", Api.MOVING_FORMATION_COPY_POINTS),
                entry("BtsFormationSettings.size", FormationSettings.SIZE),
                entry("BtsFormationSettings.struct_size", FormationSettings.STRUCT_SIZE),
                entry("BtsFormationSettings.struct_version", FormationSettings.STRUCT_VERSION),
                entry("BtsFormationSettings.maximum_agents", FormationSettings.MAXIMUM_AGENTS),
                entry("BtsFormationSettings.maximum_slots", FormationSettings.MAXIMUM_SLOTS),
                entry("BtsFormationSettings.maximum_evaluations", FormationSettings.MAXIMUM_EVALUATIONS),
                entry("BtsFormationSettings.shape", FormationSettings.SHAPE),
                entry("BtsFormationSettings.reserved", FormationSettings.RESERVED),
                entry("BtsFormationSettings.columns", FormationSettings.COLUMNS),
                entry("BtsFormationSettings.spacing", FormationSettings.SPACING),
                entry("BtsFormationSettings.corridor_width", FormationSettings.CORRIDOR_WIDTH),
                entry("BtsFormationSettings.clearance_margin", FormationSettings.CLEARANCE_MARGIN),
                entry("BtsFormationSettings.reserved2", FormationSettings.RESERVED2),
                entry("BtsFormationSettings.switch_penalty", FormationSettings.SWITCH_PENALTY),
                entry("BtsFormationSettings.maximum_assignments", FormationSettings.MAXIMUM_ASSIGNMENTS),
                entry("BtsFormationAgent.size", FormationAgent.SIZE),
                entry("BtsFormationAgent.id", FormationAgent.ID),
                entry("BtsFormationAgent.position", FormationAgent.POSITION),
                entry("BtsFormationAgent.radius", FormationAgent.RADIUS),
                entry("BtsFormationAgent.maximum_speed", FormationAgent.MAXIMUM_SPEED),
                entry("BtsFormationAgent.reserved", FormationAgent.RESERVED),
                entry("BtsFormationAgent.previous_slot", FormationAgent.PREVIOUS_SLOT),
                entry("BtsFormationSlot.size", FormationSlot.SIZE),
                entry("BtsFormationSlot.id", FormationSlot.ID),
                entry("BtsFormationSlot.position", FormationSlot.POSITION),
                entry("BtsFormationSlot.clearance", FormationSlot.CLEARANCE),
                entry("BtsFormationAssignment.size", FormationAssignment.SIZE),
                entry("BtsFormationAssignment.agent", FormationAssignment.AGENT),
                entry("BtsFormationAssignment.slot", FormationAssignment.SLOT),
                entry("BtsFormationAssignment.position", FormationAssignment.POSITION),
                entry("BtsFormationAssignment.reserved", FormationAssignment.RESERVED),
                entry("BtsFormationAssignment.cost", FormationAssignment.COST),
                entry("BtsFormationLayoutInfo.size", FormationLayoutInfo.SIZE),
                entry("BtsFormationInfo.size", FormationInfo.SIZE),
                entry("BtsFormationLayoutInfo.struct_size", FormationLayoutInfo.STRUCT_SIZE),
                entry("BtsFormationLayoutInfo.struct_version", FormationLayoutInfo.STRUCT_VERSION),
                entry("BtsFormationLayoutInfo.status", FormationLayoutInfo.STATUS),
                entry("BtsFormationLayoutInfo.shape", FormationLayoutInfo.SHAPE),
                entry("BtsFormationLayoutInfo.narrowed", FormationLayoutInfo.NARROWED),
                entry("BtsFormationLayoutInfo.reserved", FormationLayoutInfo.RESERVED),
                entry("BtsFormationLayoutInfo.columns", FormationLayoutInfo.COLUMNS),
                entry("BtsFormationLayoutInfo.evaluations", FormationLayoutInfo.EVALUATIONS),
                entry("BtsFormationLayoutInfo.slot_count", FormationLayoutInfo.SLOT_COUNT),
                entry("BtsNativeApi.formation_layout", Api.FORMATION_LAYOUT),
                entry("BtsNativeApi.movement_snapshot", Api.MOVEMENT_SNAPSHOT),
                entry("BtsNativeApi.movement_set_motion_plan", Api.MOVEMENT_SET_MOTION_PLAN),
                entry("BtsNativeApi.engine_reconsider_reservations", Api.ENGINE_RECONSIDER_RESERVATIONS),
                entry("BtsReservationRecoveryBuffer.size", ReservationRecoveryBuffer.SIZE),
                entry("BtsReservationRecoveryBuffer.struct_size", ReservationRecoveryBuffer.STRUCT_SIZE),
                entry("BtsReservationRecoveryBuffer.struct_version", ReservationRecoveryBuffer.STRUCT_VERSION),
                entry("BtsReservationRecoveryBuffer.schedules", ReservationRecoveryBuffer.SCHEDULES),
                entry("BtsReservationRecoveryBuffer.schedule_capacity", ReservationRecoveryBuffer.SCHEDULE_CAPACITY),
                entry("BtsReservationRecoveryBuffer.points", ReservationRecoveryBuffer.POINTS),
                entry("BtsReservationRecoveryBuffer.point_capacity", ReservationRecoveryBuffer.POINT_CAPACITY),
                entry("BtsReservationRecoveryBuffer.info", ReservationRecoveryBuffer.INFO),
                entry("BtsFormationInfo.struct_size", FormationInfo.STRUCT_SIZE),
                entry("BtsFormationInfo.struct_version", FormationInfo.STRUCT_VERSION),
                entry("BtsFormationInfo.status", FormationInfo.STATUS),
                entry("BtsFormationInfo.shape", FormationInfo.SHAPE),
                entry("BtsFormationInfo.narrowed", FormationInfo.NARROWED),
                entry("BtsFormationInfo.reserved", FormationInfo.RESERVED),
                entry("BtsFormationInfo.columns", FormationInfo.COLUMNS),
                entry("BtsFormationInfo.evaluations", FormationInfo.EVALUATIONS),
                entry("BtsFormationInfo.assignment_count", FormationInfo.ASSIGNMENT_COUNT),
                entry("BtsFormationInfo.total_cost", FormationInfo.TOTAL_COST),
                entry("BtsNativeApi.engine_agent_create_configured", Api.ENGINE_AGENT_CREATE_CONFIGURED),
                entry("BtsNavigationObservationSettings.size", ObservationSettings.SIZE),
                entry("BtsNavigationObservationSettings.struct_size", ObservationSettings.STRUCT_SIZE),
                entry("BtsNavigationObservationSettings.struct_version", ObservationSettings.STRUCT_VERSION),
                entry("BtsNavigationObservationSettings.no_locomotion", ObservationSettings.NO_LOCOMOTION),
                entry("BtsNavigationObservationSettings.replan_on_deviation", ObservationSettings.REPLAN_ON_DEVIATION),
                entry("BtsNavigationObservationSettings.maximum_deviation", ObservationSettings.MAXIMUM_DEVIATION),
                entry(
                        "BtsNavigationObservationSettings.replan_interval_seconds",
                        ObservationSettings.REPLAN_INTERVAL_SECONDS),
                entry("BtsNativeApi.engine_set_congestion", Api.ENGINE_SET_CONGESTION),
                entry("BtsNativeApi.congestion_collect", Api.CONGESTION_COLLECT),
                entry("BtsNativeApi.engine_collect_congestion", Api.ENGINE_COLLECT_CONGESTION),
                entry("BtsNativeApi.reservations_reserve_all", Api.RESERVATIONS_RESERVE_ALL),
                entry("BtsNativeApi.reservations_sample", Api.RESERVATIONS_SAMPLE),
                entry("BtsNativeApi.reservations_check_step", Api.RESERVATIONS_CHECK_STEP),
                entry("BtsNativeApi.engine_set_reservation_execution", Api.ENGINE_SET_RESERVATION_EXECUTION),
                entry("BtsNativeApi.engine_reservation_execution_status", Api.ENGINE_RESERVATION_EXECUTION_STATUS),
                entry("BtsNativeApi.engine_reservation_trajectory", Api.ENGINE_RESERVATION_TRAJECTORY),
                entry("BtsNativeApi.engine_recover_reservations", Api.ENGINE_RECOVER_RESERVATIONS),
                entry("BtsNativeApi.engine_replan_reservations", Api.ENGINE_REPLAN_RESERVATIONS),
                entry("BtsNativeApi.engine_navigate_reservations", Api.ENGINE_NAVIGATE_RESERVATIONS),
                entry("BtsNativeApi.engine_navigate_formation", Api.ENGINE_NAVIGATE_FORMATION),
                entry("BtsTrafficSettings.size", TrafficSettings.SIZE),
                entry("BtsTrafficSettings.struct_size", TrafficSettings.STRUCT_SIZE),
                entry("BtsTrafficSettings.struct_version", TrafficSettings.STRUCT_VERSION),
                entry("BtsTrafficSettings.enabled", TrafficSettings.ENABLED),
                entry("BtsTrafficSettings.reserved", TrafficSettings.RESERVED),
                entry("BtsTrafficSettings.interval_seconds", TrafficSettings.INTERVAL_SECONDS),
                entry("BtsTrafficSettings.cooldown_seconds", TrafficSettings.COOLDOWN_SECONDS),
                entry("BtsTrafficSettings.minimum_gain_seconds", TrafficSettings.MINIMUM_GAIN_SECONDS),
                entry("BtsTrafficSettings.minimum_gain_ratio", TrafficSettings.MINIMUM_GAIN_RATIO),
                entry("BtsTrafficSettings.forecast_time_step", TrafficSettings.FORECAST_TIME_STEP),
                entry("BtsTrafficSettings.reserved2", TrafficSettings.RESERVED2),
                entry("BtsTrafficSettings.maximum_forecast_steps", TrafficSettings.MAXIMUM_FORECAST_STEPS),
                entry("BtsTrafficForecast.size", TrafficForecast.SIZE),
                entry("BtsTrafficForecast.struct_size", TrafficForecast.STRUCT_SIZE),
                entry("BtsTrafficForecast.struct_version", TrafficForecast.STRUCT_VERSION),
                entry("BtsTrafficForecast.path_status", TrafficForecast.PATH_STATUS),
                entry("BtsTrafficForecast.reserved", TrafficForecast.RESERVED),
                entry("BtsTrafficForecast.schedule", TrafficForecast.SCHEDULE),
                entry("BtsTrafficForecast.points", TrafficForecast.POINTS),
                entry("BtsTrafficForecast.point_count", TrafficForecast.POINT_COUNT),
                entry("BtsTrafficForecast.stamps", TrafficForecast.STAMPS),
                entry("BtsTrafficForecast.stamp_count", TrafficForecast.STAMP_COUNT),
                entry("BtsTrafficForecast.maximum_speed", TrafficForecast.MAXIMUM_SPEED),
                entry("BtsTrafficForecast.destination", TrafficForecast.DESTINATION),
                entry("BtsTrafficInfo.size", TrafficInfo.SIZE),
                entry("BtsTrafficInfo.struct_size", TrafficInfo.STRUCT_SIZE),
                entry("BtsTrafficInfo.struct_version", TrafficInfo.STRUCT_VERSION),
                entry("BtsTrafficInfo.decision", TrafficInfo.DECISION),
                entry("BtsTrafficInfo.status", TrafficInfo.STATUS),
                entry("BtsTrafficInfo.current_seconds", TrafficInfo.CURRENT_SECONDS),
                entry("BtsTrafficInfo.candidate_seconds", TrafficInfo.CANDIDATE_SECONDS),
                entry("BtsTrafficInfo.forecast_steps", TrafficInfo.FORECAST_STEPS),
                entry("BtsNativeApi.engine_set_traffic", Api.ENGINE_SET_TRAFFIC),
                entry("BtsNativeApi.engine_get_traffic", Api.ENGINE_GET_TRAFFIC),
                entry("BtsNativeApi.movement_set_braking", Api.MOVEMENT_SET_BRAKING),
                entry("BtsNativeApi.movement_get_braking", Api.MOVEMENT_GET_BRAKING),
                entry("BtsNativeApi.reservations_preview_cbs", Api.RESERVATIONS_PREVIEW_CBS),
                entry("BtsNativeApi.compute_capabilities", Api.COMPUTE_CAPABILITIES),
                entry("BtsNativeApi.moving_formation_copy_offsets", Api.MOVING_FORMATION_COPY_OFFSETS),
                entry("BtsReservationCbsSettings.size", ReservationCbsSettings.SIZE),
                entry("BtsReservationCbsSettings.struct_size", ReservationCbsSettings.STRUCT_SIZE),
                entry("BtsReservationCbsSettings.struct_version", ReservationCbsSettings.STRUCT_VERSION),
                entry("BtsReservationCbsSettings.maximum_nodes", ReservationCbsSettings.MAXIMUM_NODES),
                entry("BtsReservationCbsSettings.maximum_expansions", ReservationCbsSettings.MAXIMUM_EXPANSIONS),
                entry("BtsReservationCbsSettings.maximum_bytes", ReservationCbsSettings.MAXIMUM_BYTES),
                entry("BtsReservationCbsSettings.memory_budget", ReservationCbsSettings.MEMORY_BUDGET),
                entry("BtsReservationCbsSettings.execution", ReservationCbsSettings.EXECUTION),
                entry("BtsReservationRecoverySettings.algorithm", ReservationRecoverySettings.ALGORITHM),
                entry("BtsReservationRecoverySettings.reserved5", ReservationRecoverySettings.RESERVED5),
                entry("BtsReservationRecoverySettings.cbs_settings", ReservationRecoverySettings.CBS_SETTINGS),
                entry("BtsReservationRecoverySettings.size", ReservationRecoverySettings.SIZE),
                entry(
                        "BtsReservationRecoverySettings.maximum_priority_orders",
                        ReservationRecoverySettings.MAXIMUM_PRIORITY_ORDERS),
                entry("BtsReservationRecoverySettings.braking", ReservationRecoverySettings.BRAKING),
                entry("BtsReservationRecoverySettings.delay_departure", ReservationRecoverySettings.DELAY_DEPARTURE),
                entry("BtsReservationRecoverySettings.reserved4", ReservationRecoverySettings.RESERVED4),
                entry("BtsReservationRecoverySettings.reserved3", ReservationRecoverySettings.RESERVED3),
                entry("BtsReservationRecoverySettings.struct_size", ReservationRecoverySettings.STRUCT_SIZE),
                entry("BtsReservationRecoverySettings.struct_version", ReservationRecoverySettings.STRUCT_VERSION),
                entry("BtsReservationRecoverySettings.time_step", ReservationRecoverySettings.TIME_STEP),
                entry("BtsReservationRecoverySettings.tracking_margin", ReservationRecoverySettings.TRACKING_MARGIN),
                entry("BtsReservationRecoverySettings.maximum_steps", ReservationRecoverySettings.MAXIMUM_STEPS),
                entry(
                        "BtsReservationRecoverySettings.goal_hold_seconds",
                        ReservationRecoverySettings.GOAL_HOLD_SECONDS),
                entry("BtsReservationRecoverySettings.maximum_agents", ReservationRecoverySettings.MAXIMUM_AGENTS),
                entry("BtsReservationRecoverySettings.maximum_points", ReservationRecoverySettings.MAXIMUM_POINTS),
                entry("BtsReservationRecoveryObservation.size", ReservationRecoveryObservation.SIZE),
                entry("BtsReservationRecoveryObservation.agent", ReservationRecoveryObservation.AGENT),
                entry("BtsReservationRecoveryObservation.observed", ReservationRecoveryObservation.OBSERVED),
                entry("BtsReservationRecoverySchedule.size", ReservationRecoverySchedule.SIZE),
                entry("BtsReservationRecoverySchedule.point_offset", ReservationRecoverySchedule.POINT_OFFSET),
                entry("BtsReservationRecoverySchedule.point_count", ReservationRecoverySchedule.POINT_COUNT),
                entry("BtsReservationRecoverySchedule.steps", ReservationRecoverySchedule.STEPS),
                entry("BtsReservationRecoverySchedule.terminal", ReservationRecoverySchedule.TERMINAL),
                entry("BtsReservationRecoveryInfo.size", ReservationRecoveryInfo.SIZE),
                entry("BtsReservationRecoveryInfo.struct_size", ReservationRecoveryInfo.STRUCT_SIZE),
                entry("BtsReservationRecoveryInfo.struct_version", ReservationRecoveryInfo.STRUCT_VERSION),
                entry("BtsReservationRecoveryInfo.path_status", ReservationRecoveryInfo.PATH_STATUS),
                entry("BtsReservationRecoveryInfo.reservation_status", ReservationRecoveryInfo.RESERVATION_STATUS),
                entry("BtsReservationRecoveryInfo.failed_agent", ReservationRecoveryInfo.FAILED_AGENT),
                entry("BtsReservationRecoveryInfo.other_agent", ReservationRecoveryInfo.OTHER_AGENT),
                entry("BtsReservationRecoveryInfo.conflict_seconds", ReservationRecoveryInfo.CONFLICT_SECONDS),
                entry("BtsReservationRecoveryInfo.schedule_count", ReservationRecoveryInfo.SCHEDULE_COUNT),
                entry("BtsReservationRecoveryInfo.point_count", ReservationRecoveryInfo.POINT_COUNT),
                entry("BtsMotionScheduleSettings.size", MotionScheduleSettings.SIZE),
                entry("BtsMotionScheduleSettings.braking", MotionScheduleSettings.BRAKING),
                entry("BtsMotionScheduleSettings.reserved3", MotionScheduleSettings.RESERVED3),
                entry("BtsMotionScheduleSettings.struct_size", MotionScheduleSettings.STRUCT_SIZE),
                entry("BtsMotionScheduleSettings.struct_version", MotionScheduleSettings.STRUCT_VERSION),
                entry("BtsMotionScheduleSettings.start_seconds", MotionScheduleSettings.START_SECONDS),
                entry("BtsMotionScheduleSettings.time_step", MotionScheduleSettings.TIME_STEP),
                entry("BtsMotionScheduleSettings.reserved", MotionScheduleSettings.RESERVED),
                entry("BtsMotionScheduleSettings.maximum_steps", MotionScheduleSettings.MAXIMUM_STEPS),
                entry("BtsMotionScheduleSettings.goal_hold_seconds", MotionScheduleSettings.GOAL_HOLD_SECONDS),
                entry("BtsMotionScheduleSettings.center_offset", MotionScheduleSettings.CENTER_OFFSET),
                entry("BtsMotionScheduleSettings.reserved2", MotionScheduleSettings.RESERVED2),
                entry("BtsReservationSample.size", ReservationSample.SIZE),
                entry("BtsReservationSample.struct_size", ReservationSample.STRUCT_SIZE),
                entry("BtsReservationSample.struct_version", ReservationSample.STRUCT_VERSION),
                entry("BtsReservationSample.status", ReservationSample.STATUS),
                entry("BtsReservationSample.reserved", ReservationSample.RESERVED),
                entry("BtsReservationSample.position", ReservationSample.POSITION),
                entry("BtsReservationSample.velocity", ReservationSample.VELOCITY),
                entry("BtsReservationSample.next_seconds", ReservationSample.NEXT_SECONDS),
                entry("BtsReservationSample.radius", ReservationSample.RADIUS),
                entry("BtsReservationSample.reserved2", ReservationSample.RESERVED2),
                entry("BtsReservationRequest.size", ReservationRequest.SIZE),
                entry("BtsReservationRequest.agent", ReservationRequest.AGENT),
                entry("BtsReservationRequest.radius", ReservationRequest.RADIUS),
                entry("BtsReservationRequest.reserved", ReservationRequest.RESERVED),
                entry("BtsReservationRequest.points", ReservationRequest.POINTS),
                entry("BtsReservationRequest.point_count", ReservationRequest.POINT_COUNT),
                entry("BtsNativeApi.formation_create", Api.FORMATION_CREATE),
                entry("BtsNativeApi.formation_destroy", Api.FORMATION_DESTROY),
                entry("BtsNativeApi.formation_frame", Api.FORMATION_FRAME),
                entry("BtsNativeApi.formation_add", Api.FORMATION_ADD),
                entry("BtsNativeApi.formation_slots", Api.FORMATION_SLOTS),
                entry("BtsNativeApi.formation_costs", Api.FORMATION_COSTS),
                entry("BtsNativeApi.formation_execute", Api.FORMATION_EXECUTE),
                entry("BtsNativeApi.formation_cancel", Api.FORMATION_CANCEL),
                entry("BtsNativeApi.formation_info", Api.FORMATION_INFO),
                entry("BtsNativeApi.formation_copy_assignments", Api.FORMATION_COPY_ASSIGNMENTS),
                entry("BtsMapfStep.size", MapfStep.SIZE),
                entry("BtsMapfStep.from", MapfStep.FROM),
                entry("BtsMapfStep.to", MapfStep.TO),
                entry("BtsMapfStep.portal_index", MapfStep.PORTAL_INDEX),
                entry("BtsMapfStep.begin_seconds", MapfStep.BEGIN_SECONDS),
                entry("BtsMapfStep.end_seconds", MapfStep.END_SECONDS),
                entry("BtsMapfSettings.size", MapfSettings.SIZE),
                entry("BtsMapfSettings.struct_size", MapfSettings.STRUCT_SIZE),
                entry("BtsMapfSettings.struct_version", MapfSettings.STRUCT_VERSION),
                entry("BtsMapfSettings.maximum_agents", MapfSettings.MAXIMUM_AGENTS),
                entry("BtsMapfSettings.maximum_nodes", MapfSettings.MAXIMUM_NODES),
                entry("BtsMapfSettings.maximum_portals", MapfSettings.MAXIMUM_PORTALS),
                entry("BtsMapfSettings.maximum_time_steps", MapfSettings.MAXIMUM_TIME_STEPS),
                entry("BtsMapfSettings.maximum_high_level_nodes", MapfSettings.MAXIMUM_HIGH_LEVEL_NODES),
                entry("BtsMapfSettings.maximum_low_level_states", MapfSettings.MAXIMUM_LOW_LEVEL_STATES),
                entry("BtsMapfSettings.maximum_expansions", MapfSettings.MAXIMUM_EXPANSIONS),
                entry("BtsMapfSettings.maximum_retained_steps", MapfSettings.MAXIMUM_RETAINED_STEPS),
                entry("BtsMapfSettings.time_step_seconds", MapfSettings.TIME_STEP_SECONDS),
                entry("BtsMapfAgent.size", MapfAgent.SIZE),
                entry("BtsMapfAgent.id", MapfAgent.ID),
                entry("BtsMapfAgent.start", MapfAgent.START),
                entry("BtsMapfAgent.goal", MapfAgent.GOAL),
                entry("BtsMapfAgent.radius", MapfAgent.RADIUS),
                entry("BtsMapfAgent.maximum_speed", MapfAgent.MAXIMUM_SPEED),
                entry("BtsMapfInfo.size", MapfInfo.SIZE),
                entry("BtsMapfInfo.struct_size", MapfInfo.STRUCT_SIZE),
                entry("BtsMapfInfo.struct_version", MapfInfo.STRUCT_VERSION),
                entry("BtsMapfInfo.status", MapfInfo.STATUS),
                entry("BtsMapfInfo.reserved", MapfInfo.RESERVED),
                entry("BtsMapfInfo.generation", MapfInfo.GENERATION),
                entry("BtsMapfInfo.high_level_nodes", MapfInfo.HIGH_LEVEL_NODES),
                entry("BtsMapfInfo.expanded_states", MapfInfo.EXPANDED_STATES),
                entry("BtsMapfInfo.conflicts", MapfInfo.CONFLICTS),
                entry("BtsMapfInfo.route_count", MapfInfo.ROUTE_COUNT),
                entry("BtsMapfInfo.sum_arrival_seconds", MapfInfo.SUM_ARRIVAL_SECONDS),
                entry("BtsMapfRouteInfo.size", MapfRouteInfo.SIZE),
                entry("BtsMapfRouteInfo.struct_size", MapfRouteInfo.STRUCT_SIZE),
                entry("BtsMapfRouteInfo.struct_version", MapfRouteInfo.STRUCT_VERSION),
                entry("BtsMapfRouteInfo.agent", MapfRouteInfo.AGENT),
                entry("BtsMapfRouteInfo.arrival_seconds", MapfRouteInfo.ARRIVAL_SECONDS),
                entry("BtsMapfRouteInfo.point_count", MapfRouteInfo.POINT_COUNT),
                entry("BtsNativeApi.mapf_create", Api.MAPF_CREATE),
                entry("BtsNativeApi.mapf_destroy", Api.MAPF_DESTROY),
                entry("BtsNativeApi.mapf_add", Api.MAPF_ADD),
                entry("BtsNativeApi.mapf_execute", Api.MAPF_EXECUTE),
                entry("BtsNativeApi.mapf_cancel", Api.MAPF_CANCEL),
                entry("BtsNativeApi.mapf_info", Api.MAPF_INFO),
                entry("BtsNativeApi.mapf_route_info", Api.MAPF_ROUTE_INFO),
                entry("BtsNativeApi.mapf_copy_points", Api.MAPF_COPY_POINTS),
                entry("BtsIncrementalSettings.size", IncrementalSettings.SIZE),
                entry("BtsIncrementalSettings.struct_size", IncrementalSettings.STRUCT_SIZE),
                entry("BtsIncrementalSettings.struct_version", IncrementalSettings.STRUCT_VERSION),
                entry("BtsIncrementalSettings.maximum_nodes", IncrementalSettings.MAXIMUM_NODES),
                entry("BtsIncrementalSettings.maximum_portals", IncrementalSettings.MAXIMUM_PORTALS),
                entry("BtsIncrementalSettings.maximum_expansions", IncrementalSettings.MAXIMUM_EXPANSIONS),
                entry("BtsIncrementalSettings.algorithm", IncrementalSettings.ALGORITHM),
                entry("BtsIncrementalSettings.reserved", IncrementalSettings.RESERVED),
                entry("BtsIncrementalSettings.fine_graph", IncrementalSettings.FINE_GRAPH),
                entry("BtsIncrementalSettings.reserved2", IncrementalSettings.RESERVED2),
                entry("BtsIncrementalSettings.memory_budget", IncrementalSettings.MEMORY_BUDGET),
                entry("BtsIncrementalSettings.compute_backend", IncrementalSettings.COMPUTE_BACKEND),
                entry("BtsIncrementalSettings.reserved3", IncrementalSettings.RESERVED3),
                entry("BtsComputeCapabilities.size", ComputeCapabilities.SIZE),
                entry("BtsComputeCapabilities.struct_size", ComputeCapabilities.STRUCT_SIZE),
                entry("BtsComputeCapabilities.struct_version", ComputeCapabilities.STRUCT_VERSION),
                entry("BtsComputeCapabilities.backend", ComputeCapabilities.BACKEND),
                entry("BtsComputeCapabilities.status", ComputeCapabilities.STATUS),
                entry("BtsComputeCapabilities.flags", ComputeCapabilities.FLAGS),
                entry("BtsComputeCapabilities.algorithm", ComputeCapabilities.ALGORITHM),
                entry("BtsComputeCapabilities.maximum_storage_bytes", ComputeCapabilities.MAXIMUM_STORAGE_BYTES),
                entry("BtsComputeCapabilities.device", ComputeCapabilities.DEVICE),
                entry("BtsComputeCapabilities.message", ComputeCapabilities.MESSAGE),
                entry("BtsIncrementalInfo.size", IncrementalInfo.SIZE),
                entry("BtsIncrementalInfo.struct_size", IncrementalInfo.STRUCT_SIZE),
                entry("BtsIncrementalInfo.struct_version", IncrementalInfo.STRUCT_VERSION),
                entry("BtsIncrementalInfo.status", IncrementalInfo.STATUS),
                entry("BtsIncrementalInfo.reserved", IncrementalInfo.RESERVED),
                entry("BtsIncrementalInfo.generation", IncrementalInfo.GENERATION),
                entry("BtsIncrementalInfo.goal", IncrementalInfo.GOAL),
                entry("BtsIncrementalInfo.node_count", IncrementalInfo.NODE_COUNT),
                entry("BtsIncrementalInfo.portal_count", IncrementalInfo.PORTAL_COUNT),
                entry("BtsIncrementalInfo.expanded_nodes", IncrementalInfo.EXPANDED_NODES),
                entry("BtsIncrementalInfo.reused_nodes", IncrementalInfo.REUSED_NODES),
                entry("BtsIncrementalInfo.queued_nodes", IncrementalInfo.QUEUED_NODES),
                entry("BtsFlowEntry.size", FlowEntry.SIZE),
                entry("BtsFlowEntry.node", FlowEntry.NODE),
                entry("BtsFlowEntry.next", FlowEntry.NEXT),
                entry("BtsFlowEntry.cost", FlowEntry.COST),
                entry("BtsFlowEntry.direction", FlowEntry.DIRECTION),
                entry("BtsFlowEntry.reachable", FlowEntry.REACHABLE),
                entry("BtsFlowEntry.portal_index", FlowEntry.PORTAL_INDEX),
                entry("BtsNativeApi.incremental_create", Api.INCREMENTAL_CREATE),
                entry("BtsNativeApi.incremental_destroy", Api.INCREMENTAL_DESTROY),
                entry("BtsNativeApi.incremental_refresh", Api.INCREMENTAL_REFRESH),
                entry("BtsNativeApi.incremental_find", Api.INCREMENTAL_FIND),
                entry("BtsNativeApi.incremental_flow", Api.INCREMENTAL_FLOW),
                entry("BtsNativeApi.incremental_info", Api.INCREMENTAL_INFO),
                entry("BtsNativeApi.flow_destroy", Api.FLOW_DESTROY),
                entry("BtsNativeApi.flow_info", Api.FLOW_INFO),
                entry("BtsNativeApi.flow_copy_entries", Api.FLOW_COPY_ENTRIES),
                entry("BtsNativeApi.surface_streaming_create", Api.SURFACE_STREAMING_CREATE),
                entry("BtsNativeApi.surface_streaming_destroy", Api.SURFACE_STREAMING_DESTROY),
                entry("BtsNativeApi.surface_streaming_register", Api.SURFACE_STREAMING_REGISTER),
                entry("BtsNativeApi.surface_streaming_unregister", Api.SURFACE_STREAMING_UNREGISTER),
                entry("BtsNativeApi.surface_streaming_add_invoker", Api.SURFACE_STREAMING_ADD_INVOKER),
                entry("BtsNativeApi.surface_streaming_update_invoker", Api.SURFACE_STREAMING_UPDATE_INVOKER),
                entry("BtsNativeApi.surface_streaming_remove_invoker", Api.SURFACE_STREAMING_REMOVE_INVOKER),
                entry("BtsNativeApi.surface_streaming_update", Api.SURFACE_STREAMING_UPDATE),
                entry("BtsNativeApi.surface_streaming_clear", Api.SURFACE_STREAMING_CLEAR),
                entry("BtsNativeApi.surface_streaming_rebuild", Api.SURFACE_STREAMING_REBUILD),
                entry("BtsNativeApi.surface_streaming_find_path", Api.SURFACE_STREAMING_FIND_PATH),
                entry("BtsNativeApi.surface_streaming_project", Api.SURFACE_STREAMING_PROJECT),
                entry("BtsNativeApi.surface_streaming_tile", Api.SURFACE_STREAMING_TILE),
                entry("BtsNativeApi.surface_streaming_stats", Api.SURFACE_STREAMING_STATS),
                entry("BtsNativeApi.surface_load_complete", Api.SURFACE_LOAD_COMPLETE),
                entry("BtsNativeApi.volume_capture_provider", Api.VOLUME_CAPTURE_PROVIDER),
                entry("BtsNativeApi.provider_volume_view", Api.PROVIDER_VOLUME_VIEW),
                entry("BtsPluginTransform.size", Transform.SIZE),
                entry("BtsPluginTransform.translation", Transform.TRANSLATION),
                entry("BtsPluginTransform.forward", Transform.FORWARD),
                entry("BtsPluginTransform.up", Transform.UP),
                entry("BtsNativeApi.constraint_callbacks", Api.CONSTRAINT_CALLBACKS),
                entry("BtsNativeApi.volume_repair", Api.VOLUME_REPAIR),
                entry("BtsNativeApi.replan_destroy", Api.REPLAN_DESTROY),
                entry("BtsNativeApi.replan_info", Api.REPLAN_INFO),
                entry("BtsNativeApi.replan_path", Api.REPLAN_PATH),
                entry("BtsNativeApi.replan_message", Api.REPLAN_MESSAGE),
                entry("BtsSpatialQuerySettings.size", SpatialQuerySettings.SIZE),
                entry("BtsSpatialQuerySettings.struct_size", SpatialQuerySettings.STRUCT_SIZE),
                entry("BtsSpatialQuerySettings.struct_version", SpatialQuerySettings.STRUCT_VERSION),
                entry("BtsSpatialQuerySettings.agent_radius", SpatialQuerySettings.AGENT_RADIUS),
                entry(
                        "BtsSpatialQuerySettings.maximum_projection_distance",
                        SpatialQuerySettings.MAXIMUM_PROJECTION_DISTANCE),
                entry("BtsSpatialQuerySettings.maximum_visited_voxels", SpatialQuerySettings.MAXIMUM_VISITED_VOXELS),
                entry("BtsSpatialQuerySettings.random_attempt_budget", SpatialQuerySettings.RANDOM_ATTEMPT_BUDGET),
                entry("BtsSpatialQuerySettings.random_seed", SpatialQuerySettings.RANDOM_SEED),
                entry("BtsSpatialQuerySettings.scratch_budget", SpatialQuerySettings.SCRATCH_BUDGET),
                entry("BtsSpatialProjection.size", SpatialProjection.SIZE),
                entry("BtsSpatialProjection.struct_size", SpatialProjection.STRUCT_SIZE),
                entry("BtsSpatialProjection.struct_version", SpatialProjection.STRUCT_VERSION),
                entry("BtsSpatialProjection.position", SpatialProjection.POSITION),
                entry("BtsSpatialProjection.voxel", SpatialProjection.VOXEL),
                entry("BtsSpatialProjection.distance", SpatialProjection.DISTANCE),
                entry("BtsSpatialProjection.found", SpatialProjection.FOUND),
                entry("BtsNativeApi.volume_spatial_queries", Api.VOLUME_SPATIAL_QUERIES),
                entry("BtsNativeApi.provider_spatial_queries", Api.PROVIDER_SPATIAL_QUERIES),
                entry("BtsNativeApi.spatial_destroy", Api.SPATIAL_DESTROY),
                entry("BtsNativeApi.spatial_navigable", Api.SPATIAL_NAVIGABLE),
                entry("BtsNativeApi.spatial_navigable_batch", Api.SPATIAL_NAVIGABLE_BATCH),
                entry("BtsNativeApi.spatial_project", Api.SPATIAL_PROJECT),
                entry("BtsNativeApi.spatial_project_batch", Api.SPATIAL_PROJECT_BATCH),
                entry("BtsNativeApi.spatial_random", Api.SPATIAL_RANDOM),
                entry("BtsRaycastQuery.size", RaycastQuery.SIZE),
                entry("BtsRaycastQuery.struct_size", RaycastQuery.STRUCT_SIZE),
                entry("BtsRaycastQuery.struct_version", RaycastQuery.STRUCT_VERSION),
                entry("BtsRaycastQuery.start", RaycastQuery.START),
                entry("BtsRaycastQuery.end", RaycastQuery.END),
                entry("BtsRaycastQuery.radius", RaycastQuery.RADIUS),
                entry("BtsRaycastQuery.collect_traversal", RaycastQuery.COLLECT_TRAVERSAL),
                entry("BtsVolumeVoxel.size", VolumeVoxel.SIZE),
                entry("BtsVolumeVoxel.volume", VolumeVoxel.VOLUME),
                entry("BtsVolumeVoxel.voxel", VolumeVoxel.VOXEL),
                entry("BtsVolumeVoxel.reserved", VolumeVoxel.RESERVED),
                entry("BtsRaycastInfo.size", RaycastInfo.SIZE),
                entry("BtsRaycastInfo.struct_size", RaycastInfo.STRUCT_SIZE),
                entry("BtsRaycastInfo.struct_version", RaycastInfo.STRUCT_VERSION),
                entry("BtsRaycastInfo.blocked", RaycastInfo.BLOCKED),
                entry("BtsRaycastInfo.fraction", RaycastInfo.FRACTION),
                entry("BtsRaycastInfo.position", RaycastInfo.POSITION),
                entry("BtsRaycastInfo.normal", RaycastInfo.NORMAL),
                entry("BtsRaycastInfo.voxel", RaycastInfo.VOXEL),
                entry("BtsRaycastInfo.reserved", RaycastInfo.RESERVED),
                entry("BtsRaycastInfo.visited_voxel_count", RaycastInfo.VISITED_VOXEL_COUNT),
                entry("BtsRaycastInfo.volume", RaycastInfo.VOLUME),
                entry("BtsRaycastInfo.traversal_count", RaycastInfo.TRAVERSAL_COUNT),
                entry("BtsRaycastInfo.hit_traversal_count", RaycastInfo.HIT_TRAVERSAL_COUNT),
                entry("BtsConeCastQuery.size", ConeCastQuery.SIZE),
                entry("BtsConeCastQuery.struct_size", ConeCastQuery.STRUCT_SIZE),
                entry("BtsConeCastQuery.struct_version", ConeCastQuery.STRUCT_VERSION),
                entry("BtsConeCastQuery.origin", ConeCastQuery.ORIGIN),
                entry("BtsConeCastQuery.direction", ConeCastQuery.DIRECTION),
                entry("BtsConeCastQuery.length", ConeCastQuery.LENGTH),
                entry("BtsConeCastQuery.half_angle_radians", ConeCastQuery.HALF_ANGLE_RADIANS),
                entry("BtsConeCastQuery.maximum_results", ConeCastQuery.MAXIMUM_RESULTS),
                entry("BtsConeCastInfo.size", ConeCastInfo.SIZE),
                entry("BtsConeCastInfo.struct_size", ConeCastInfo.STRUCT_SIZE),
                entry("BtsConeCastInfo.struct_version", ConeCastInfo.STRUCT_VERSION),
                entry("BtsConeCastInfo.tested_voxel_count", ConeCastInfo.TESTED_VOXEL_COUNT),
                entry("BtsConeCastInfo.voxel_count", ConeCastInfo.VOXEL_COUNT),
                entry("BtsConeCastInfo.truncated", ConeCastInfo.TRUNCATED),
                entry("BtsConeCastInfo.reserved", ConeCastInfo.RESERVED),
                entry("BtsNativeApi.spatial_trace", Api.SPATIAL_TRACE),
                entry("BtsNativeApi.spatial_trace_many", Api.SPATIAL_TRACE_MANY),
                entry("BtsNativeApi.raycast_destroy", Api.RAYCAST_DESTROY),
                entry("BtsNativeApi.raycast_info", Api.RAYCAST_INFO),
                entry("BtsNativeApi.raycast_traversal", Api.RAYCAST_TRAVERSAL),
                entry("BtsNativeApi.spatial_cone", Api.SPATIAL_CONE),
                entry("BtsNativeApi.spatial_cone_many", Api.SPATIAL_CONE_MANY),
                entry("BtsNativeApi.cone_destroy", Api.CONE_DESTROY),
                entry("BtsNativeApi.cone_info", Api.CONE_INFO),
                entry("BtsNativeApi.cone_voxels", Api.CONE_VOXELS),
                entry("BtsReachabilityDistance.size", ReachabilityDistance.SIZE),
                entry("BtsReachabilityDistance.length", ReachabilityDistance.LENGTH),
                entry("BtsReachabilityDistance.found", ReachabilityDistance.FOUND),
                entry("BtsReachablePoint.size", ReachablePoint.SIZE),
                entry("BtsReachablePoint.position", ReachablePoint.POSITION),
                entry("BtsReachablePoint.path_length", ReachablePoint.PATH_LENGTH),
                entry("BtsNativeApi.spatial_path_length", Api.SPATIAL_PATH_LENGTH),
                entry("BtsNativeApi.spatial_path_lengths", Api.SPATIAL_PATH_LENGTHS),
                entry("BtsNativeApi.spatial_random_reachable", Api.SPATIAL_RANDOM_REACHABLE),
                entry("BtsNativeApi.path_sample", Api.PATH_SAMPLE),
                entry("BtsNativeApi.path_samples_destroy", Api.PATH_SAMPLES_DESTROY),
                entry("BtsNativeApi.path_samples_count", Api.PATH_SAMPLES_COUNT),
                entry("BtsNativeApi.path_samples_copy", Api.PATH_SAMPLES_COPY),
                entry("BtsTacticalSettings.size", TacticalSettings.SIZE),
                entry("BtsTacticalSettings.struct_size", TacticalSettings.STRUCT_SIZE),
                entry("BtsTacticalSettings.struct_version", TacticalSettings.STRUCT_VERSION),
                entry("BtsTacticalSettings.maximum_enumerated_voxels", TacticalSettings.MAXIMUM_ENUMERATED_VOXELS),
                entry("BtsTacticalSettings.maximum_regions", TacticalSettings.MAXIMUM_REGIONS),
                entry("BtsTacticalSettings.maximum_visibility_pairs", TacticalSettings.MAXIMUM_VISIBILITY_PAIRS),
                entry("BtsTacticalSettings.build_visibility", TacticalSettings.BUILD_VISIBILITY),
                entry("BtsTacticalSettings.reserved", TacticalSettings.RESERVED),
                entry("BtsTacticalInfo.size", TacticalInfo.SIZE),
                entry("BtsTacticalInfo.struct_size", TacticalInfo.STRUCT_SIZE),
                entry("BtsTacticalInfo.struct_version", TacticalInfo.STRUCT_VERSION),
                entry("BtsTacticalInfo.status", TacticalInfo.STATUS),
                entry("BtsTacticalInfo.reserved", TacticalInfo.RESERVED),
                entry("BtsTacticalInfo.volume", TacticalInfo.VOLUME),
                entry("BtsTacticalInfo.revision", TacticalInfo.REVISION),
                entry("BtsTacticalInfo.region_count", TacticalInfo.REGION_COUNT),
                entry("BtsTacticalRegion.size", TacticalRegion.SIZE),
                entry("BtsTacticalRegion.struct_size", TacticalRegion.STRUCT_SIZE),
                entry("BtsTacticalRegion.struct_version", TacticalRegion.STRUCT_VERSION),
                entry("BtsTacticalRegion.id", TacticalRegion.ID),
                entry("BtsTacticalRegion.reserved", TacticalRegion.RESERVED),
                entry("BtsTacticalRegion.bounds", TacticalRegion.BOUNDS),
                entry("BtsTacticalRegion.center", TacticalRegion.CENTER),
                entry("BtsTacticalRegion.reserved2", TacticalRegion.RESERVED2),
                entry("BtsTacticalRegion.voxel_count", TacticalRegion.VOXEL_COUNT),
                entry("BtsTacticalRegion.adjacent_count", TacticalRegion.ADJACENT_COUNT),
                entry("BtsTacticalRegion.visible_count", TacticalRegion.VISIBLE_COUNT),
                entry("BtsTacticalQuery.size", TacticalQuery.SIZE),
                entry("BtsTacticalQuery.struct_size", TacticalQuery.STRUCT_SIZE),
                entry("BtsTacticalQuery.struct_version", TacticalQuery.STRUCT_VERSION),
                entry("BtsTacticalQuery.origin", TacticalQuery.ORIGIN),
                entry("BtsTacticalQuery.visibility", TacticalQuery.VISIBILITY),
                entry("BtsTacticalQuery.observers", TacticalQuery.OBSERVERS),
                entry("BtsTacticalQuery.observer_count", TacticalQuery.OBSERVER_COUNT),
                entry("BtsTacticalQuery.distance_weight", TacticalQuery.DISTANCE_WEIGHT),
                entry("BtsTacticalQuery.visibility_weight", TacticalQuery.VISIBILITY_WEIGHT),
                entry("BtsTacticalQuery.space_weight", TacticalQuery.SPACE_WEIGHT),
                entry("BtsTacticalQuery.reserved", TacticalQuery.RESERVED),
                entry("BtsTacticalQuery.maximum_results", TacticalQuery.MAXIMUM_RESULTS),
                entry("BtsTacticalCandidate.size", TacticalCandidate.SIZE),
                entry("BtsTacticalCandidate.region", TacticalCandidate.REGION),
                entry("BtsTacticalCandidate.reserved", TacticalCandidate.RESERVED),
                entry("BtsTacticalCandidate.position", TacticalCandidate.POSITION),
                entry("BtsTacticalCandidate.score", TacticalCandidate.SCORE),
                entry("BtsTacticalCandidate.visible_observer_count", TacticalCandidate.VISIBLE_OBSERVER_COUNT),
                entry("BtsNativeApi.tactical_create", Api.TACTICAL_CREATE),
                entry("BtsNativeApi.tactical_destroy", Api.TACTICAL_DESTROY),
                entry("BtsNativeApi.tactical_info", Api.TACTICAL_INFO),
                entry("BtsNativeApi.tactical_message", Api.TACTICAL_MESSAGE),
                entry("BtsNativeApi.tactical_region", Api.TACTICAL_REGION),
                entry("BtsNativeApi.tactical_region_indices", Api.TACTICAL_REGION_INDICES),
                entry("BtsNativeApi.tactical_find_best", Api.TACTICAL_FIND_BEST),
                entry("BtsTrajectoryTrackingSettings.size", TrajectoryTrackingSettings.SIZE),
                entry("BtsTrajectoryTrackingSettings.struct_size", TrajectoryTrackingSettings.STRUCT_SIZE),
                entry("BtsTrajectoryTrackingSettings.struct_version", TrajectoryTrackingSettings.STRUCT_VERSION),
                entry("BtsTrajectoryTrackingSettings.maximum_deviation", TrajectoryTrackingSettings.MAXIMUM_DEVIATION),
                entry(
                        "BtsTrajectoryTrackingSettings.target_movement_threshold",
                        TrajectoryTrackingSettings.TARGET_MOVEMENT_THRESHOLD),
                entry(
                        "BtsTrajectoryTrackingSettings.projection_spacing",
                        TrajectoryTrackingSettings.PROJECTION_SPACING),
                entry("BtsTrajectoryTrackingSettings.reserved", TrajectoryTrackingSettings.RESERVED),
                entry(
                        "BtsTrajectoryTrackingSettings.maximum_projection_samples",
                        TrajectoryTrackingSettings.MAXIMUM_PROJECTION_SAMPLES),
                entry("BtsTrajectoryTrackingInfo.size", TrajectoryTrackingInfo.SIZE),
                entry("BtsTrajectoryTrackingInfo.struct_size", TrajectoryTrackingInfo.STRUCT_SIZE),
                entry("BtsTrajectoryTrackingInfo.struct_version", TrajectoryTrackingInfo.STRUCT_VERSION),
                entry("BtsTrajectoryTrackingInfo.status", TrajectoryTrackingInfo.STATUS),
                entry("BtsTrajectoryTrackingInfo.projected_distance", TrajectoryTrackingInfo.PROJECTED_DISTANCE),
                entry("BtsTrajectoryTrackingInfo.deviation", TrajectoryTrackingInfo.DEVIATION),
                entry("BtsTrajectoryTrackingInfo.reserved", TrajectoryTrackingInfo.RESERVED),
                entry("BtsNativeApi.tracker_create", Api.TRACKER_CREATE),
                entry("BtsNativeApi.tracker_destroy", Api.TRACKER_DESTROY),
                entry("BtsNativeApi.tracker_update", Api.TRACKER_UPDATE),
                entry("BtsNativeApi.tracker_info", Api.TRACKER_INFO),
                entry("BtsNativeApi.tracker_reset", Api.TRACKER_RESET),
                entry("BtsNavigationMoveSettings.size", NavigationMoveSettings.SIZE),
                entry("BtsNavigationMoveSettings.struct_size", NavigationMoveSettings.STRUCT_SIZE),
                entry("BtsNavigationMoveSettings.struct_version", NavigationMoveSettings.STRUCT_VERSION),
                entry("BtsNavigationMoveSettings.query", NavigationMoveSettings.QUERY),
                entry("BtsNavigationMoveSettings.usage", NavigationMoveSettings.USAGE),
                entry(
                        "BtsNavigationMoveSettings.maximum_inter_volume_gap",
                        NavigationMoveSettings.MAXIMUM_INTER_VOLUME_GAP),
                entry("BtsNavigationMoveSettings.arrival_distance", NavigationMoveSettings.ARRIVAL_DISTANCE),
                entry(
                        "BtsNavigationMoveSettings.tracked_target_repath_distance",
                        NavigationMoveSettings.TRACKED_TARGET_REPATH_DISTANCE),
                entry("BtsNavigationMoveSettings.replan_check_interval", NavigationMoveSettings.REPLAN_CHECK_INTERVAL),
                entry("BtsNavigationMoveSettings.query_priority", NavigationMoveSettings.QUERY_PRIORITY),
                entry("BtsNavigationMoveSettings.reserved", NavigationMoveSettings.RESERVED),
                entry("BtsNavigationMoveSettings.maximum_replans", NavigationMoveSettings.MAXIMUM_REPLANS),
                entry(
                        "BtsNavigationMoveSettings.maximum_query_runtime_ms",
                        NavigationMoveSettings.MAXIMUM_QUERY_RUNTIME_MS),
                entry("BtsNavigatorInfo.size", NavigatorInfo.SIZE),
                entry("BtsNavigatorInfo.struct_size", NavigatorInfo.STRUCT_SIZE),
                entry("BtsNavigatorInfo.struct_version", NavigatorInfo.STRUCT_VERSION),
                entry("BtsNavigatorInfo.state", NavigatorInfo.STATE),
                entry("BtsNavigatorInfo.reserved", NavigatorInfo.RESERVED),
                entry("BtsNavigatorInfo.request", NavigatorInfo.REQUEST),
                entry("BtsNavigatorOutput.size", NavigatorOutput.SIZE),
                entry("BtsNavigatorOutput.struct_size", NavigatorOutput.STRUCT_SIZE),
                entry("BtsNavigatorOutput.struct_version", NavigatorOutput.STRUCT_VERSION),
                entry("BtsNavigatorOutput.state", NavigatorOutput.STATE),
                entry("BtsNavigatorOutput.reserved", NavigatorOutput.RESERVED),
                entry("BtsNavigatorOutput.request", NavigatorOutput.REQUEST),
                entry("BtsNavigatorOutput.movement", NavigatorOutput.MOVEMENT),
                entry("BtsNavigatorOutput.destination", NavigatorOutput.DESTINATION),
                entry("BtsNavigatorOutput.reserved2", NavigatorOutput.RESERVED2),
                entry("BtsNavigatorOutput.destinations_remaining", NavigatorOutput.DESTINATIONS_REMAINING),
                entry("BtsNavigatorOutput.replan_count", NavigatorOutput.REPLAN_COUNT),
                entry("BtsNavigationMoveEvent.size", NavigationMoveEvent.SIZE),
                entry("BtsNavigationMoveEvent.type", NavigationMoveEvent.TYPE),
                entry("BtsNavigationMoveEvent.path_status", NavigationMoveEvent.PATH_STATUS),
                entry("BtsNavigationMoveEvent.request", NavigationMoveEvent.REQUEST),
                entry("BtsNavigationMoveEvent.destination", NavigationMoveEvent.DESTINATION),
                entry("BtsNavigationMoveEvent.reserved", NavigationMoveEvent.RESERVED),
                entry("BtsNativeApi.navigator_create", Api.NAVIGATOR_CREATE),
                entry("BtsNativeApi.navigator_destroy", Api.NAVIGATOR_DESTROY),
                entry("BtsNativeApi.navigator_request", Api.NAVIGATOR_REQUEST),
                entry("BtsNativeApi.navigator_update_target", Api.NAVIGATOR_UPDATE_TARGET),
                entry("BtsNativeApi.navigator_append_destination", Api.NAVIGATOR_APPEND_DESTINATION),
                entry("BtsNativeApi.navigator_look_target", Api.NAVIGATOR_LOOK_TARGET),
                entry("BtsNativeApi.navigator_stop", Api.NAVIGATOR_STOP),
                entry("BtsNativeApi.navigator_cancel", Api.NAVIGATOR_CANCEL),
                entry("BtsNativeApi.navigator_reset", Api.NAVIGATOR_RESET),
                entry("BtsNativeApi.navigator_update", Api.NAVIGATOR_UPDATE),
                entry("BtsNativeApi.navigator_info", Api.NAVIGATOR_INFO),
                entry("BtsNativeApi.navigator_drain_events", Api.NAVIGATOR_DRAIN_EVENTS),
                entry("BtsNativeApi.navigator_events_destroy", Api.NAVIGATOR_EVENTS_DESTROY),
                entry("BtsNativeApi.navigator_events_count", Api.NAVIGATOR_EVENTS_COUNT),
                entry("BtsNativeApi.navigator_event", Api.NAVIGATOR_EVENT),
                entry("BtsNativeApi.navigator_event_message", Api.NAVIGATOR_EVENT_MESSAGE),
                entry("BtsRetainedConstraintSettings.size", RetainedConstraintSettings.SIZE),
                entry("BtsRetainedConstraintSettings.struct_size", RetainedConstraintSettings.STRUCT_SIZE),
                entry("BtsRetainedConstraintSettings.struct_version", RetainedConstraintSettings.STRUCT_VERSION),
                entry("BtsRetainedConstraintSettings.callbacks", RetainedConstraintSettings.CALLBACKS),
                entry("BtsRetainedConstraintSettings.user_data", RetainedConstraintSettings.USER_DATA),
                entry("BtsRetainedConstraintSettings.retain", RetainedConstraintSettings.RETAIN),
                entry("BtsRetainedConstraintSettings.release", RetainedConstraintSettings.RELEASE),
                entry("BtsNativeApi.inspection_create", Api.INSPECTION_CREATE),
                entry("BtsNativeApi.constraint_create", Api.CONSTRAINT_CREATE),
                entry("BtsNativeApi.constraint_retain", Api.CONSTRAINT_RETAIN),
                entry("BtsSegmentEvaluation.size", SegmentEvaluation.SIZE),
                entry("BtsSegmentEvaluation.struct_size", SegmentEvaluation.STRUCT_SIZE),
                entry("BtsSegmentEvaluation.struct_version", SegmentEvaluation.STRUCT_VERSION),
                entry("BtsSegmentEvaluation.valid", SegmentEvaluation.VALID),
                entry("BtsSegmentEvaluation.cost", SegmentEvaluation.COST),
                entry("BtsSegmentEvaluation.minimum_clearance", SegmentEvaluation.MINIMUM_CLEARANCE),
                entry("BtsSegmentEvaluation.reserved", SegmentEvaluation.RESERVED),
                entry("BtsSegmentEvaluation.validation_samples", SegmentEvaluation.VALIDATION_SAMPLES),
                entry("BtsPathValidation.size", PathValidation.SIZE),
                entry("BtsPathValidation.struct_size", PathValidation.STRUCT_SIZE),
                entry("BtsPathValidation.struct_version", PathValidation.STRUCT_VERSION),
                entry("BtsPathValidation.valid", PathValidation.VALID),
                entry("BtsPathValidation.reserved", PathValidation.RESERVED),
                entry("BtsPathValidation.validation_samples", PathValidation.VALIDATION_SAMPLES),
                entry("BtsNativeApi.spatial_evaluate_segment", Api.SPATIAL_EVALUATE_SEGMENT),
                entry("BtsNativeApi.spatial_validate_path", Api.SPATIAL_VALIDATE_PATH),
                entry("BtsNativeApi.spatial_process_path", Api.SPATIAL_PROCESS_PATH),
                entry("BtsNativeApi.batch_create", Api.BATCH_CREATE),
                entry("BtsNativeApi.batch_add", Api.BATCH_ADD),
                entry("BtsNativeApi.batch_execute", Api.BATCH_EXECUTE),
                entry("BtsNativeApi.batch_cancel", Api.BATCH_CANCEL),
                entry("BtsNativeApi.batch_count", Api.BATCH_COUNT),
                entry("BtsNativeApi.batch_result", Api.BATCH_RESULT),
                entry("BtsNativeApi.batch_destroy", Api.BATCH_DESTROY),
                entry("BtsNativeApi.ground_capture_provider", Api.GROUND_CAPTURE_PROVIDER),
                entry("BtsPathBatchSettings.size", PathBatchSettings.SIZE),
                entry("BtsCongestionSettings.size", CongestionSettings.SIZE),
                entry("BtsCongestionSettings.struct_size", CongestionSettings.STRUCT_SIZE),
                entry("BtsCongestionSettings.struct_version", CongestionSettings.STRUCT_VERSION),
                entry("BtsCongestionSettings.maximum_observations", CongestionSettings.MAXIMUM_OBSERVATIONS),
                entry("BtsCongestionSettings.half_life_seconds", CongestionSettings.HALF_LIFE_SECONDS),
                entry("BtsCongestionSettings.expiry_seconds", CongestionSettings.EXPIRY_SECONDS),
                entry("BtsCongestionSettings.blend_factor", CongestionSettings.BLEND_FACTOR),
                entry("BtsCongestionSettings.deadband", CongestionSettings.DEADBAND),
                entry("BtsCongestionSettings.maximum_penalty", CongestionSettings.MAXIMUM_PENALTY),
                entry("BtsCongestionSettings.scope", CongestionSettings.SCOPE),
                entry("BtsReservationSettings.size", ReservationSettings.SIZE),
                entry("BtsReservationSettings.delay_step_seconds", ReservationSettings.DELAY_STEP_SECONDS),
                entry("BtsReservationSettings.maximum_delay_steps", ReservationSettings.MAXIMUM_DELAY_STEPS),
                entry("BtsNativeApi.reservations_schedule", Api.RESERVATIONS_SCHEDULE),
                entry("BtsReservationSettings.struct_size", ReservationSettings.STRUCT_SIZE),
                entry("BtsReservationSettings.struct_version", ReservationSettings.STRUCT_VERSION),
                entry("BtsReservationSettings.maximum_agents", ReservationSettings.MAXIMUM_AGENTS),
                entry("BtsReservationSettings.maximum_points", ReservationSettings.MAXIMUM_POINTS),
                entry("BtsTimedPoint.size", TimedPoint.SIZE),
                entry("BtsTimedPoint.position", TimedPoint.POSITION),
                entry("BtsTimedPoint.reserved", TimedPoint.RESERVED),
                entry("BtsTimedPoint.seconds", TimedPoint.SECONDS),
                entry("BtsCongestionObservation.size", CongestionObservation.SIZE),
                entry("BtsCongestionObservation.id", CongestionObservation.ID),
                entry("BtsCongestionObservation.bounds", CongestionObservation.BOUNDS),
                entry("BtsCongestionObservation.pressure", CongestionObservation.PRESSURE),
                entry("BtsCongestionObservation.reserved", CongestionObservation.RESERVED),
                entry("BtsCongestionObservation.seconds", CongestionObservation.SECONDS),
                entry("BtsReservationConflict.size", ReservationConflict.SIZE),
                entry("BtsReservationConflict.struct_size", ReservationConflict.STRUCT_SIZE),
                entry("BtsReservationConflict.struct_version", ReservationConflict.STRUCT_VERSION),
                entry("BtsReservationConflict.status", ReservationConflict.STATUS),
                entry("BtsReservationConflict.reserved", ReservationConflict.RESERVED),
                entry("BtsReservationConflict.other_agent", ReservationConflict.OTHER_AGENT),
                entry("BtsReservationConflict.seconds", ReservationConflict.SECONDS),
                entry("BtsReservationInfo.size", ReservationInfo.SIZE),
                entry("BtsReservationInfo.struct_size", ReservationInfo.STRUCT_SIZE),
                entry("BtsReservationInfo.struct_version", ReservationInfo.STRUCT_VERSION),
                entry("BtsReservationInfo.revision", ReservationInfo.REVISION),
                entry("BtsReservationInfo.seconds", ReservationInfo.SECONDS),
                entry("BtsReservationInfo.agents", ReservationInfo.AGENTS),
                entry("BtsReservationInfo.points", ReservationInfo.POINTS),
                entry("BtsNativeApi.congestion_create", Api.CONGESTION_CREATE),
                entry("BtsNativeApi.congestion_destroy", Api.CONGESTION_DESTROY),
                entry("BtsNativeApi.congestion_advance", Api.CONGESTION_ADVANCE),
                entry("BtsNativeApi.congestion_observe", Api.CONGESTION_OBSERVE),
                entry("BtsNativeApi.congestion_capture", Api.CONGESTION_CAPTURE),
                entry("BtsNativeApi.congestion_observations", Api.CONGESTION_OBSERVATIONS),
                entry("BtsNativeApi.reservations_create", Api.RESERVATIONS_CREATE),
                entry("BtsNativeApi.reservations_destroy", Api.RESERVATIONS_DESTROY),
                entry("BtsNativeApi.reservations_advance", Api.RESERVATIONS_ADVANCE),
                entry("BtsNativeApi.reservations_release", Api.RESERVATIONS_RELEASE),
                entry("BtsNativeApi.reservations_check", Api.RESERVATIONS_CHECK),
                entry("BtsNativeApi.reservations_reserve", Api.RESERVATIONS_RESERVE),
                entry("BtsNativeApi.reservations_info", Api.RESERVATIONS_INFO),
                entry("BtsPathBatchSettings.maximum_queries", PathBatchSettings.MAXIMUM_QUERIES),
                entry("BtsPathBatchSettings.maximum_result_bytes", PathBatchSettings.MAXIMUM_RESULT_BYTES),
                entry("BtsPathBatchSettings.worker_count", PathBatchSettings.WORKER_COUNT),
                entry("BtsSemanticArea.size", SemanticArea.SIZE),
                entry("BtsSemanticArea.struct_size", SemanticArea.STRUCT_SIZE),
                entry("BtsSemanticArea.struct_version", SemanticArea.STRUCT_VERSION),
                entry("BtsSemanticArea.id", SemanticArea.ID),
                entry("BtsSemanticArea.bounds", SemanticArea.BOUNDS),
                entry("BtsSemanticArea.action", SemanticArea.ACTION),
                entry("BtsSemanticArea.user_data", SemanticArea.USER_DATA),
                entry("BtsSemanticArea.semantic", SemanticArea.SEMANTIC),
                entry("BtsSemanticArea.traversal_cost_multiplier", SemanticArea.TRAVERSAL_COST_MULTIPLIER),
                entry("BtsSemanticArea.priority", SemanticArea.PRIORITY),
                entry("BtsSemanticArea.blocked", SemanticArea.BLOCKED),
                entry("BtsSemanticAnnotation.size", SemanticAnnotation.SIZE),
                entry("BtsSemanticAnnotation.path_point_index", SemanticAnnotation.PATH_POINT_INDEX),
                entry("BtsSemanticAnnotation.area", SemanticAnnotation.AREA),
                entry("BtsSemanticPolicySettings.size", SemanticPolicySettings.SIZE),
                entry("BtsSemanticPolicySettings.struct_size", SemanticPolicySettings.STRUCT_SIZE),
                entry("BtsSemanticPolicySettings.struct_version", SemanticPolicySettings.STRUCT_VERSION),
                entry(
                        "BtsSemanticPolicySettings.allowed_semantics_mask",
                        SemanticPolicySettings.ALLOWED_SEMANTICS_MASK),
                entry("BtsSemanticPolicySettings.allow_blocked_areas", SemanticPolicySettings.ALLOW_BLOCKED_AREAS),
                entry("BtsNativeApi.semantic_create", Api.SEMANTIC_CREATE),
                entry("BtsNativeApi.semantic_destroy", Api.SEMANTIC_DESTROY),
                entry("BtsNativeApi.semantic_put", Api.SEMANTIC_PUT),
                entry("BtsNativeApi.semantic_remove", Api.SEMANTIC_REMOVE),
                entry("BtsNativeApi.semantic_clear", Api.SEMANTIC_CLEAR),
                entry("BtsNativeApi.semantic_revision", Api.SEMANTIC_REVISION),
                entry("BtsNativeApi.semantic_snapshot", Api.SEMANTIC_SNAPSHOT),
                entry("BtsNativeApi.semantic_snapshot_destroy", Api.SEMANTIC_SNAPSHOT_DESTROY),
                entry("BtsNativeApi.semantic_snapshot_info", Api.SEMANTIC_SNAPSHOT_INFO),
                entry("BtsNativeApi.semantic_snapshot_area", Api.SEMANTIC_SNAPSHOT_AREA),
                entry("BtsNativeApi.semantic_snapshot_find", Api.SEMANTIC_SNAPSHOT_FIND),
                entry("BtsNativeApi.semantic_snapshot_resolve", Api.SEMANTIC_SNAPSHOT_RESOLVE),
                entry("BtsNativeApi.semantic_snapshot_annotate", Api.SEMANTIC_SNAPSHOT_ANNOTATE),
                entry("BtsNativeApi.semantic_snapshot_policy", Api.SEMANTIC_SNAPSHOT_POLICY),
                entry("BtsReplanSettings.size", ReplanSettings.SIZE),
                entry("BtsReplanSettings.struct_size", ReplanSettings.STRUCT_SIZE),
                entry("BtsReplanSettings.struct_version", ReplanSettings.STRUCT_VERSION),
                entry("BtsReplanSettings.maximum_validated_segments", ReplanSettings.MAXIMUM_VALIDATED_SEGMENTS),
                entry("BtsReplanSettings.maximum_repair_candidates", ReplanSettings.MAXIMUM_REPAIR_CANDIDATES),
                entry("BtsReplanSettings.enable_partial_replan", ReplanSettings.ENABLE_PARTIAL_REPLAN),
                entry("BtsReplanSettings.reserved", ReplanSettings.RESERVED),
                entry("BtsReplanInfo.size", ReplanInfo.SIZE),
                entry("BtsReplanInfo.struct_size", ReplanInfo.STRUCT_SIZE),
                entry("BtsReplanInfo.struct_version", ReplanInfo.STRUCT_VERSION),
                entry("BtsReplanInfo.level", ReplanInfo.LEVEL),
                entry("BtsReplanInfo.status", ReplanInfo.STATUS),
                entry("BtsReplanInfo.rejoin_point_index", ReplanInfo.REJOIN_POINT_INDEX),
                entry("BtsReplanInfo.validated_segments", ReplanInfo.VALIDATED_SEGMENTS),
                entry("BtsReplanInfo.repair_candidates_evaluated", ReplanInfo.REPAIR_CANDIDATES_EVALUATED),
                entry("BtsReplanInfo.reused_path_points", ReplanInfo.REUSED_PATH_POINTS),
                entry("BtsReplanInfo.searched_nodes", ReplanInfo.SEARCHED_NODES),
                entry("BtsReplanInfo.has_path", ReplanInfo.HAS_PATH),
                entry("BtsReplanInfo.reserved", ReplanInfo.RESERVED),
                entry("BtsNativeApi.provider_info", Api.PROVIDER_INFO),
                entry("BtsNativeApi.provider_query_capabilities", Api.PROVIDER_QUERY_CAPABILITIES),
                entry("BtsNativeApi.provider_inspect", Api.PROVIDER_INSPECT),
                entry("BtsNativeApi.provider_capture_constraint", Api.PROVIDER_CAPTURE_CONSTRAINT),
                entry("BtsNativeApi.constraint_destroy", Api.CONSTRAINT_DESTROY),
                entry("BtsNativeApi.constraint_stamp", Api.CONSTRAINT_STAMP),
                entry("BtsNativeApi.constraint_contains", Api.CONSTRAINT_CONTAINS),
                entry("BtsNativeApi.constraint_permits_segment", Api.CONSTRAINT_PERMITS_SEGMENT),
                entry("BtsNativeApi.constraint_preferred_room", Api.CONSTRAINT_PREFERRED_ROOM),
                entry("BtsNativeApi.provider_estimate", Api.PROVIDER_ESTIMATE),
                entry("BtsNativeApi.estimate_destroy", Api.ESTIMATE_DESTROY),
                entry("BtsNativeApi.estimate_info", Api.ESTIMATE_INFO),
                entry("BtsNativeApi.estimate_path", Api.ESTIMATE_PATH),
                entry("BtsNativeApi.estimate_message", Api.ESTIMATE_MESSAGE),
                entry("BtsProviderInfo.size", ProviderInfo.SIZE),
                entry("BtsProviderInfo.struct_size", ProviderInfo.STRUCT_SIZE),
                entry("BtsProviderInfo.struct_version", ProviderInfo.STRUCT_VERSION),
                entry("BtsProviderInfo.domain", ProviderInfo.DOMAIN),
                entry("BtsProviderInfo.bounds", ProviderInfo.BOUNDS),
                entry("BtsProviderInfo.revision", ProviderInfo.REVISION),
                entry("BtsProviderInfo.query_revision", ProviderInfo.QUERY_REVISION),
                entry("BtsProviderInfo.valid", ProviderInfo.VALID),
                entry("BtsProviderInfo.has_query_revision", ProviderInfo.HAS_QUERY_REVISION),
                entry("BtsEstimateInfo.size", EstimateInfo.SIZE),
                entry("BtsEstimateInfo.struct_size", EstimateInfo.STRUCT_SIZE),
                entry("BtsEstimateInfo.struct_version", EstimateInfo.STRUCT_VERSION),
                entry("BtsEstimateInfo.status", EstimateInfo.STATUS),
                entry("BtsEstimateInfo.cost", EstimateInfo.COST),
                entry("BtsEstimateInfo.endpoint", EstimateInfo.ENDPOINT),
                entry("BtsEstimateInfo.endpoint_projection_tolerance", EstimateInfo.ENDPOINT_PROJECTION_TOLERANCE),
                entry("BtsEstimateInfo.has_path", EstimateInfo.HAS_PATH),
                entry("BtsEstimateInfo.reserved", EstimateInfo.RESERVED),
                entry("BtsNativeApi.retained_budget_create", Api.RETAINED_BUDGET_CREATE),
                entry("BtsNativeApi.retained_budget_destroy", Api.RETAINED_BUDGET_DESTROY),
                entry("BtsNativeApi.retained_budget_info", Api.RETAINED_BUDGET_INFO),
                entry("BtsNativeApi.occlusion_create", Api.OCCLUSION_CREATE),
                entry("BtsNativeApi.occlusion_destroy", Api.OCCLUSION_DESTROY),
                entry("BtsNativeApi.occlusion_update", Api.OCCLUSION_UPDATE),
                entry("BtsNativeApi.occlusion_update_shape", Api.OCCLUSION_UPDATE_SHAPE),
                entry("BtsNativeApi.occlusion_clear", Api.OCCLUSION_CLEAR),
                entry("BtsNativeApi.occlusion_info", Api.OCCLUSION_INFO),
                entry("BtsNativeApi.occlusion_copy_voxels", Api.OCCLUSION_COPY_VOXELS),
                entry("BtsRetainedBudgetInfo.size", RetainedBudgetInfo.SIZE),
                entry("BtsRetainedBudgetInfo.struct_size", RetainedBudgetInfo.STRUCT_SIZE),
                entry("BtsRetainedBudgetInfo.struct_version", RetainedBudgetInfo.STRUCT_VERSION),
                entry("BtsRetainedBudgetInfo.maximum_bytes", RetainedBudgetInfo.MAXIMUM_BYTES),
                entry("BtsRetainedBudgetInfo.used_bytes", RetainedBudgetInfo.USED_BYTES),
                entry("BtsOcclusionInfo.size", OcclusionInfo.SIZE),
                entry("BtsOcclusionInfo.struct_size", OcclusionInfo.STRUCT_SIZE),
                entry("BtsOcclusionInfo.struct_version", OcclusionInfo.STRUCT_VERSION),
                entry("BtsOcclusionInfo.volume_id", OcclusionInfo.VOLUME_ID),
                entry("BtsOcclusionInfo.voxel_count", OcclusionInfo.VOXEL_COUNT),
                entry("BtsNativeApi.modifiers_create", Api.MODIFIERS_CREATE),
                entry("BtsNativeApi.modifiers_destroy", Api.MODIFIERS_DESTROY),
                entry("BtsNativeApi.modifiers_add", Api.MODIFIERS_ADD),
                entry("BtsNativeApi.modifiers_update", Api.MODIFIERS_UPDATE),
                entry("BtsNativeApi.modifiers_remove", Api.MODIFIERS_REMOVE),
                entry("BtsNativeApi.modifiers_clear", Api.MODIFIERS_CLEAR),
                entry("BtsNativeApi.modifiers_revision", Api.MODIFIERS_REVISION),
                entry("BtsNativeApi.modifiers_path_affected", Api.MODIFIERS_PATH_AFFECTED),
                entry("BtsNativeApi.modifiers_snapshot", Api.MODIFIERS_SNAPSHOT),
                entry("BtsNativeApi.modifier_snapshot_destroy", Api.MODIFIER_SNAPSHOT_DESTROY),
                entry("BtsNativeApi.modifier_snapshot_info", Api.MODIFIER_SNAPSHOT_INFO),
                entry("BtsNativeApi.modifier_snapshot_volume", Api.MODIFIER_SNAPSHOT_VOLUME),
                entry("BtsNativeApi.modifier_snapshot_sample", Api.MODIFIER_SNAPSHOT_SAMPLE),
                entry("BtsNativeApi.modifier_snapshot_policy", Api.MODIFIER_SNAPSHOT_POLICY),
                entry("BtsNativeApi.query_policy_retain", Api.QUERY_POLICY_RETAIN),
                entry("BtsNativeApi.query_policy_evaluate", Api.QUERY_POLICY_EVALUATE),
                entry("BtsModifierVolume.size", ModifierVolume.SIZE),
                entry("BtsModifierVolume.struct_size", ModifierVolume.STRUCT_SIZE),
                entry("BtsModifierVolume.struct_version", ModifierVolume.STRUCT_VERSION),
                entry("BtsModifierVolume.id", ModifierVolume.ID),
                entry("BtsModifierVolume.bounds", ModifierVolume.BOUNDS),
                entry("BtsModifierVolume.cost_multiplier", ModifierVolume.COST_MULTIPLIER),
                entry("BtsModifierVolume.usage_flags", ModifierVolume.USAGE_FLAGS),
                entry("BtsModifierVolume.enabled", ModifierVolume.ENABLED),
                entry("BtsModifierVolume.reserved", ModifierVolume.RESERVED),
                entry("BtsUsagePolicy.size", UsagePolicy.SIZE),
                entry("BtsUsagePolicy.struct_size", UsagePolicy.STRUCT_SIZE),
                entry("BtsUsagePolicy.struct_version", UsagePolicy.STRUCT_VERSION),
                entry("BtsUsagePolicy.allowed", UsagePolicy.ALLOWED),
                entry("BtsUsagePolicy.required", UsagePolicy.REQUIRED),
                entry("BtsUsagePolicy.blocked", UsagePolicy.BLOCKED),
                entry("BtsModifierSnapshotInfo.size", ModifierSnapshotInfo.SIZE),
                entry("BtsModifierSnapshotInfo.struct_size", ModifierSnapshotInfo.STRUCT_SIZE),
                entry("BtsModifierSnapshotInfo.struct_version", ModifierSnapshotInfo.STRUCT_VERSION),
                entry("BtsModifierSnapshotInfo.revision", ModifierSnapshotInfo.REVISION),
                entry("BtsModifierSnapshotInfo.count", ModifierSnapshotInfo.COUNT),
                entry("BtsNativeApi.resolution_create", Api.RESOLUTION_CREATE),
                entry("BtsNativeApi.resolution_destroy", Api.RESOLUTION_DESTROY),
                entry("BtsNativeApi.resolution_build", Api.RESOLUTION_BUILD),
                entry("BtsNativeApi.resolution_find_path", Api.RESOLUTION_FIND_PATH),
                entry("BtsNativeApi.resolution_clear", Api.RESOLUTION_CLEAR),
                entry("BtsNativeApi.resolution_info", Api.RESOLUTION_INFO),
                entry("BtsNativeApi.resolution_region", Api.RESOLUTION_REGION),
                entry("BtsNativeApi.resolution_provider", Api.RESOLUTION_PROVIDER),
                entry("BtsNativeApi.resolution_provider_at", Api.RESOLUTION_PROVIDER_AT),
                entry("BtsResolutionSettings.size", ResolutionSettings.SIZE),
                entry("BtsResolutionSettings.struct_size", ResolutionSettings.STRUCT_SIZE),
                entry("BtsResolutionSettings.struct_version", ResolutionSettings.STRUCT_VERSION),
                entry("BtsResolutionSettings.maximum_regions", ResolutionSettings.MAXIMUM_REGIONS),
                entry("BtsResolutionSettings.maximum_connection_gap", ResolutionSettings.MAXIMUM_CONNECTION_GAP),
                entry("BtsResolutionSettings.reject_overlaps", ResolutionSettings.REJECT_OVERLAPS),
                entry("BtsResolutionRegion.size", ResolutionRegion.SIZE),
                entry("BtsResolutionRegion.struct_size", ResolutionRegion.STRUCT_SIZE),
                entry("BtsResolutionRegion.struct_version", ResolutionRegion.STRUCT_VERSION),
                entry("BtsResolutionRegion.volume", ResolutionRegion.VOLUME),
                entry("BtsResolutionRegion.name", ResolutionRegion.NAME),
                entry("BtsResolutionRegion.name_length", ResolutionRegion.NAME_LENGTH),
                entry("BtsResolutionBuildResult.size", ResolutionBuildResult.SIZE),
                entry("BtsResolutionBuildResult.struct_size", ResolutionBuildResult.STRUCT_SIZE),
                entry("BtsResolutionBuildResult.struct_version", ResolutionBuildResult.STRUCT_VERSION),
                entry("BtsResolutionBuildResult.status", ResolutionBuildResult.STATUS),
                entry("BtsResolutionBuildResult.reserved", ResolutionBuildResult.RESERVED),
                entry("BtsResolutionBuildResult.built_regions", ResolutionBuildResult.BUILT_REGIONS),
                entry("BtsResolutionBuildResult.message", ResolutionBuildResult.MESSAGE),
                entry("BtsResolutionInfo.size", ResolutionInfo.SIZE),
                entry("BtsResolutionInfo.struct_size", ResolutionInfo.STRUCT_SIZE),
                entry("BtsResolutionInfo.struct_version", ResolutionInfo.STRUCT_VERSION),
                entry("BtsResolutionInfo.region_count", ResolutionInfo.REGION_COUNT),
                entry("BtsResolutionInfo.generation", ResolutionInfo.GENERATION),
                entry("BtsNavigationTransitionGenerationSettings.size", TransitionGenerationSettings.SIZE),
                entry(
                        "BtsNavigationTransitionGenerationSettings.struct_size",
                        TransitionGenerationSettings.STRUCT_SIZE),
                entry(
                        "BtsNavigationTransitionGenerationSettings.struct_version",
                        TransitionGenerationSettings.STRUCT_VERSION),
                entry(
                        "BtsNavigationTransitionGenerationSettings.maximum_gap",
                        TransitionGenerationSettings.MAXIMUM_GAP),
                entry(
                        "BtsNavigationTransitionGenerationSettings.endpoint_inset",
                        TransitionGenerationSettings.ENDPOINT_INSET),
                entry(
                        "BtsNavigationTransitionGenerationSettings.base_traversal_cost",
                        TransitionGenerationSettings.BASE_TRAVERSAL_COST),
                entry(
                        "BtsNavigationTransitionGenerationSettings.cost_per_unit",
                        TransitionGenerationSettings.COST_PER_UNIT),
                entry(
                        "BtsNavigationTransitionGenerationSettings.maximum_provider_pairs",
                        TransitionGenerationSettings.MAXIMUM_PROVIDER_PAIRS),
                entry(
                        "BtsNavigationTransitionGenerationSettings.maximum_generated_transitions",
                        TransitionGenerationSettings.MAXIMUM_GENERATED_TRANSITIONS),
                entry("BtsNavigationTransitionGenerationSettings.action", TransitionGenerationSettings.ACTION),
                entry(
                        "BtsNavigationTransitionGenerationSettings.bidirectional",
                        TransitionGenerationSettings.BIDIRECTIONAL),
                entry(
                        "BtsNavigationTransitionGenerationSettings.validate_endpoints",
                        TransitionGenerationSettings.VALIDATE_ENDPOINTS),
                entry(
                        "BtsNavigationTransitionGenerationSettings.require_matching_domains",
                        TransitionGenerationSettings.REQUIRE_MATCHING_DOMAINS),
                entry("BtsNavigationTransitionGenerationSettings.reserved", TransitionGenerationSettings.RESERVED),
                entry("BtsSurfaceStreamingSettings.size", SurfaceStreamingSettings.SIZE),
                entry("BtsSurfaceStreamingSettings.struct_size", SurfaceStreamingSettings.STRUCT_SIZE),
                entry("BtsSurfaceStreamingSettings.struct_version", SurfaceStreamingSettings.STRUCT_VERSION),
                entry(
                        "BtsSurfaceStreamingSettings.maximum_loaded_tiles",
                        SurfaceStreamingSettings.MAXIMUM_LOADED_TILES),
                entry("BtsSurfaceStreamingSettings.memory_budget_bytes", SurfaceStreamingSettings.MEMORY_BUDGET_BYTES),
                entry("BtsSurfaceStreamingSettings.transitions", SurfaceStreamingSettings.TRANSITIONS),
                entry("BtsSurfaceTileSettings.size", SurfaceTileSettings.SIZE),
                entry("BtsSurfaceTileSettings.struct_size", SurfaceTileSettings.STRUCT_SIZE),
                entry("BtsSurfaceTileSettings.struct_version", SurfaceTileSettings.STRUCT_VERSION),
                entry("BtsSurfaceTileSettings.id", SurfaceTileSettings.ID),
                entry("BtsSurfaceTileSettings.bounds", SurfaceTileSettings.BOUNDS),
                entry("BtsSurfaceTileSettings.estimated_bytes", SurfaceTileSettings.ESTIMATED_BYTES),
                entry("BtsSurfaceTileSettings.build", SurfaceTileSettings.BUILD),
                entry("BtsSurfaceTileSettings.user_data", SurfaceTileSettings.USER_DATA),
                entry("BtsSurfaceTileSettings.load", SurfaceTileSettings.LOAD),
                entry("BtsSurfaceTileSettings.retain", SurfaceTileSettings.RETAIN),
                entry("BtsSurfaceTileSettings.release", SurfaceTileSettings.RELEASE),
                entry("BtsSurfaceStreamingStats.size", SurfaceStreamingStats.SIZE),
                entry("BtsSurfaceStreamingStats.struct_size", SurfaceStreamingStats.STRUCT_SIZE),
                entry("BtsSurfaceStreamingStats.struct_version", SurfaceStreamingStats.STRUCT_VERSION),
                entry("BtsSurfaceStreamingStats.registered_tiles", SurfaceStreamingStats.REGISTERED_TILES),
                entry("BtsSurfaceStreamingStats.loaded_tiles", SurfaceStreamingStats.LOADED_TILES),
                entry("BtsSurfaceStreamingStats.loaded_bytes", SurfaceStreamingStats.LOADED_BYTES),
                entry("BtsSurfaceStreamingStats.load_count", SurfaceStreamingStats.LOAD_COUNT),
                entry("BtsSurfaceStreamingStats.unload_count", SurfaceStreamingStats.UNLOAD_COUNT),
                entry("BtsSurfaceStreamingStats.rebuild_count", SurfaceStreamingStats.REBUILD_COUNT),
                entry("BtsSurfaceStreamingStats.failed_build_count", SurfaceStreamingStats.FAILED_BUILD_COUNT),
                entry("BtsSurfaceProjection.size", SurfaceProjection.SIZE),
                entry("BtsSurfaceProjection.struct_size", SurfaceProjection.STRUCT_SIZE),
                entry("BtsSurfaceProjection.struct_version", SurfaceProjection.STRUCT_VERSION),
                entry("BtsSurfaceProjection.patch", SurfaceProjection.PATCH),
                entry("BtsSurfaceProjection.position", SurfaceProjection.POSITION),
                entry("BtsSurfaceProjection.normal", SurfaceProjection.NORMAL),
                entry("BtsSurfaceProjection.distance", SurfaceProjection.DISTANCE),
                entry("BtsSurfaceProjection.found", SurfaceProjection.FOUND),
                entry("BtsNativeApi.streaming_route", Api.STREAMING_ROUTE),
                entry("BtsNativeApi.connectivity_create", Api.CONNECTIVITY_CREATE),
                entry("BtsNativeApi.connectivity_destroy", Api.CONNECTIVITY_DESTROY),
                entry("BtsNativeApi.connectivity_rebuild", Api.CONNECTIVITY_REBUILD),
                entry("BtsNativeApi.connectivity_clear", Api.CONNECTIVITY_CLEAR),
                entry("BtsNativeApi.connectivity_get_info", Api.CONNECTIVITY_GET_INFO),
                entry("BtsNativeApi.connectivity_copy_nodes", Api.CONNECTIVITY_COPY_NODES),
                entry("BtsNativeApi.connectivity_copy_portals", Api.CONNECTIVITY_COPY_PORTALS),
                entry("BtsNativeApi.connectivity_route_nodes", Api.CONNECTIVITY_ROUTE_NODES),
                entry("BtsNativeApi.connectivity_route_points", Api.CONNECTIVITY_ROUTE_POINTS),
                entry("BtsNativeApi.coarse_route_destroy", Api.COARSE_ROUTE_DESTROY),
                entry("BtsNativeApi.coarse_route_get_info", Api.COARSE_ROUTE_GET_INFO),
                entry("BtsNativeApi.coarse_route_copy_nodes", Api.COARSE_ROUTE_COPY_NODES),
                entry("BtsNativeApi.coarse_route_copy_portals", Api.COARSE_ROUTE_COPY_PORTALS),
                entry("BtsNavigationTopologyNode.size", TopologyNode.SIZE),
                entry("BtsNavigationTopologyNode.id", TopologyNode.ID),
                entry("BtsNavigationTopologyNode.bounds", TopologyNode.BOUNDS),
                entry("BtsNavigationTopologyPortal.size", TopologyPortal.SIZE),
                entry("BtsNavigationTopologyPortal.to", TopologyPortal.TO),
                entry("BtsNavigationTopologyPortal.exit", TopologyPortal.EXIT),
                entry("BtsNavigationTopologyPortal.entry", TopologyPortal.ENTRY),
                entry("BtsNavigationTopologyPortal.traversal_cost", TopologyPortal.TRAVERSAL_COST),
                entry("BtsNavigationTopologyPortal.reserved", TopologyPortal.RESERVED),
                entry("BtsNavigationTopologyPortal.user_data", TopologyPortal.USER_DATA),
                entry("BtsNavigationTopologyPortal.from", TopologyPortal.FROM),
                entry("BtsNavigationConnectivityInput.size", ConnectivityInput.SIZE),
                entry("BtsNavigationConnectivityInput.struct_size", ConnectivityInput.STRUCT_SIZE),
                entry("BtsNavigationConnectivityInput.struct_version", ConnectivityInput.STRUCT_VERSION),
                entry(
                        "BtsNavigationConnectivityInput.maximum_connection_gap",
                        ConnectivityInput.MAXIMUM_CONNECTION_GAP),
                entry("BtsNavigationConnectivityInput.mode", ConnectivityInput.MODE),
                entry("BtsNavigationConnectivityInput.node_count", ConnectivityInput.NODE_COUNT),
                entry("BtsNavigationConnectivityInput.nodes", ConnectivityInput.NODES),
                entry("BtsNavigationConnectivityInput.portal_count", ConnectivityInput.PORTAL_COUNT),
                entry("BtsNavigationConnectivityInput.portals", ConnectivityInput.PORTALS),
                entry("BtsNavigationTopologyInfo.size", TopologyInfo.SIZE),
                entry("BtsNavigationTopologyInfo.struct_size", TopologyInfo.STRUCT_SIZE),
                entry("BtsNavigationTopologyInfo.struct_version", TopologyInfo.STRUCT_VERSION),
                entry("BtsNavigationTopologyInfo.node_count", TopologyInfo.NODE_COUNT),
                entry("BtsNavigationTopologyInfo.portal_count", TopologyInfo.PORTAL_COUNT),
                entry("BtsNavigationTopologyInfo.generation", TopologyInfo.GENERATION),
                entry("BtsNavigationCoarseRouteInfo.size", CoarseRouteInfo.SIZE),
                entry("BtsNavigationCoarseRouteInfo.struct_size", CoarseRouteInfo.STRUCT_SIZE),
                entry("BtsNavigationCoarseRouteInfo.struct_version", CoarseRouteInfo.STRUCT_VERSION),
                entry("BtsNavigationCoarseRouteInfo.node_count", CoarseRouteInfo.NODE_COUNT),
                entry("BtsNavigationCoarseRouteInfo.portal_count", CoarseRouteInfo.PORTAL_COUNT),
                entry("BtsNavigationCoarseRouteInfo.generation", CoarseRouteInfo.GENERATION),
                entry("BtsNavigationCoarseRouteInfo.estimated_cost", CoarseRouteInfo.ESTIMATED_COST),
                entry("BtsNavigationCoarseRouteInfo.reserved", CoarseRouteInfo.RESERVED),
                entry("BtsNativeApi.chunk_read", Api.CHUNK_READ),
                entry("BtsNativeApi.chunk_write", Api.CHUNK_WRITE),
                entry("BtsNativeApi.chunk_get_info", Api.CHUNK_GET_INFO),
                entry("BtsNativeApi.chunk_get_volume", Api.CHUNK_GET_VOLUME),
                entry("BtsNativeApi.chunk_add_volume", Api.CHUNK_ADD_VOLUME),
                entry("BtsNativeApi.chunk_clear_volumes", Api.CHUNK_CLEAR_VOLUMES),
                entry("BtsNativeApi.chunk_set_boundaries", Api.CHUNK_SET_BOUNDARIES),
                entry("BtsNativeApi.chunk_get_boundary", Api.CHUNK_GET_BOUNDARY),
                entry("BtsNativeApi.chunk_replace_occupied", Api.CHUNK_REPLACE_OCCUPIED),
                entry("BtsNativeApi.world_archive_create", Api.WORLD_ARCHIVE_CREATE),
                entry("BtsNativeApi.world_archive_destroy", Api.WORLD_ARCHIVE_DESTROY),
                entry("BtsNativeApi.world_archive_read", Api.WORLD_ARCHIVE_READ),
                entry("BtsNativeApi.world_archive_write", Api.WORLD_ARCHIVE_WRITE),
                entry("BtsNativeApi.world_archive_add_chunk", Api.WORLD_ARCHIVE_ADD_CHUNK),
                entry("BtsNativeApi.world_archive_prepare", Api.WORLD_ARCHIVE_PREPARE),
                entry("BtsNativeApi.world_archive_add_delta", Api.WORLD_ARCHIVE_ADD_DELTA),
                entry("BtsNativeApi.world_archive_apply_deltas", Api.WORLD_ARCHIVE_APPLY_DELTAS),
                entry("BtsNativeApi.world_archive_install", Api.WORLD_ARCHIVE_INSTALL),
                entry("BtsNativeApi.world_archive_clear", Api.WORLD_ARCHIVE_CLEAR),
                entry("BtsNativeApi.world_archive_get_info", Api.WORLD_ARCHIVE_GET_INFO),
                entry("BtsNativeApi.world_archive_get_chunk", Api.WORLD_ARCHIVE_GET_CHUNK),
                entry("BtsNativeApi.world_archive_get_delta", Api.WORLD_ARCHIVE_GET_DELTA),
                entry("BtsNavigationReadStream.size", ReadStream.SIZE),
                entry("BtsNavigationReadStream.struct_size", ReadStream.STRUCT_SIZE),
                entry("BtsNavigationReadStream.struct_version", ReadStream.STRUCT_VERSION),
                entry("BtsNavigationReadStream.user_data", ReadStream.USER_DATA),
                entry("BtsNavigationReadStream.read", ReadStream.READ),
                entry("BtsNavigationReadStream.data", ReadStream.DATA),
                entry("BtsNavigationReadStream.data_size", ReadStream.DATA_SIZE),
                entry("BtsNavigationWriteStream.size", WriteStream.SIZE),
                entry("BtsNavigationWriteStream.struct_size", WriteStream.STRUCT_SIZE),
                entry("BtsNavigationWriteStream.struct_version", WriteStream.STRUCT_VERSION),
                entry("BtsNavigationWriteStream.user_data", WriteStream.USER_DATA),
                entry("BtsNavigationWriteStream.write", WriteStream.WRITE),
                entry("BtsNavigationChunkLimits.size", ChunkLimits.SIZE),
                entry("BtsNavigationChunkLimits.struct_size", ChunkLimits.STRUCT_SIZE),
                entry("BtsNavigationChunkLimits.struct_version", ChunkLimits.STRUCT_VERSION),
                entry("BtsNavigationChunkLimits.maximum_volumes", ChunkLimits.MAXIMUM_VOLUMES),
                entry("BtsNavigationChunkLimits.maximum_boundary_voxels", ChunkLimits.MAXIMUM_BOUNDARY_VOXELS),
                entry("BtsNavigationChunkLimits.maximum_adjacency_entries", ChunkLimits.MAXIMUM_ADJACENCY_ENTRIES),
                entry("BtsNavigationChunkLimits.maximum_voxel_count", ChunkLimits.MAXIMUM_VOXEL_COUNT),
                entry(
                        "BtsNavigationChunkLimits.maximum_occupied_voxel_count",
                        ChunkLimits.MAXIMUM_OCCUPIED_VOXEL_COUNT),
                entry("BtsNavigationWorldArchiveLimits.size", WorldArchiveLimits.SIZE),
                entry("BtsNavigationWorldArchiveLimits.struct_size", WorldArchiveLimits.STRUCT_SIZE),
                entry("BtsNavigationWorldArchiveLimits.struct_version", WorldArchiveLimits.STRUCT_VERSION),
                entry(
                        "BtsNavigationWorldArchiveLimits.maximum_archive_bytes",
                        WorldArchiveLimits.MAXIMUM_ARCHIVE_BYTES),
                entry("BtsNavigationWorldArchiveLimits.maximum_chunks", WorldArchiveLimits.MAXIMUM_CHUNKS),
                entry("BtsNavigationWorldArchiveLimits.maximum_deltas", WorldArchiveLimits.MAXIMUM_DELTAS),
                entry("BtsNavigationWorldArchiveLimits.maximum_delta_voxels", WorldArchiveLimits.MAXIMUM_DELTA_VOXELS),
                entry("BtsNavigationWorldArchiveLimits.chunk_limits", WorldArchiveLimits.CHUNK_LIMITS),
                entry("BtsNavigationChunkBuildSettings.size", ChunkBuildSettings.SIZE),
                entry("BtsNavigationChunkBuildSettings.struct_size", ChunkBuildSettings.STRUCT_SIZE),
                entry("BtsNavigationChunkBuildSettings.struct_version", ChunkBuildSettings.STRUCT_VERSION),
                entry(
                        "BtsNavigationChunkBuildSettings.maximum_connection_gap",
                        ChunkBuildSettings.MAXIMUM_CONNECTION_GAP),
                entry("BtsNavigationChunkBuildSettings.reserved", ChunkBuildSettings.RESERVED),
                entry(
                        "BtsNavigationChunkBuildSettings.maximum_boundary_voxels_per_chunk",
                        ChunkBuildSettings.MAXIMUM_BOUNDARY_VOXELS_PER_CHUNK),
                entry(
                        "BtsNavigationChunkBuildSettings.maximum_neighbours_per_voxel",
                        ChunkBuildSettings.MAXIMUM_NEIGHBOURS_PER_VOXEL),
                entry("BtsNavigationChunkBuildSettings.worker_count", ChunkBuildSettings.WORKER_COUNT),
                entry("BtsNavigationChunkBuildStats.size", ChunkBuildStats.SIZE),
                entry("BtsNavigationChunkBuildStats.struct_size", ChunkBuildStats.STRUCT_SIZE),
                entry("BtsNavigationChunkBuildStats.struct_version", ChunkBuildStats.STRUCT_VERSION),
                entry("BtsNavigationChunkBuildStats.chunks", ChunkBuildStats.CHUNKS),
                entry("BtsNavigationChunkBuildStats.chunks_evaluated", ChunkBuildStats.CHUNKS_EVALUATED),
                entry("BtsNavigationChunkBuildStats.chunks_rebuilt", ChunkBuildStats.CHUNKS_REBUILT),
                entry("BtsNavigationChunkBuildStats.chunks_reused", ChunkBuildStats.CHUNKS_REUSED),
                entry("BtsNavigationChunkBuildStats.volumes", ChunkBuildStats.VOLUMES),
                entry("BtsNavigationChunkBuildStats.boundary_voxels", ChunkBuildStats.BOUNDARY_VOXELS),
                entry("BtsNavigationChunkBuildStats.connections", ChunkBuildStats.CONNECTIONS),
                entry("BtsNavigationChunkBuildStats.spatial_buckets", ChunkBuildStats.SPATIAL_BUCKETS),
                entry("BtsNavigationChunkBuildStats.candidate_pairs_tested", ChunkBuildStats.CANDIDATE_PAIRS_TESTED),
                entry("BtsNavigationChunkBuildStats.workers_used", ChunkBuildStats.WORKERS_USED),
                entry("BtsNavigationChunkUpdateStats.size", ChunkUpdateStats.SIZE),
                entry("BtsNavigationChunkUpdateStats.struct_size", ChunkUpdateStats.STRUCT_SIZE),
                entry("BtsNavigationChunkUpdateStats.struct_version", ChunkUpdateStats.STRUCT_VERSION),
                entry("BtsNavigationChunkUpdateStats.volumes_touched", ChunkUpdateStats.VOLUMES_TOUCHED),
                entry("BtsNavigationChunkUpdateStats.voxels_changed", ChunkUpdateStats.VOXELS_CHANGED),
                entry(
                        "BtsNavigationChunkUpdateStats.hierarchy_nodes_touched",
                        ChunkUpdateStats.HIERARCHY_NODES_TOUCHED),
                entry("BtsNavigationWorldDeltaStats.size", WorldDeltaStats.SIZE),
                entry("BtsNavigationWorldDeltaStats.struct_size", WorldDeltaStats.STRUCT_SIZE),
                entry("BtsNavigationWorldDeltaStats.struct_version", WorldDeltaStats.STRUCT_VERSION),
                entry("BtsNavigationWorldDeltaStats.deltas_applied", WorldDeltaStats.DELTAS_APPLIED),
                entry("BtsNavigationWorldDeltaStats.volumes_touched", WorldDeltaStats.VOLUMES_TOUCHED),
                entry("BtsNavigationWorldDeltaStats.voxels_changed", WorldDeltaStats.VOXELS_CHANGED),
                entry("BtsNavigationWorldDeltaStats.hierarchy_nodes_touched", WorldDeltaStats.HIERARCHY_NODES_TOUCHED),
                entry("BtsNavigationChunkInfo.size", ChunkInfo.SIZE),
                entry("BtsNavigationChunkInfo.struct_size", ChunkInfo.STRUCT_SIZE),
                entry("BtsNavigationChunkInfo.struct_version", ChunkInfo.STRUCT_VERSION),
                entry("BtsNavigationChunkInfo.volume_count", ChunkInfo.VOLUME_COUNT),
                entry("BtsNavigationChunkInfo.boundary_count", ChunkInfo.BOUNDARY_COUNT),
                entry("BtsNavigationChunkInfo.bounds", ChunkInfo.BOUNDS),
                entry("BtsNavigationChunkInfo.has_bounds", ChunkInfo.HAS_BOUNDS),
                entry("BtsNavigationChunkInfo.reserved", ChunkInfo.RESERVED),
                entry("BtsNavigationChunkAdjacentVoxel.size", ChunkAdjacentVoxel.SIZE),
                entry("BtsNavigationChunkAdjacentVoxel.volume", ChunkAdjacentVoxel.VOLUME),
                entry("BtsNavigationChunkAdjacentVoxel.spatial_code", ChunkAdjacentVoxel.SPATIAL_CODE),
                entry("BtsNavigationChunkBoundaryVoxel.size", ChunkBoundaryVoxel.SIZE),
                entry("BtsNavigationChunkBoundaryVoxel.spatial_code", ChunkBoundaryVoxel.SPATIAL_CODE),
                entry("BtsNavigationChunkBoundaryVoxel.volume_index", ChunkBoundaryVoxel.VOLUME_INDEX),
                entry("BtsNavigationChunkBoundaryVoxel.layer", ChunkBoundaryVoxel.LAYER),
                entry("BtsNavigationChunkBoundaryVoxel.boundary_faces", ChunkBoundaryVoxel.BOUNDARY_FACES),
                entry("BtsNavigationChunkBoundaryVoxel.navigable", ChunkBoundaryVoxel.NAVIGABLE),
                entry("BtsNavigationChunkBoundaryVoxel.reserved", ChunkBoundaryVoxel.RESERVED),
                entry("BtsNavigationChunkBoundaryVoxel.adjacency_count", ChunkBoundaryVoxel.ADJACENCY_COUNT),
                entry("BtsNavigationChunkBoundaryVoxel.adjacent", ChunkBoundaryVoxel.ADJACENT),
                entry("BtsNavigationWorldChunkRecord.size", WorldChunkRecord.SIZE),
                entry("BtsNavigationWorldChunkRecord.id", WorldChunkRecord.ID),
                entry("BtsNavigationWorldChunkRecord.estimated_bytes", WorldChunkRecord.ESTIMATED_BYTES),
                entry("BtsNavigationWorldChunkRecord.data", WorldChunkRecord.DATA),
                entry("BtsNavigationWorldDelta.size", WorldDelta.SIZE),
                entry("BtsNavigationWorldDelta.sequence", WorldDelta.SEQUENCE),
                entry("BtsNavigationWorldDelta.chunk", WorldDelta.CHUNK),
                entry("BtsNavigationWorldDelta.bounds", WorldDelta.BOUNDS),
                entry("BtsNavigationWorldDelta.occupied_count", WorldDelta.OCCUPIED_COUNT),
                entry("BtsNavigationWorldDelta.occupied", WorldDelta.OCCUPIED),
                entry("BtsNavigationWorldArchiveInfo.size", WorldArchiveInfo.SIZE),
                entry("BtsNavigationWorldArchiveInfo.struct_size", WorldArchiveInfo.STRUCT_SIZE),
                entry("BtsNavigationWorldArchiveInfo.struct_version", WorldArchiveInfo.STRUCT_VERSION),
                entry("BtsNavigationWorldArchiveInfo.chunk_count", WorldArchiveInfo.CHUNK_COUNT),
                entry("BtsNavigationWorldArchiveInfo.delta_count", WorldArchiveInfo.DELTA_COUNT),
                entry("BtsNativeApi.chunk_create", Api.CHUNK_CREATE),
                entry("BtsNativeApi.chunk_destroy", Api.CHUNK_DESTROY),
                entry("BtsNativeApi.chunk_load_complete", Api.CHUNK_LOAD_COMPLETE),
                entry("BtsNativeApi.streaming_create", Api.STREAMING_CREATE),
                entry("BtsNativeApi.streaming_destroy", Api.STREAMING_DESTROY),
                entry("BtsNativeApi.streaming_register_chunk", Api.STREAMING_REGISTER_CHUNK),
                entry("BtsNativeApi.streaming_unregister_chunk", Api.STREAMING_UNREGISTER_CHUNK),
                entry("BtsNativeApi.streaming_add_invoker", Api.STREAMING_ADD_INVOKER),
                entry("BtsNativeApi.streaming_update_invoker", Api.STREAMING_UPDATE_INVOKER),
                entry("BtsNativeApi.streaming_remove_invoker", Api.STREAMING_REMOVE_INVOKER),
                entry("BtsNativeApi.streaming_update", Api.STREAMING_UPDATE),
                entry("BtsNativeApi.streaming_clear", Api.STREAMING_CLEAR),
                entry("BtsNativeApi.streaming_get_stats", Api.STREAMING_GET_STATS),
                entry("BtsNativeApi.streaming_loaded_chunks", Api.STREAMING_LOADED_CHUNKS),
                entry("BtsNativeApi.streaming_capture_snapshot", Api.STREAMING_CAPTURE_SNAPSHOT),
                entry("BtsNavigationStreamingSettings.size", StreamingSettings.SIZE),
                entry("BtsNavigationStreamingSettings.struct_size", StreamingSettings.STRUCT_SIZE),
                entry("BtsNavigationStreamingSettings.struct_version", StreamingSettings.STRUCT_VERSION),
                entry("BtsNavigationStreamingSettings.maximum_loaded_chunks", StreamingSettings.MAXIMUM_LOADED_CHUNKS),
                entry("BtsNavigationStreamingSettings.memory_budget_bytes", StreamingSettings.MEMORY_BUDGET_BYTES),
                entry(
                        "BtsNavigationStreamingSettings.maximum_connection_gap",
                        StreamingSettings.MAXIMUM_CONNECTION_GAP),
                entry("BtsNavigationStreamingSettings.reserved", StreamingSettings.RESERVED),
                entry("BtsNavigationStreamingSettings.events", StreamingSettings.EVENTS),
                entry("BtsNavigationChunkLoaderSettings.size", ChunkLoaderSettings.SIZE),
                entry("BtsNavigationChunkLoaderSettings.struct_size", ChunkLoaderSettings.STRUCT_SIZE),
                entry("BtsNavigationChunkLoaderSettings.struct_version", ChunkLoaderSettings.STRUCT_VERSION),
                entry("BtsNavigationChunkLoaderSettings.id", ChunkLoaderSettings.ID),
                entry("BtsNavigationChunkLoaderSettings.bounds", ChunkLoaderSettings.BOUNDS),
                entry("BtsNavigationChunkLoaderSettings.estimated_bytes", ChunkLoaderSettings.ESTIMATED_BYTES),
                entry("BtsNavigationChunkLoaderSettings.user_data", ChunkLoaderSettings.USER_DATA),
                entry("BtsNavigationChunkLoaderSettings.load", ChunkLoaderSettings.LOAD),
                entry("BtsNavigationChunkLoaderSettings.retain", ChunkLoaderSettings.RETAIN),
                entry("BtsNavigationChunkLoaderSettings.release", ChunkLoaderSettings.RELEASE),
                entry("BtsNavigationStreamingInvoker.size", StreamingInvoker.SIZE),
                entry("BtsNavigationStreamingInvoker.id", StreamingInvoker.ID),
                entry("BtsNavigationStreamingInvoker.position", StreamingInvoker.POSITION),
                entry("BtsNavigationStreamingInvoker.load_radius", StreamingInvoker.LOAD_RADIUS),
                entry("BtsNavigationStreamingInvoker.unload_radius", StreamingInvoker.UNLOAD_RADIUS),
                entry("BtsNavigationStreamingInvoker.reserved", StreamingInvoker.RESERVED),
                entry("BtsNavigationStreamingStats.size", StreamingStats.SIZE),
                entry("BtsNavigationStreamingStats.struct_size", StreamingStats.STRUCT_SIZE),
                entry("BtsNavigationStreamingStats.struct_version", StreamingStats.STRUCT_VERSION),
                entry("BtsNavigationStreamingStats.registered_chunks", StreamingStats.REGISTERED_CHUNKS),
                entry("BtsNavigationStreamingStats.loaded_chunks", StreamingStats.LOADED_CHUNKS),
                entry("BtsNavigationStreamingStats.loaded_volumes", StreamingStats.LOADED_VOLUMES),
                entry("BtsNavigationStreamingStats.estimated_loaded_bytes", StreamingStats.ESTIMATED_LOADED_BYTES),
                entry("BtsNavigationStreamingStats.load_count", StreamingStats.LOAD_COUNT),
                entry("BtsNavigationStreamingStats.unload_count", StreamingStats.UNLOAD_COUNT),
                entry("BtsNavigationStreamingStats.failed_load_count", StreamingStats.FAILED_LOAD_COUNT),
                entry("BtsNativeApi.path_data_destroy", Api.PATH_DATA_DESTROY),
                entry("BtsNativeApi.path_capture_data", Api.PATH_CAPTURE_DATA),
                entry("BtsNativeApi.path_create_data", Api.PATH_CREATE_DATA),
                entry("BtsPathDataPoint.size", PathDataPoint.SIZE),
                entry("BtsPathDataPoint.position", PathDataPoint.POSITION),
                entry("BtsPathDataPoint.voxel", PathDataPoint.VOXEL),
                entry("BtsPathDataPoint.volume", PathDataPoint.VOLUME),
                entry("BtsPathDataPoint.direction", PathDataPoint.DIRECTION),
                entry("BtsPathDataPoint.facing_direction", PathDataPoint.FACING_DIRECTION),
                entry("BtsPathDataPoint.clearance", PathDataPoint.CLEARANCE),
                entry("BtsPathDataPoint.curvature", PathDataPoint.CURVATURE),
                entry("BtsPathDataPoint.recommended_speed", PathDataPoint.RECOMMENDED_SPEED),
                entry("BtsPathDataPoint.reserved", PathDataPoint.RESERVED),
                entry("BtsPathDataPoint.reference_frame", PathDataPoint.REFERENCE_FRAME),
                entry("BtsPathDataSample.size", PathDataSample.SIZE),
                entry("BtsPathDataSample.center", PathDataSample.CENTER),
                entry("BtsPathDataSample.voxel", PathDataSample.VOXEL),
                entry("BtsPathDataSample.available_radius", PathDataSample.AVAILABLE_RADIUS),
                entry("BtsPathDataSample.reserved", PathDataSample.RESERVED),
                entry("BtsPathDataSample.volume", PathDataSample.VOLUME),
                entry("BtsPathDataSample.reference_frame", PathDataSample.REFERENCE_FRAME),
                entry("BtsPathDataRevision.size", PathDataRevision.SIZE),
                entry("BtsPathDataRevision.volume", PathDataRevision.VOLUME),
                entry("BtsPathDataRevision.revision", PathDataRevision.REVISION),
                entry("BtsPathDataFrame.size", PathDataFrame.SIZE),
                entry("BtsPathDataFrame.frame", PathDataFrame.FRAME),
                entry("BtsPathDataFrame.revision", PathDataFrame.REVISION),
                entry("BtsPathDataFrame.translation", PathDataFrame.TRANSLATION),
                entry("BtsPathDataFrame.forward", PathDataFrame.FORWARD),
                entry("BtsPathDataFrame.up", PathDataFrame.UP),
                entry("BtsPathDataFrame.reserved", PathDataFrame.RESERVED),
                entry("BtsPathDataPortal.size", PathDataPortal.SIZE),
                entry("BtsPathDataPortal.from", PathDataPortal.FROM),
                entry("BtsPathDataPortal.to", PathDataPortal.TO),
                entry("BtsPathDataPortal.exit", PathDataPortal.EXIT),
                entry("BtsPathDataPortal.entry", PathDataPortal.ENTRY),
                entry("BtsPathDataPortal.traversal_cost", PathDataPortal.TRAVERSAL_COST),
                entry("BtsPathDataPortal.reserved", PathDataPortal.RESERVED),
                entry("BtsPathDataPortal.user_data", PathDataPortal.USER_DATA),
                entry("BtsPathDataPortal.path_point", PathDataPortal.PATH_POINT),
                entry("BtsPathDataDiscontinuity.size", PathDataDiscontinuity.SIZE),
                entry("BtsPathDataDiscontinuity.source", PathDataDiscontinuity.SOURCE),
                entry("BtsPathDataDiscontinuity.reference", PathDataDiscontinuity.REFERENCE),
                entry("BtsPathDataDiscontinuity.entry_path_point", PathDataDiscontinuity.ENTRY_PATH_POINT),
                entry("BtsPathDataDiscontinuity.exit_path_point", PathDataDiscontinuity.EXIT_PATH_POINT),
                entry("BtsPathDataSummary.size", PathDataSummary.SIZE),
                entry("BtsPathDataSummary.cost", PathDataSummary.COST),
                entry("BtsPathDataSummary.length", PathDataSummary.LENGTH),
                entry("BtsPathDataSummary.minimum_clearance", PathDataSummary.MINIMUM_CLEARANCE),
                entry("BtsPathDataSummary.hierarchy_layer", PathDataSummary.HIERARCHY_LAYER),
                entry("BtsPathDataSummary.expanded_nodes", PathDataSummary.EXPANDED_NODES),
                entry("BtsPathDataSummary.line_of_sight_checks", PathDataSummary.LINE_OF_SIGHT_CHECKS),
                entry("BtsPathDataSummary.volume_revision", PathDataSummary.VOLUME_REVISION),
                entry("BtsPathDataSummary.hierarchy_expanded_nodes", PathDataSummary.HIERARCHY_EXPANDED_NODES),
                entry("BtsPathDataSummary.hierarchy_fallback", PathDataSummary.HIERARCHY_FALLBACK),
                entry("BtsPathDataSummary.reserved", PathDataSummary.RESERVED),
                entry("BtsPathDataSummary.raw_point_count", PathDataSummary.RAW_POINT_COUNT),
                entry("BtsPathDataSummary.final_point_count", PathDataSummary.FINAL_POINT_COUNT),
                entry("BtsPathDataSummary.shortcut_attempts", PathDataSummary.SHORTCUT_ATTEMPTS),
                entry("BtsPathDataSummary.accepted_shortcuts", PathDataSummary.ACCEPTED_SHORTCUTS),
                entry("BtsPathDataSummary.smoothing_attempts", PathDataSummary.SMOOTHING_ATTEMPTS),
                entry("BtsPathDataSummary.accepted_smooth_segments", PathDataSummary.ACCEPTED_SMOOTH_SEGMENTS),
                entry("BtsPathDataSummary.validation_samples", PathDataSummary.VALIDATION_SAMPLES),
                entry("BtsPathDataSummary.reverted_to_raw_path", PathDataSummary.REVERTED_TO_RAW_PATH),
                entry("BtsPathDataSnapshot.size", PathDataSnapshot.SIZE),
                entry("BtsPathDataSnapshot.domain", PathDataSnapshot.DOMAIN),
                entry("BtsPathDataSnapshot.source", PathDataSnapshot.SOURCE),
                entry("BtsPathDataSnapshot.revision", PathDataSnapshot.REVISION),
                entry("BtsPathDataSnapshot.reference_frame", PathDataSnapshot.REFERENCE_FRAME),
                entry("BtsPathDataSnapshot.frame_revision", PathDataSnapshot.FRAME_REVISION),
                entry("BtsPathDataSnapshot.baked_agent_radius", PathDataSnapshot.BAKED_AGENT_RADIUS),
                entry("BtsPathDataSnapshot.baked_agent_height", PathDataSnapshot.BAKED_AGENT_HEIGHT),
                entry("BtsPathDataSnapshot.baked_vertical_resolution", PathDataSnapshot.BAKED_VERTICAL_RESOLUTION),
                entry("BtsPathDataSnapshot.geometry", PathDataSnapshot.GEOMETRY),
                entry("BtsPathDataSnapshot.vertex_count", PathDataSnapshot.VERTEX_COUNT),
                entry("BtsPathDataSnapshot.vertices", PathDataSnapshot.VERTICES),
                entry("BtsPathDataSnapshot.triangle_count", PathDataSnapshot.TRIANGLE_COUNT),
                entry("BtsPathDataSnapshot.triangles", PathDataSnapshot.TRIANGLES),
                entry("BtsPathDataSnapshot.cell_count", PathDataSnapshot.CELL_COUNT),
                entry("BtsPathDataSnapshot.cells", PathDataSnapshot.CELLS),
                entry("BtsPathDataSpan.size", PathDataSpan.SIZE),
                entry("BtsPathDataSpan.snapshot", PathDataSpan.SNAPSHOT),
                entry("BtsPathDataSpan.first_cell", PathDataSpan.FIRST_CELL),
                entry("BtsPathDataSpan.cell_count", PathDataSpan.CELL_COUNT),
                entry("BtsPathDataSpan.first_path_point", PathDataSpan.FIRST_PATH_POINT),
                entry("BtsPathDataSpan.last_path_point", PathDataSpan.LAST_PATH_POINT),
                entry("BtsNavigationPathData.size", PathData.SIZE),
                entry("BtsNavigationPathData.struct_size", PathData.STRUCT_SIZE),
                entry("BtsNavigationPathData.struct_version", PathData.STRUCT_VERSION),
                entry("BtsNavigationPathData.summary", PathData.SUMMARY),
                entry("BtsNavigationPathData.point_count", PathData.POINT_COUNT),
                entry("BtsNavigationPathData.points", PathData.POINTS),
                entry("BtsNavigationPathData.sample_count", PathData.SAMPLE_COUNT),
                entry("BtsNavigationPathData.samples", PathData.SAMPLES),
                entry("BtsNavigationPathData.volume_revision_count", PathData.VOLUME_REVISION_COUNT),
                entry("BtsNavigationPathData.volume_revisions", PathData.VOLUME_REVISIONS),
                entry("BtsNavigationPathData.frame_revision_count", PathData.FRAME_REVISION_COUNT),
                entry("BtsNavigationPathData.frame_revisions", PathData.FRAME_REVISIONS),
                entry("BtsNavigationPathData.portal_count", PathData.PORTAL_COUNT),
                entry("BtsNavigationPathData.portals", PathData.PORTALS),
                entry("BtsNavigationPathData.span_count", PathData.SPAN_COUNT),
                entry("BtsNavigationPathData.spans", PathData.SPANS),
                entry("BtsNavigationPathData.discontinuity_count", PathData.DISCONTINUITY_COUNT),
                entry("BtsNavigationPathData.discontinuities", PathData.DISCONTINUITIES),
                entry("BtsPluginQueryServices.size", PluginQueryServices.SIZE),
                entry("BtsPluginQueryServices.context", PluginQueryServices.CONTEXT),
                entry("BtsPluginQueryServices.available_features", PluginQueryServices.AVAILABLE_FEATURES),
                entry("BtsPluginQueryServices.evaluate_policy", PluginQueryServices.EVALUATE_POLICY),
                entry("BtsPluginQueryServices.evaluate_voxel", PluginQueryServices.EVALUATE_VOXEL),
                entry("BtsPluginQueryServices.expanded", PluginQueryServices.EXPANDED),
                entry("BtsPluginPlannerDescriptor.query_services", PluginPlannerDescriptor.QUERY_SERVICES),
                entry("BtsPluginProviderDescriptor.query_services", PluginProviderDescriptor.QUERY_SERVICES),
                entry("BtsPluginPathRequest.services", PluginPathRequest.SERVICES),
                entry("BtsNavigationPlannerSettings.size", PlannerSettings.SIZE),
                entry("BtsNavigationPlannerSettings.descriptor", PlannerSettings.DESCRIPTOR),
                entry("BtsNavigationPlannerSettings.user_data", PlannerSettings.USER_DATA),
                entry("BtsNavigationPlannerSettings.retain", PlannerSettings.RETAIN),
                entry("BtsNavigationPlannerSettings.release", PlannerSettings.RELEASE),
                entry("BtsPluginPlannerDescriptor.size", PluginPlannerDescriptor.SIZE),
                entry("BtsPluginPlannerDescriptor.name", PluginPlannerDescriptor.NAME),
                entry("BtsPluginPlannerDescriptor.user_data", PluginPlannerDescriptor.USER_DATA),
                entry("BtsPluginPlannerDescriptor.plan", PluginPlannerDescriptor.PLAN),
                entry("BtsPluginVolumeView.size", PluginVolumeView.SIZE),
                entry("BtsPluginVolumeView.context", PluginVolumeView.CONTEXT),
                entry("BtsPluginVolumeView.bounds", PluginVolumeView.BOUNDS),
                entry("BtsPluginVolumeView.dimensions", PluginVolumeView.DIMENSIONS),
                entry("BtsPluginVolumeView.voxel_size", PluginVolumeView.VOXEL_SIZE),
                entry("BtsPluginVolumeView.revision", PluginVolumeView.REVISION),
                entry("BtsPluginVolumeView.contains", PluginVolumeView.CONTAINS),
                entry("BtsPluginVolumeView.occupied", PluginVolumeView.OCCUPIED),
                entry("BtsPluginVolumeView.clearance", PluginVolumeView.CLEARANCE),
                entry("BtsPluginVolumeView.voxel_center", PluginVolumeView.VOXEL_CENTER),
                entry("BtsPluginPathRequest.volume", PluginPathRequest.VOLUME),
                entry("BtsNavigationProviderSettings.size", ProviderSettings.SIZE),
                entry("BtsNavigationProviderSettings.descriptor", ProviderSettings.DESCRIPTOR),
                entry("BtsNavigationProviderSettings.user_data", ProviderSettings.USER_DATA),
                entry("BtsNavigationProviderSettings.retain", ProviderSettings.RETAIN),
                entry("BtsNavigationProviderSettings.release", ProviderSettings.RELEASE),
                entry("BtsPluginProviderDescriptor.size", PluginProviderDescriptor.SIZE),
                entry("BtsPluginProviderDescriptor.name", PluginProviderDescriptor.NAME),
                entry("BtsPluginProviderDescriptor.domain", PluginProviderDescriptor.DOMAIN),
                entry("BtsPluginProviderDescriptor.bounds", PluginProviderDescriptor.BOUNDS),
                entry("BtsPluginProviderDescriptor.user_data", PluginProviderDescriptor.USER_DATA),
                entry("BtsPluginProviderDescriptor.plan", PluginProviderDescriptor.PLAN),
                entry("BtsPluginProviderDescriptor.query_capabilities", PluginProviderDescriptor.QUERY_CAPABILITIES),
                entry("BtsPluginProviderDescriptor.revision", PluginProviderDescriptor.REVISION),
                entry("BtsPluginProviderDescriptor.checked_revision", PluginProviderDescriptor.CHECKED_REVISION),
                entry("BtsPluginPathRequest.size", PluginPathRequest.SIZE),
                entry("BtsPluginPathRequest.start", PluginPathRequest.START),
                entry("BtsPluginPathRequest.goal", PluginPathRequest.GOAL),
                entry("BtsPluginPathRequest.control", PluginPathRequest.CONTROL),
                entry("BtsPluginPathRequest.writer", PluginPathRequest.WRITER),
                entry("BtsPluginPathRequest.configuration", PluginPathRequest.CONFIGURATION),
                entry("BtsPluginQueryConfiguration.size", PluginQueryConfiguration.SIZE),
                entry("BtsPluginQueryConfiguration.path", PluginQueryConfiguration.PATH),
                entry("BtsPluginQueryConfiguration.slope_weight", PluginQueryConfiguration.SLOPE_WEIGHT),
                entry("BtsPluginQueryConfiguration.action_weight", PluginQueryConfiguration.ACTION_WEIGHT),
                entry("BtsPluginQueryConfiguration.attached_features", PluginQueryConfiguration.ATTACHED_FEATURES),
                entry("BtsPluginQueryControl.size", PluginQueryControl.SIZE),
                entry("BtsPluginQueryControl.context", PluginQueryControl.CONTEXT),
                entry("BtsPluginQueryControl.cancelled", PluginQueryControl.CANCELLED),
                entry(
                        "BtsPluginQueryControl.remaining_time_nanoseconds",
                        PluginQueryControl.REMAINING_TIME_NANOSECONDS),
                entry("BtsPluginPathWriter.size", PluginPathWriter.SIZE),
                entry("BtsPluginPathWriter.context", PluginPathWriter.CONTEXT),
                entry("BtsPluginPathWriter.append", PluginPathWriter.APPEND),
                entry("BtsPluginPathWriter.set_summary", PluginPathWriter.SET_SUMMARY),
                entry("BtsPluginPathSummary.size", PluginPathSummary.SIZE),
                entry("BtsPluginPathSummary.cost", PluginPathSummary.COST),
                entry("BtsPluginPathSummary.expanded_nodes", PluginPathSummary.EXPANDED_NODES),
                entry("BtsPluginPathSummary.line_of_sight_checks", PluginPathSummary.LINE_OF_SIGHT_CHECKS),
                entry("BtsPluginPathSummary.minimum_clearance", PluginPathSummary.MINIMUM_CLEARANCE),
                entry("BtsNativeApi.planner_builtin", Api.PLANNER_BUILTIN),
                entry("BtsNativeApi.planner_create", Api.PLANNER_CREATE),
                entry("BtsNativeApi.planner_destroy", Api.PLANNER_DESTROY),
                entry("BtsNativeApi.planner_find_path", Api.PLANNER_FIND_PATH),
                entry("BtsNativeApi.planner_get_algorithm", Api.PLANNER_GET_ALGORITHM),
                entry("BtsNativeApi.planner_copy_name", Api.PLANNER_COPY_NAME),
                entry("BtsNativeApi.planner_registry_create", Api.PLANNER_REGISTRY_CREATE),
                entry("BtsNativeApi.planner_registry_destroy", Api.PLANNER_REGISTRY_DESTROY),
                entry("BtsNativeApi.planner_registry_register", Api.PLANNER_REGISTRY_REGISTER),
                entry("BtsNativeApi.planner_registry_unregister", Api.PLANNER_REGISTRY_UNREGISTER),
                entry("BtsNativeApi.planner_registry_resolve", Api.PLANNER_REGISTRY_RESOLVE),
                entry("BtsNativeApi.planner_registry_contains", Api.PLANNER_REGISTRY_CONTAINS),
                entry("BtsNativeApi.planner_registry_get_count", Api.PLANNER_REGISTRY_GET_COUNT),
                entry("BtsNativeApi.planner_registry_clear", Api.PLANNER_REGISTRY_CLEAR),
                entry("BtsNavigationEvent.size", Event.SIZE),
                entry("BtsNavigationEvent.sequence", Event.SEQUENCE),
                entry("BtsNavigationEvent.timestamp_nanoseconds", Event.TIMESTAMP_NANOSECONDS),
                entry("BtsNavigationEvent.identity", Event.IDENTITY),
                entry("BtsNavigationEvent.kind", Event.KIND),
                entry("BtsNavigationEvent.phase", Event.PHASE),
                entry("BtsNavigationEvent.detail", Event.DETAIL),
                entry("BtsNavigationEventStats.size", EventStats.SIZE),
                entry("BtsNavigationEventStats.buffered", EventStats.BUFFERED),
                entry("BtsNavigationEventStats.published", EventStats.PUBLISHED),
                entry("BtsNavigationEventStats.dropped", EventStats.DROPPED),
                entry("BtsNavigationSchedulerCreateInfo.events", SchedulerConfig.EVENTS),
                entry("BtsNativeApi.events_create", Api.EVENTS_CREATE),
                entry("BtsNativeApi.events_destroy", Api.EVENTS_DESTROY),
                entry("BtsNativeApi.events_drain", Api.EVENTS_DRAIN),
                entry("BtsNativeApi.events_get_stats", Api.EVENTS_GET_STATS),
                entry("BtsNativeApi.planner_registry_create_with_events", Api.PLANNER_REGISTRY_CREATE_WITH_EVENTS),
                entry("BtsNativeApi.path_write_result", Api.PATH_WRITE_RESULT),
                entry("BtsNativeApi.query_observer_create", Api.QUERY_OBSERVER_CREATE),
                entry("BtsNativeApi.query_observer_destroy", Api.QUERY_OBSERVER_DESTROY),
                entry("BtsNativeApi.pipeline_create", Api.PIPELINE_CREATE),
                entry("BtsNativeApi.pipeline_destroy", Api.PIPELINE_DESTROY),
                entry("BtsNativeApi.pipeline_find_path", Api.PIPELINE_FIND_PATH),
                entry("BtsQueryObserverSettings.size", QueryObserverSettings.SIZE),
                entry("BtsQueryObserverSettings.user_data", QueryObserverSettings.USER_DATA),
                entry("BtsQueryObserverSettings.expanded", QueryObserverSettings.EXPANDED),
                entry("BtsQueryObserverSettings.retain", QueryObserverSettings.RETAIN),
                entry("BtsQueryObserverSettings.release", QueryObserverSettings.RELEASE),
                entry("BtsNavigationObservedPathQuery.size", ObservedPathQuery.SIZE),
                entry("BtsNavigationObservedPathQuery.observer", ObservedPathQuery.OBSERVER),
                entry("BtsNavigationObservedPathQuery.costs", ObservedPathQuery.COSTS),
                entry("BtsNavigationAsyncQuery.costs", AsyncQuery.COSTS),
                entry("BtsNavigationTraversalCosts.size", TraversalCosts.SIZE),
                entry("BtsNavigationTraversalCosts.slope_weight", TraversalCosts.SLOPE_WEIGHT),
                entry("BtsNavigationTraversalCosts.action_weight", TraversalCosts.ACTION_WEIGHT),
                entry("BtsNavigationAsyncQuery.observer", AsyncQuery.OBSERVER),
                entry("BtsNativeApi.provider_create", Api.PROVIDER_CREATE),
                entry("BtsNativeApi.provider_destroy", Api.PROVIDER_DESTROY),
                entry("BtsNativeApi.provider_find_path", Api.PROVIDER_FIND_PATH),
                entry("BtsNativeApi.engine_add_provider", Api.ENGINE_ADD_PROVIDER),
                entry("BtsAvoidanceShape.size", AvoidanceShape.SIZE),
                entry("BtsAvoidanceShape.type", AvoidanceShape.TYPE),
                entry("BtsAvoidanceShape.radius", AvoidanceShape.RADIUS),
                entry("BtsAvoidanceShape.half_height", AvoidanceShape.HALF_HEIGHT),
                entry("BtsAvoidanceShape.half_extents", AvoidanceShape.HALF_EXTENTS),
                entry("BtsAvoidanceShape.forward", AvoidanceShape.FORWARD),
                entry("BtsAvoidanceShape.up", AvoidanceShape.UP),
                entry("BtsOrcaSettings.size", OrcaSettings.SIZE),
                entry("BtsOrcaSettings.time_step", OrcaSettings.TIME_STEP),
                entry("BtsOrcaSettings.neighbour_distance", OrcaSettings.NEIGHBOUR_DISTANCE),
                entry("BtsOrcaSettings.maximum_neighbours", OrcaSettings.MAXIMUM_NEIGHBOURS),
                entry("BtsOrcaSettings.time_horizon", OrcaSettings.TIME_HORIZON),
                entry("BtsOrcaSettings.default_radius", OrcaSettings.DEFAULT_RADIUS),
                entry("BtsOrcaSettings.default_maximum_speed", OrcaSettings.DEFAULT_MAXIMUM_SPEED),
                entry("BtsOrcaAgentSettings.size", OrcaAgentSettings.SIZE),
                entry("BtsOrcaAgentSettings.shape", OrcaAgentSettings.SHAPE),
                entry("BtsOrcaAgentSettings.neighbour_distance", OrcaAgentSettings.NEIGHBOUR_DISTANCE),
                entry("BtsOrcaAgentSettings.time_horizon", OrcaAgentSettings.TIME_HORIZON),
                entry("BtsOrcaAgentSettings.maximum_speed", OrcaAgentSettings.MAXIMUM_SPEED),
                entry("BtsOrcaAgentSettings.velocity", OrcaAgentSettings.VELOCITY),
                entry("BtsOrcaAgentSettings.maximum_neighbours", OrcaAgentSettings.MAXIMUM_NEIGHBOURS),
                entry("BtsOrcaAgentSettings.velocity_plane_normal", OrcaAgentSettings.VELOCITY_PLANE_NORMAL),
                entry("BtsContextPairParameters.size", ContextPairParameters.SIZE),
                entry("BtsContextPairParameters.avoidance_weight", ContextPairParameters.AVOIDANCE_WEIGHT),
                entry("BtsContextPairParameters.repulsion_weight", ContextPairParameters.REPULSION_WEIGHT),
                entry("BtsContextPairParameters.cohesion_weight", ContextPairParameters.COHESION_WEIGHT),
                entry("BtsContextPairParameters.repulsion_distance", ContextPairParameters.REPULSION_DISTANCE),
                entry("BtsContextPairParameters.cohesion_distance", ContextPairParameters.COHESION_DISTANCE),
                entry("BtsContextPairParameters.ignore", ContextPairParameters.IGNORE),
                entry("BtsContextSteeringSettings.size", ContextSteeringSettings.SIZE),
                entry("BtsContextSteeringSettings.time_step", ContextSteeringSettings.TIME_STEP),
                entry("BtsContextSteeringSettings.prediction_time", ContextSteeringSettings.PREDICTION_TIME),
                entry("BtsContextSteeringSettings.wall_padding", ContextSteeringSettings.WALL_PADDING),
                entry("BtsContextSteeringSettings.path_weight", ContextSteeringSettings.PATH_WEIGHT),
                entry(
                        "BtsContextSteeringSettings.velocity_continuity_weight",
                        ContextSteeringSettings.VELOCITY_CONTINUITY_WEIGHT),
                entry(
                        "BtsContextSteeringSettings.stuck_speed_threshold",
                        ContextSteeringSettings.STUCK_SPEED_THRESHOLD),
                entry("BtsContextSteeringSettings.stuck_duration", ContextSteeringSettings.STUCK_DURATION),
                entry("BtsContextSteeringSettings.recovery_duration", ContextSteeringSettings.RECOVERY_DURATION),
                entry("BtsContextSteeringSettings.maximum_neighbours", ContextSteeringSettings.MAXIMUM_NEIGHBOURS),
                entry("BtsContextSteeringSettings.default_pair", ContextSteeringSettings.DEFAULT_PAIR),
                entry("BtsContextAgentSettings.size", ContextAgentSettings.SIZE),
                entry("BtsContextAgentSettings.shape", ContextAgentSettings.SHAPE),
                entry("BtsContextAgentSettings.maximum_speed", ContextAgentSettings.MAXIMUM_SPEED),
                entry("BtsContextAgentSettings.maximum_acceleration", ContextAgentSettings.MAXIMUM_ACCELERATION),
                entry("BtsContextAgentSettings.priority", ContextAgentSettings.PRIORITY),
                entry("BtsContextAgentSettings.externally_controlled", ContextAgentSettings.EXTERNALLY_CONTROLLED),
                entry("BtsContextAgentSettings.group", ContextAgentSettings.GROUP),
                entry("BtsAvoidanceAgentState.size", AvoidanceAgentState.SIZE),
                entry("BtsAvoidanceAgentState.position", AvoidanceAgentState.POSITION),
                entry("BtsAvoidanceAgentState.velocity", AvoidanceAgentState.VELOCITY),
                entry("BtsAvoidanceAgentState.preferred_velocity", AvoidanceAgentState.PREFERRED_VELOCITY),
                entry("BtsAvoidanceAgentState.stuck_time", AvoidanceAgentState.STUCK_TIME),
                entry("BtsAvoidanceAgentState.recovering", AvoidanceAgentState.RECOVERING),
                entry("BtsNativeApi.orca_create", Api.ORCA_CREATE),
                entry("BtsNativeApi.context_steering_create", Api.CONTEXT_STEERING_CREATE),
                entry("BtsNativeApi.avoidance_destroy", Api.AVOIDANCE_DESTROY),
                entry("BtsNativeApi.orca_add_agent", Api.ORCA_ADD_AGENT),
                entry("BtsNativeApi.context_steering_add_agent", Api.CONTEXT_STEERING_ADD_AGENT),
                entry("BtsNativeApi.context_steering_add_obstacle", Api.CONTEXT_STEERING_ADD_OBSTACLE),
                entry("BtsNativeApi.avoidance_remove_agent", Api.AVOIDANCE_REMOVE_AGENT),
                entry("BtsNativeApi.avoidance_get_agent_count", Api.AVOIDANCE_GET_AGENT_COUNT),
                entry("BtsNativeApi.avoidance_set_position", Api.AVOIDANCE_SET_POSITION),
                entry("BtsNativeApi.avoidance_set_preferred_velocity", Api.AVOIDANCE_SET_PREFERRED_VELOCITY),
                entry("BtsNativeApi.context_steering_set_velocity", Api.CONTEXT_STEERING_SET_VELOCITY),
                entry("BtsNativeApi.avoidance_set_shape", Api.AVOIDANCE_SET_SHAPE),
                entry("BtsNativeApi.avoidance_get_agent_state", Api.AVOIDANCE_GET_AGENT_STATE),
                entry("BtsNativeApi.avoidance_step", Api.AVOIDANCE_STEP),
                entry("BtsNativeApi.context_steering_set_pair", Api.CONTEXT_STEERING_SET_PAIR),
                entry("BtsNativeApi.context_steering_clear_pair", Api.CONTEXT_STEERING_CLEAR_PAIR),
                entry("BtsNativeApi.avoidance_set_intent", Api.AVOIDANCE_SET_INTENT),
                entry("pointer.size", POINTER_SIZE),
                entry("BtsStructureHeader.size", Size.STRUCTURE_HEADER),
                entry("BtsStructureHeader.struct_size", StructureHeader.SIZE),
                entry("BtsStructureHeader.struct_version", StructureHeader.VERSION),
                entry("BtsVec3.size", Size.VEC3),
                entry("BtsVec3.x", Vec3.X),
                entry("BtsVec3.y", Vec3.Y),
                entry("BtsVec3.z", Vec3.Z),
                entry("BtsInt3.size", Size.INT3),
                entry("BtsInt3.x", Int3.X),
                entry("BtsInt3.y", Int3.Y),
                entry("BtsInt3.z", Int3.Z),
                entry("BtsAabb.size", Size.AABB),
                entry("BtsAabb.min", Aabb.MIN),
                entry("BtsAabb.max", Aabb.MAX),
                entry("BtsTriangle.size", Size.TRIANGLE),
                entry("BtsTriangle.a", Triangle.A),
                entry("BtsTriangle.b", Triangle.B),
                entry("BtsTriangle.c", Triangle.C),
                entry("BtsPathPoint.size", Size.PATH_POINT),
                entry("BtsNativeVersionInfo.size", Size.VERSION_INFO),
                entry("BtsErrorInfo.size", Size.ERROR_INFO),
                entry("BtsNavigationVolumeCreateInfo.size", Size.VOLUME_CONFIG),
                entry("BtsNavigationVolumeCreateInfo.reserved", VolumeConfig.RESERVED),
                entry("BtsNavigationVolumeCreateInfo.obstacle_padding", VolumeConfig.OBSTACLE_PADDING),
                entry("BtsNavigationAgentProfile.size", Size.AGENT_PROFILE),
                entry("BtsNavigationPathQuery.size", Size.PATH_QUERY),
                entry("BtsNavigationPathQuery.heuristic", PathQuery.HEURISTIC),
                entry("BtsNavigationPathQuery.connectivity", PathQuery.CONNECTIVITY),
                entry("BtsNavigationPathQuery.heuristic_weight", PathQuery.HEURISTIC_WEIGHT),
                entry("BtsNavigationPathQuery.fixed_traversal_cost", PathQuery.FIXED_TRAVERSAL_COST),
                entry("BtsNavigationPathQuery.shortcut_path", PathQuery.SHORTCUT_PATH),
                entry("BtsNavigationPathQuery.post_process_cost_tolerance", PathQuery.POST_PROCESS_COST_TOLERANCE),
                entry("BtsNavigationPathQuery.corridor_sample_spacing", PathQuery.CORRIDOR_SAMPLE_SPACING),
                entry("BtsNavigationPathQuery.trajectory_maximum_speed", PathQuery.TRAJECTORY_MAXIMUM_SPEED),
                entry(
                        "BtsNavigationPathQuery.trajectory_maximum_lateral_acceleration",
                        PathQuery.TRAJECTORY_MAXIMUM_LATERAL_ACCELERATION),
                entry("BtsNavigationPathQuery.hierarchy_enabled", PathQuery.HIERARCHY_ENABLED),
                entry(
                        "BtsNavigationPathQuery.hierarchy_minimum_distance_voxels",
                        PathQuery.HIERARCHY_MINIMUM_DISTANCE_VOXELS),
                entry(
                        "BtsNavigationPathQuery.hierarchy_maximum_expanded_nodes",
                        PathQuery.HIERARCHY_MAXIMUM_EXPANDED_NODES),
                entry(
                        "BtsNavigationPathQuery.vertical_movement_cost_multiplier",
                        PathQuery.VERTICAL_MOVEMENT_COST_MULTIPLIER),
                entry("BtsNavigationPathQuery.reverse_cost_multiplier", PathQuery.REVERSE_COST_MULTIPLIER),
                entry("BtsNavigationPathQuery.require_goal_direction", PathQuery.REQUIRE_GOAL_DIRECTION),
                entry("BtsNavigationPathQuery.goal_direction", PathQuery.GOAL_DIRECTION),
                entry(
                        "BtsNavigationPathQuery.goal_direction_tolerance_radians",
                        PathQuery.GOAL_DIRECTION_TOLERANCE_RADIANS),
                entry("BtsNavigationPathQuery.maximum_corridor_cells", PathQuery.MAXIMUM_CORRIDOR_CELLS),
                entry("BtsNavigationPathPointInfo.size", Size.PATH_POINT_INFO),
                entry("BtsNavigationPathInfo.size", Size.PATH_INFO),
                entry("BtsNavigationWorldCreateInfo.size", Size.WORLD_CONFIG),
                entry("BtsNavigationSnapshotInfo.size", Size.SNAPSHOT_INFO),
                entry("BtsNavigationSchedulerCreateInfo.size", Size.SCHEDULER_CONFIG),
                entry("BtsNavigationSchedulerStats.size", Size.SCHEDULER_STATS),
                entry("BtsNavigationAsyncQuery.size", Size.ASYNC_QUERY),
                entry("BtsNavigationTrajectorySettings.size", Size.TRAJECTORY_CONFIG),
                entry("BtsNavigationTrajectoryInfo.size", Size.TRAJECTORY_INFO),
                entry("BtsNavigationTrajectorySample.size", Size.TRAJECTORY_SAMPLE),
                entry("BtsMovementControllerSettings.size", Size.CONTROLLER_CONFIG),
                entry("BtsMovementControllerSettings.arrival_tolerance", ControllerConfig.ARRIVAL_TOLERANCE),
                entry(
                        "BtsMovementControllerSettings.maximum_prediction_steps",
                        ControllerConfig.MAXIMUM_PREDICTION_STEPS),
                entry("BtsMotionPlanSettings.size", Size.MOTION_PLAN_CONFIG),
                entry("BtsSteeringIntent.mode", SteeringIntent.MODE),
                entry("BtsSteeringIntent.target", SteeringIntent.TARGET),
                entry("BtsSteeringIntent.target_velocity", SteeringIntent.TARGET_VELOCITY),
                entry("BtsSteeringIntent.up", SteeringIntent.UP),
                entry("BtsSteeringIntent.maximum_speed", SteeringIntent.MAXIMUM_SPEED),
                entry("BtsSteeringIntent.stopping_distance", SteeringIntent.STOPPING_DISTANCE),
                entry("BtsSteeringIntent.slowing_distance", SteeringIntent.SLOWING_DISTANCE),
                entry("BtsSteeringIntent.safe_distance", SteeringIntent.SAFE_DISTANCE),
                entry("BtsSteeringIntent.prediction_seconds", SteeringIntent.PREDICTION_SECONDS),
                entry("BtsSteeringIntent.orbit_radius", SteeringIntent.ORBIT_RADIUS),
                entry("BtsSteeringIntent.response_seconds", SteeringIntent.RESPONSE_SECONDS),
                entry("BtsSteeringIntent.clockwise", SteeringIntent.CLOCKWISE),
                entry("BtsSteeringIntent.size", 80),
                entry("BtsSteeringObservation.position", SteeringObservation.POSITION),
                entry("BtsSteeringObservation.velocity", SteeringObservation.VELOCITY),
                entry("BtsSteeringObservation.forward", SteeringObservation.FORWARD),
                entry("BtsSteeringObservation.size", 44),
                entry("BtsSmoothingSettings.size", 24),
                entry("BtsRoutePreferences.size", 16),
                entry("BtsMotionPlanSettings.routing", MotionPlanConfig.ROUTING),
                entry("BtsRoutePreferences.extra_clearance", RoutePreferences.EXTRA_CLEARANCE),
                entry("BtsRoutePreferences.clearance_weight", RoutePreferences.CLEARANCE_WEIGHT),
                entry("BtsRoutePreferences.slope_weight", RoutePreferences.SLOPE_WEIGHT),
                entry("BtsRoutePreferences.action_weight", RoutePreferences.ACTION_WEIGHT),
                entry("BtsMotionPlanSettings.smoothing", MotionPlanConfig.SMOOTHING),
                entry("BtsSmoothingSettings.mode", SmoothingConfig.MODE),
                entry("BtsSmoothingSettings.maximum_knot_offset", SmoothingConfig.MAXIMUM_KNOT_OFFSET),
                entry("BtsSmoothingSettings.preferred_clearance", SmoothingConfig.PREFERRED_CLEARANCE),
                entry("BtsSmoothingSettings.curvature_weight", SmoothingConfig.CURVATURE_WEIGHT),
                entry("BtsSmoothingSettings.clearance_weight", SmoothingConfig.CLEARANCE_WEIGHT),
                entry("BtsSmoothingSettings.iterations", SmoothingConfig.ITERATIONS),
                entry("BtsMotionPlanDiagnostics.size", Size.MOTION_PLAN_DIAGNOSTICS),
                entry("BtsMotionPlanSegmentInfo.size", Size.MOTION_PLAN_SEGMENT_INFO),
                entry("BtsMotionPlanSegmentInfo.provider", MotionPlanSegmentInfo.PROVIDER),
                entry("BtsMotionPlanSegmentInfo.domain", MotionPlanSegmentInfo.DOMAIN),
                entry("BtsMotionPlanSegmentInfo.first_path_point", MotionPlanSegmentInfo.FIRST_PATH_POINT),
                entry("BtsMotionPlanSegmentInfo.last_path_point", MotionPlanSegmentInfo.LAST_PATH_POINT),
                entry("BtsMotionPlanSegmentInfo.has_departure", MotionPlanSegmentInfo.HAS_DEPARTURE),
                entry("BtsMotionPlanActionInfo.size", Size.MOTION_PLAN_ACTION_INFO),
                entry("BtsMotionPlanActionInfo.transition", MotionPlanActionInfo.TRANSITION),
                entry("BtsMotionPlanActionInfo.from_provider", MotionPlanActionInfo.FROM_PROVIDER),
                entry("BtsMotionPlanActionInfo.to_provider", MotionPlanActionInfo.TO_PROVIDER),
                entry("BtsMotionPlanActionInfo.action", MotionPlanActionInfo.ACTION),
                entry("BtsMotionPlanActionInfo.user_data", MotionPlanActionInfo.USER_DATA),
                entry("BtsMotionPlanActionInfo.path_point_index", MotionPlanActionInfo.PATH_POINT_INDEX),
                entry("BtsMotionPlanActionInfo.traversal_cost", MotionPlanActionInfo.TRAVERSAL_COST),
                entry("BtsMotionPlanActionInfo.motion", MotionPlanActionInfo.MOTION),
                entry("BtsMotionPlanActionInfo.entry_direction", MotionPlanActionInfo.ENTRY_DIRECTION),
                entry("BtsMotionPlanActionInfo.exit_direction", MotionPlanActionInfo.EXIT_DIRECTION),
                entry("BtsMotionPlanActionInfo.direction_tolerance_radians", MotionPlanActionInfo.DIRECTION_TOLERANCE),
                entry("BtsMotionPlanActionInfo.minimum_speed", MotionPlanActionInfo.MINIMUM_SPEED),
                entry("BtsMotionPlanActionInfo.maximum_speed", MotionPlanActionInfo.MAXIMUM_SPEED),
                entry("BtsMotionPlanActionInfo.duration", MotionPlanActionInfo.DURATION),
                entry("BtsMotionPlanActionInfo.gravity", MotionPlanActionInfo.GRAVITY),
                entry("BtsMotionPlanActionInfo.takeoff", MotionPlanActionInfo.TAKEOFF),
                entry("BtsMotionPlanActionInfo.landing", MotionPlanActionInfo.LANDING),
                entry("BtsMotionPlanActionInfo.guide_point_count", MotionPlanActionInfo.GUIDE_POINT_COUNT),
                entry("BtsMotionPlanActionInfo.provider_domain", MotionPlanActionInfo.PROVIDER_DOMAIN),
                entry("BtsMotionPlanActionInfo.provider_source", MotionPlanActionInfo.PROVIDER_SOURCE),
                entry("BtsMotionPlanActionInfo.provider_reference", MotionPlanActionInfo.PROVIDER_REFERENCE),
                entry("BtsMotionPlanDiagnostics.fitting_status", MotionPlanDiagnostics.FITTING_STATUS),
                entry("BtsMotionPlanDiagnostics.has_constraint_stamp", MotionPlanDiagnostics.HAS_CONSTRAINT_STAMP),
                entry("BtsMotionPlanDiagnostics.constraint_domain", MotionPlanDiagnostics.CONSTRAINT_DOMAIN),
                entry("BtsMotionPlanDiagnostics.constraint_source", MotionPlanDiagnostics.CONSTRAINT_SOURCE),
                entry("BtsMotionPlanDiagnostics.constraint_revision", MotionPlanDiagnostics.CONSTRAINT_REVISION),
                entry("BtsMotionPlanSettings.fitting", MotionPlanConfig.FITTING),
                entry(
                        "BtsMotionPlanSettings.maximum_steering_refinements",
                        MotionPlanConfig.MAXIMUM_STEERING_REFINEMENTS),
                entry("BtsMotionPlanSettings.maximum_surface_deviation", MotionPlanConfig.MAXIMUM_SURFACE_DEVIATION),
                entry("BtsMotionPlanSettings.maximum_corridor_triangles", MotionPlanConfig.MAXIMUM_CORRIDOR_TRIANGLES),
                entry("BtsMovementControllerSettings.motion_plan", ControllerConfig.MOTION_PLAN),
                entry("BtsMovementProgress.size", Size.MOVEMENT_PROGRESS),
                entry("BtsMovementState.size", Size.MOVEMENT_STATE),
                entry("BtsMovementCommand.size", Size.MOVEMENT_COMMAND),
                entry("BtsGroundNavigationSettings.size", Size.GROUND_SETTINGS),
                entry(
                        "BtsGroundNavigationSettings.candidate_link_oversampling",
                        GroundSettings.CANDIDATE_LINK_OVERSAMPLING),
                entry("BtsGroundNavigationSettings.maximum_candidate_links", GroundSettings.MAXIMUM_CANDIDATE_LINKS),
                entry(
                        "BtsGroundNavigationSettings.maximum_rejected_link_diagnostics",
                        GroundSettings.MAXIMUM_REJECTED_LINK_DIAGNOSTICS),
                entry("BtsGroundNavigationSettings.region_partitioning", GroundSettings.REGION_PARTITIONING),
                entry("BtsGroundNavigationSettings.maximum_inspection_cells", GroundSettings.MAXIMUM_INSPECTION_CELLS),
                entry("BtsGroundStreamingSettings.size", Size.GROUND_STREAMING_SETTINGS),
                entry("BtsGroundStreamingSettings.tile_size", GroundStreamingSettings.TILE_SIZE),
                entry("BtsGroundStreamingSettings.maximum_tiles", GroundStreamingSettings.MAXIMUM_TILES),
                entry(
                        "BtsGroundStreamingSettings.asynchronous_refinement",
                        GroundStreamingSettings.ASYNCHRONOUS_REFINEMENT),
                entry("BtsGroundStreamingSettings.minimum_agent_radius", GroundStreamingSettings.MINIMUM_AGENT_RADIUS),
                entry("BtsGroundStreamingSettings.maximum_agent_radius", GroundStreamingSettings.MAXIMUM_AGENT_RADIUS),
                entry("BtsGroundStreamingSettings.traversal_cost_scale", GroundStreamingSettings.TRAVERSAL_COST_SCALE),
                entry("BtsGroundStreamingSettings.detail_level", GroundStreamingSettings.DETAIL_LEVEL),
                entry("BtsGroundStreamingSettings.maximum_cached_paths", GroundStreamingSettings.MAXIMUM_CACHED_PATHS),
                entry("BtsGroundStreamingUpdate.size", Size.GROUND_STREAMING_UPDATE),
                entry("BtsGroundStreamingState.size", Size.GROUND_STREAMING_STATE),
                entry("BtsGroundStreamingState.revision", GroundStreamingState.REVISION),
                entry("BtsGroundStreamingState.active_tile_count", GroundStreamingState.ACTIVE_TILE_COUNT),
                entry("BtsGroundStreamingState.coarse_tile_count", GroundStreamingState.COARSE_TILE_COUNT),
                entry(
                        "BtsGroundStreamingState.pending_refinement_count",
                        GroundStreamingState.PENDING_REFINEMENT_COUNT),
                entry("BtsGroundStreamingState.refinement_status", GroundStreamingState.REFINEMENT_STATUS),
                entry("BtsGroundStreamingUpdate.revision", GroundStreamingUpdate.REVISION),
                entry("BtsGroundStreamingUpdate.total_nanoseconds", GroundStreamingUpdate.TOTAL_NANOSECONDS),
                entry("BtsGroundNavigationInfo.size", Size.GROUND_INFO),
                entry("BtsGroundNavigationInfo.geometry_nanoseconds", GroundInfo.GEOMETRY_NANOSECONDS),
                entry("BtsGroundNavigationInfo.rasterization_nanoseconds", GroundInfo.RASTERIZATION_NANOSECONDS),
                entry("BtsGroundNavigationInfo.regions_nanoseconds", GroundInfo.REGIONS_NANOSECONDS),
                entry("BtsGroundNavigationInfo.contours_nanoseconds", GroundInfo.CONTOURS_NANOSECONDS),
                entry("BtsGroundNavigationInfo.polygon_mesh_nanoseconds", GroundInfo.POLYGON_MESH_NANOSECONDS),
                entry("BtsGroundNavigationInfo.detail_mesh_nanoseconds", GroundInfo.DETAIL_MESH_NANOSECONDS),
                entry("BtsGroundNavigationInfo.links_nanoseconds", GroundInfo.LINKS_NANOSECONDS),
                entry("BtsGroundNavigationInfo.navigation_data_nanoseconds", GroundInfo.NAVIGATION_DATA_NANOSECONDS),
                entry("BtsGroundNavigationInfo.total_nanoseconds", GroundInfo.TOTAL_NANOSECONDS),
                entry("BtsGroundDebugSnapshotInfo.size", Size.GROUND_DEBUG_INFO),
                entry("BtsGroundDebugTile.size", Size.GROUND_DEBUG_TILE),
                entry("BtsGroundDebugPolygon.size", Size.GROUND_DEBUG_POLYGON),
                entry("BtsGroundDebugLink.size", Size.GROUND_DEBUG_LINK),
                entry("BtsNavigationEngineHandle.size", Size.ENGINE_HANDLE),
                entry("BtsNavigationEngineCreateInfo.size", Size.ENGINE_CREATE_INFO),
                entry("BtsSurfaceNavigationSettings.size", Size.SURFACE_SETTINGS),
                entry("BtsNavigationEngineRegionInfo.size", Size.ENGINE_REGION_INFO),
                entry("BtsNavigationConnection.size", Size.NAVIGATION_CONNECTION),
                entry("BtsNavigationEngineStartInfo.size", Size.ENGINE_START_INFO),
                entry("BtsNavigationEngineFrame.size", Size.ENGINE_FRAME),
                entry("BtsNavigationEngineFrame.progress", EngineFrame.PROGRESS),
                entry("BtsNavigationEngineRuntimeStats.size", Size.ENGINE_RUNTIME_STATS),
                entry("BtsNavigationEngineRuntimeStats.queued_jobs", EngineRuntimeStats.QUEUED_JOBS),
                entry("BtsNavigationEngineRuntimeStats.running_jobs", EngineRuntimeStats.RUNNING_JOBS),
                entry("BtsNavigationEngineRuntimeStats.submitted_jobs", EngineRuntimeStats.SUBMITTED_JOBS),
                entry("BtsNavigationEngineRuntimeStats.completed_jobs", EngineRuntimeStats.COMPLETED_JOBS),
                entry("BtsNavigationEngineRuntimeStats.cancelled_jobs", EngineRuntimeStats.CANCELLED_JOBS),
                entry("BtsNavigationEngineRuntimeStats.automatic_repaths", EngineRuntimeStats.AUTOMATIC_REPATHS),
                entry("BtsNavigationEngineRuntimeStats.local_invalidations", EngineRuntimeStats.LOCAL_INVALIDATIONS),
                entry("BtsNavigationEngineRuntimeStats.cached_paths", EngineRuntimeStats.CACHED_PATHS),
                entry("BtsNavigationEngineRuntimeStats.cache_retained_bytes", EngineRuntimeStats.CACHE_RETAINED_BYTES),
                entry(
                        "BtsNavigationEngineRuntimeStats.retained_payload_bytes",
                        EngineRuntimeStats.RETAINED_PAYLOAD_BYTES),
                entry("BtsNavigationEngineRuntimeStats.cache_hits", EngineRuntimeStats.CACHE_HITS),
                entry("BtsNavigationEngineRuntimeStats.cache_misses", EngineRuntimeStats.CACHE_MISSES),
                entry("BtsNavigationEngineRuntimeStats.cache_evictions", EngineRuntimeStats.CACHE_EVICTIONS),
                entry("BtsNavigationEngineRuntimeStats.cache_invalidations", EngineRuntimeStats.CACHE_INVALIDATIONS),
                entry("BtsNavigationTemporaryObstacleObservation.size", Size.TEMPORARY_OBSTACLE_OBSERVATION),
                entry("BtsNavigationTemporaryObstacleObservation.id", TemporaryObstacleObservation.ID),
                entry("BtsNavigationTemporaryObstacleObservation.bounds", TemporaryObstacleObservation.BOUNDS),
                entry("BtsNavigationTemporaryObstacleObservation.speed", TemporaryObstacleObservation.SPEED),
                entry(
                        "BtsNavigationTemporaryObstacleObservation.delta_seconds",
                        TemporaryObstacleObservation.DELTA_SECONDS),
                entry("BtsNavigationTemporaryObstacleObservation.enabled", TemporaryObstacleObservation.ENABLED),
                entry("BtsInspectionSettings.maximum_work_items", InspectionSettings.MAXIMUM_WORK_ITEMS),
                entry("BtsInspectionSettings.maximum_scratch_bytes", InspectionSettings.MAXIMUM_SCRATCH_BYTES),
                entry("BtsInspectionSettings.size", InspectionSettings.SIZE),
                entry("BtsInspectionSettings.layers", InspectionSettings.LAYERS),
                entry("BtsInspectionSettings.reserved", InspectionSettings.RESERVED),
                entry("BtsInspectionSettings.maximum_primitives", InspectionSettings.MAXIMUM_PRIMITIVES),
                entry("BtsQueryCapabilities.size", QueryCapabilities.SIZE),
                entry("BtsQueryCapabilities.native_algorithms", QueryCapabilities.NATIVE_ALGORITHMS),
                entry("BtsQueryCapabilities.adapted_algorithms", QueryCapabilities.ADAPTED_ALGORITHMS),
                entry("BtsQueryCapabilities.supported_features", QueryCapabilities.SUPPORTED_FEATURES),
                entry("BtsQueryCapabilities.adapted_features", QueryCapabilities.ADAPTED_FEATURES),
                entry("BtsQueryCapabilities.unavailable_features", QueryCapabilities.UNAVAILABLE_FEATURES),
                entry("BtsSmoothingContext.size", SmoothingContext.SIZE),
                entry("BtsSmoothingContext.domain", SmoothingContext.DOMAIN),
                entry("BtsSmoothingContext.source", SmoothingContext.SOURCE),
                entry("BtsSmoothingContext.revision", SmoothingContext.REVISION),
                entry("BtsSmoothingContext.agent_radius", SmoothingContext.AGENT_RADIUS),
                entry("BtsSmoothingContext.settings", SmoothingContext.SETTINGS),
                entry("BtsSmoothingContext.source_knots", SmoothingContext.SOURCE_KNOTS),
                entry("BtsSmoothingContext.knot_count", SmoothingContext.KNOT_COUNT),
                entry("BtsSmoothingStrategySettings.size", SmoothingStrategySettings.SIZE),
                entry("BtsSmoothingStrategySettings.user_data", SmoothingStrategySettings.USER_DATA),
                entry("BtsSmoothingStrategySettings.propose", SmoothingStrategySettings.PROPOSE),
                entry("BtsSmoothingStrategySettings.retain", SmoothingStrategySettings.RETAIN),
                entry("BtsSmoothingStrategySettings.release", SmoothingStrategySettings.RELEASE),
                entry("BtsMovementControllerSettings.custom_smoothing", ControllerConfig.CUSTOM_SMOOTHING),
                entry("BtsMotionState.size", MotionState.SIZE),
                entry("BtsMotionState.transform", MotionState.TRANSFORM),
                entry("BtsMotionState.linear_velocity", MotionState.LINEAR_VELOCITY),
                entry("BtsMotionState.angular_velocity", MotionState.ANGULAR_VELOCITY),
                entry("BtsMotionState.engine_speed_radians", MotionState.ENGINE_SPEED_RADIANS),
                entry("BtsMotionState.gear", MotionState.GEAR),
                entry("BtsMotionControl.size", MotionControl.SIZE),
                entry("BtsMotionControl.throttle", MotionControl.THROTTLE),
                entry("BtsMotionControl.brake", MotionControl.BRAKE),
                entry("BtsMotionControl.steering", MotionControl.STEERING),
                entry("BtsMotionControl.pitch", MotionControl.PITCH),
                entry("BtsMotionControl.yaw", MotionControl.YAW),
                entry("BtsMotionControl.roll", MotionControl.ROLL),
                entry("BtsMotionControl.lift", MotionControl.LIFT),
                entry("BtsMotionEnvironment.size", MotionEnvironment.SIZE),
                entry("BtsMotionEnvironment.gravity", MotionEnvironment.GRAVITY),
                entry("BtsMotionEnvironment.surface_normal", MotionEnvironment.SURFACE_NORMAL),
                entry("BtsMotionEnvironment.surface_friction", MotionEnvironment.SURFACE_FRICTION),
                entry("BtsMotionEnvironment.fluid_density", MotionEnvironment.FLUID_DENSITY),
                entry("BtsMotionEnvironment.grounded", MotionEnvironment.GROUNDED),
                entry("BtsMotionStep.size", MotionStep.SIZE),
                entry("BtsMotionStep.state", MotionStep.STATE),
                entry("BtsMotionStep.linear_acceleration", MotionStep.LINEAR_ACCELERATION),
                entry("BtsMotionStep.angular_acceleration", MotionStep.ANGULAR_ACCELERATION),
                entry("BtsMotionStep.traction_usage", MotionStep.TRACTION_USAGE),
                entry("BtsMotionStep.rollover_risk", MotionStep.ROLLOVER_RISK),
                entry("BtsMotionStep.stalled", MotionStep.STALLED),
                entry("BtsMotionModelSettings.size", MotionModelSettings.SIZE),
                entry("BtsMotionModelSettings.name", MotionModelSettings.NAME),
                entry("BtsMotionModelSettings.name_size", MotionModelSettings.NAME_SIZE),
                entry("BtsMotionModelSettings.user_data", MotionModelSettings.USER_DATA),
                entry("BtsMotionModelSettings.step", MotionModelSettings.STEP),
                entry("BtsMotionModelSettings.retain", MotionModelSettings.RETAIN),
                entry("BtsMotionModelSettings.release", MotionModelSettings.RELEASE),
                entry("BtsGroundVehicleMotionSettings.size", GroundVehicleMotionSettings.SIZE),
                entry("BtsGroundVehicleMotionSettings.mass", GroundVehicleMotionSettings.MASS),
                entry("BtsGroundVehicleMotionSettings.wheel_base", GroundVehicleMotionSettings.WHEEL_BASE),
                entry("BtsGroundVehicleMotionSettings.track_width", GroundVehicleMotionSettings.TRACK_WIDTH),
                entry(
                        "BtsGroundVehicleMotionSettings.center_of_mass_height",
                        GroundVehicleMotionSettings.CENTER_OF_MASS_HEIGHT),
                entry("BtsGroundVehicleMotionSettings.wheel_radius", GroundVehicleMotionSettings.WHEEL_RADIUS),
                entry(
                        "BtsGroundVehicleMotionSettings.maximum_engine_force",
                        GroundVehicleMotionSettings.MAXIMUM_ENGINE_FORCE),
                entry(
                        "BtsGroundVehicleMotionSettings.maximum_brake_force",
                        GroundVehicleMotionSettings.MAXIMUM_BRAKE_FORCE),
                entry("BtsGroundVehicleMotionSettings.aerodynamic_drag", GroundVehicleMotionSettings.AERODYNAMIC_DRAG),
                entry(
                        "BtsGroundVehicleMotionSettings.rolling_resistance",
                        GroundVehicleMotionSettings.ROLLING_RESISTANCE),
                entry(
                        "BtsGroundVehicleMotionSettings.maximum_steering_radians",
                        GroundVehicleMotionSettings.MAXIMUM_STEERING_RADIANS),
                entry(
                        "BtsGroundVehicleMotionSettings.final_drive_ratio",
                        GroundVehicleMotionSettings.FINAL_DRIVE_RATIO),
                entry(
                        "BtsGroundVehicleMotionSettings.idle_engine_speed",
                        GroundVehicleMotionSettings.IDLE_ENGINE_SPEED),
                entry(
                        "BtsGroundVehicleMotionSettings.redline_engine_speed",
                        GroundVehicleMotionSettings.REDLINE_ENGINE_SPEED),
                entry("BtsGroundVehicleMotionSettings.gear_ratios", GroundVehicleMotionSettings.GEAR_RATIOS),
                entry("BtsGroundVehicleMotionSettings.gear_count", GroundVehicleMotionSettings.GEAR_COUNT),
                entry("BtsSixDofMotionSettings.size", SixDofMotionSettings.SIZE),
                entry("BtsSixDofMotionSettings.mass", SixDofMotionSettings.MASS),
                entry("BtsSixDofMotionSettings.inertia", SixDofMotionSettings.INERTIA),
                entry("BtsSixDofMotionSettings.maximum_thrust", SixDofMotionSettings.MAXIMUM_THRUST),
                entry("BtsSixDofMotionSettings.maximum_lift", SixDofMotionSettings.MAXIMUM_LIFT),
                entry("BtsSixDofMotionSettings.wing_area", SixDofMotionSettings.WING_AREA),
                entry("BtsSixDofMotionSettings.lift_coefficient", SixDofMotionSettings.LIFT_COEFFICIENT),
                entry("BtsSixDofMotionSettings.drag_coefficient", SixDofMotionSettings.DRAG_COEFFICIENT),
                entry("BtsSixDofMotionSettings.maximum_control_torque", SixDofMotionSettings.MAXIMUM_CONTROL_TORQUE),
                entry("BtsSixDofMotionSettings.stall_speed", SixDofMotionSettings.STALL_SPEED),
                entry("BtsSixDofMotionSettings.gravity_scale", SixDofMotionSettings.GRAVITY_SCALE),
                entry("BtsNativeApi.motion_model_ground_vehicle", Api.MOTION_MODEL_GROUND_VEHICLE),
                entry("BtsNativeApi.motion_model_six_dof", Api.MOTION_MODEL_SIX_DOF),
                entry("BtsNativeApi.motion_model_custom", Api.MOTION_MODEL_CUSTOM),
                entry("BtsNativeApi.motion_model_destroy", Api.MOTION_MODEL_DESTROY),
                entry("BtsNativeApi.motion_model_step", Api.MOTION_MODEL_STEP),
                entry("BtsNativeApi.motion_model_drive", Api.MOTION_MODEL_DRIVE),
                entry("BtsDrivenSettings.size", DrivenSettings.SIZE),
                entry("BtsDrivenSettings.driver", DrivenSettings.DRIVER),
                entry("BtsDrivenSettings.environment", DrivenSettings.ENVIRONMENT),
                entry("BtsDrivenSettings.parking_enabled", DrivenSettings.PARKING_ENABLED),
                entry("BtsDrivenSettings.parking_speed", DrivenSettings.PARKING_SPEED),
                entry("BtsDrivenSettings.parking_angular_speed", DrivenSettings.PARKING_ANGULAR_SPEED),
                entry("BtsDrivenSettings.action_prediction", DrivenSettings.ACTION_PREDICTION),
                entry("BtsDrivenSettings.action_context", DrivenSettings.ACTION_CONTEXT),
                entry("BtsDrivenState.size", DrivenState.SIZE),
                entry("BtsDrivenState.motion", DrivenState.MOTION),
                entry("BtsDrivenState.control", DrivenState.CONTROL),
                entry("BtsDrivenState.observed_acceleration", DrivenState.OBSERVED_ACCELERATION),
                entry("BtsDrivenState.support", DrivenState.SUPPORT),
                entry("BtsReservationModelObservation.size", ReservationModelObservation.SIZE),
                entry("BtsReservationModelObservation.base", ReservationModelObservation.BASE),
                entry("BtsReservationModelObservation.dynamics", ReservationModelObservation.DYNAMICS),
                entry("BtsNativeApi.engine_model_recover_reservations", Api.ENGINE_MODEL_RECOVER_RESERVATIONS),
                entry("BtsNativeApi.engine_model_replan_reservations", Api.ENGINE_MODEL_REPLAN_RESERVATIONS),
                entry("BtsNativeApi.engine_model_navigate_reservations", Api.ENGINE_MODEL_NAVIGATE_RESERVATIONS),
                entry("BtsNativeApi.engine_model_navigate_formation", Api.ENGINE_MODEL_NAVIGATE_FORMATION),
                entry("BtsNativeApi.engine_model_reconsider_reservations", Api.ENGINE_MODEL_RECONSIDER_RESERVATIONS),
                entry("BtsNativeApi.engine_driven_step", Api.ENGINE_DRIVEN_STEP),
                entry("BtsNativeApi.engine_driven_schedule", Api.ENGINE_DRIVEN_SCHEDULE),
                entry("BtsNativeApi.action_trajectory_create", Api.ACTION_TRAJECTORY_CREATE),
                entry("BtsNativeApi.action_trajectory_destroy", Api.ACTION_TRAJECTORY_DESTROY),
                entry("BtsNativeApi.action_trajectory_sample", Api.ACTION_TRAJECTORY_SAMPLE),
                entry("BtsNativeApi.action_trajectory_custom", Api.ACTION_TRAJECTORY_CUSTOM),
                entry("BtsNativeApi.engine_capture_playback", Api.ENGINE_CAPTURE_PLAYBACK),
                entry("BtsNativeApi.playback_destroy", Api.PLAYBACK_DESTROY),
                entry("BtsNativeApi.playback_update", Api.PLAYBACK_UPDATE),
                entry("BtsNativeApi.playback_status", Api.PLAYBACK_STATUS),
                entry("BtsNativeApi.playback_capture_action", Api.PLAYBACK_CAPTURE_ACTION),
                entry("BtsNativeApi.playback_complete_action", Api.PLAYBACK_COMPLETE_ACTION),
                entry("BtsNativeApi.playback_motion_plan", Api.PLAYBACK_MOTION_PLAN),
                entry("BtsNativeApi.action_trajectory_reserved_step", Api.ACTION_TRAJECTORY_RESERVED_STEP),
                entry("BtsNativeApi.action_trajectory_advance", Api.ACTION_TRAJECTORY_ADVANCE),
                entry("BtsNativeApi.action_trajectory_schedule", Api.ACTION_TRAJECTORY_SCHEDULE),
                entry("BtsActionTrajectoryCallbacks.size", ActionTrajectoryCallbacks.SIZE),
                entry("BtsActionTrajectoryCallbacks.duration", ActionTrajectoryCallbacks.DURATION),
                entry("BtsActionTrajectoryCallbacks.user_data", ActionTrajectoryCallbacks.USER_DATA),
                entry("BtsActionTrajectoryCallbacks.sample", ActionTrajectoryCallbacks.SAMPLE),
                entry("BtsActionTrajectoryCallbacks.retain", ActionTrajectoryCallbacks.RETAIN),
                entry("BtsActionTrajectoryCallbacks.release", ActionTrajectoryCallbacks.RELEASE),
                entry("BtsDrivenInput.size", DrivenInput.SIZE),
                entry("BtsDrivenInput.controller", DrivenInput.CONTROLLER),
                entry("BtsDrivenInput.model", DrivenInput.MODEL),
                entry("BtsDrivenInput.settings", DrivenInput.SETTINGS),
                entry("BtsDrivenInput.observed", DrivenInput.OBSERVED),
                entry("BtsDrivenMovement.size", DrivenMovement.SIZE),
                entry("BtsDrivenMovement.status", DrivenMovement.STATUS),
                entry("BtsDrivenMovement.next", DrivenMovement.NEXT),
                entry("BtsDrivenMovement.movement", DrivenMovement.MOVEMENT),
                entry("BtsDrivenMovement.model_steps", DrivenMovement.MODEL_STEPS),
                entry("BtsDrivenScheduleInfo.size", DrivenScheduleInfo.SIZE),
                entry("BtsDrivenScheduleInfo.path_status", DrivenScheduleInfo.PATH_STATUS),
                entry("BtsDrivenScheduleInfo.steps", DrivenScheduleInfo.STEPS),
                entry("BtsDrivenScheduleInfo.model_steps", DrivenScheduleInfo.MODEL_STEPS),
                entry("BtsDrivenScheduleInfo.point_count", DrivenScheduleInfo.POINT_COUNT),
                entry("BtsDrivenScheduleInfo.terminal", DrivenScheduleInfo.TERMINAL),
                entry("BtsPreparedTrafficAgent.size", PreparedTrafficAgent.SIZE),
                entry("BtsPreparedTrafficAgent.current", PreparedTrafficAgent.CURRENT),
                entry("BtsPreparedTrafficAgent.candidate", PreparedTrafficAgent.CANDIDATE),
                entry("BtsPreparedTrafficAgent.current_stamps", PreparedTrafficAgent.CURRENT_STAMPS),
                entry("BtsPreparedTrafficAgent.current_stamp_count", PreparedTrafficAgent.CURRENT_STAMP_COUNT),
                entry("BtsPreparedTrafficAgent.candidate_stamps", PreparedTrafficAgent.CANDIDATE_STAMPS),
                entry("BtsPreparedTrafficAgent.candidate_stamp_count", PreparedTrafficAgent.CANDIDATE_STAMP_COUNT),
                entry("BtsPreparedTrafficAgent.maximum_speed", PreparedTrafficAgent.MAXIMUM_SPEED),
                entry("BtsPreparedTrafficAgent.reserved", PreparedTrafficAgent.RESERVED),
                entry("BtsPreparedTrafficAgent.current_destination", PreparedTrafficAgent.CURRENT_DESTINATION),
                entry("BtsPreparedTrafficAgent.candidate_destination", PreparedTrafficAgent.CANDIDATE_DESTINATION),
                entry("BtsPreparedReservation.size", PreparedReservation.SIZE),
                entry("BtsPreparedReservation.body", PreparedReservation.BODY),
                entry("BtsPreparedReservation.observed", PreparedReservation.OBSERVED),
                entry("BtsPreparedReservation.schedule", PreparedReservation.SCHEDULE),
                entry("BtsPreparedReservation.points", PreparedReservation.POINTS),
                entry("BtsPreparedReservation.point_count", PreparedReservation.POINT_COUNT),
                entry("BtsPreparedReservation.can_wait", PreparedReservation.CAN_WAIT),
                entry("BtsPreparedReservation.reserved", PreparedReservation.RESERVED),
                entry("BtsNativeApi.reservations_publish_prepared", Api.RESERVATIONS_PUBLISH_PREPARED),
                entry("BtsDrivenReservationBody.size", DrivenReservationBody.SIZE),
                entry("BtsDrivenReservationBody.revision", DrivenReservationBody.REVISION),
                entry("BtsDrivenReservationBody.identity", DrivenReservationBody.IDENTITY),
                entry("BtsDrivenReservationBody.radius", DrivenReservationBody.RADIUS),
                entry("BtsDrivenReservationBody.center_offset", DrivenReservationBody.CENTER_OFFSET),
                entry("BtsReservedDrivenMovement.size", ReservedDrivenMovement.SIZE),
                entry("BtsReservedDrivenMovement.driven", ReservedDrivenMovement.DRIVEN),
                entry("BtsReservedDrivenMovement.reservation", ReservedDrivenMovement.RESERVATION),
                entry("BtsReservedDrivenMovement.waiting", ReservedDrivenMovement.WAITING),
                entry("BtsDrivenReservationAgent.size", DrivenReservationAgent.SIZE),
                entry("BtsDrivenReservationAgent.input", DrivenReservationAgent.INPUT),
                entry("BtsDrivenReservationAgent.body", DrivenReservationAgent.BODY),
                entry("BtsNativeApi.driven_step", Api.DRIVEN_STEP),
                entry("BtsNativeApi.driven_schedule", Api.DRIVEN_SCHEDULE),
                entry("BtsNativeApi.driven_reserved_step", Api.DRIVEN_RESERVED_STEP),
                entry("BtsNativeApi.driven_recover", Api.DRIVEN_RECOVER),
                entry("BtsMotionDriverSettings.size", MotionDriverSettings.SIZE),
                entry("BtsMotionDriverSettings.horizon", MotionDriverSettings.HORIZON),
                entry("BtsMotionDriverSettings.prediction_steps", MotionDriverSettings.PREDICTION_STEPS),
                entry("BtsMotionDriverSettings.sweeps", MotionDriverSettings.SWEEPS),
                entry("BtsMotionDriverSettings.orientation_weight", MotionDriverSettings.ORIENTATION_WEIGHT),
                entry("BtsMotionDriverSettings.angular_velocity_weight", MotionDriverSettings.ANGULAR_VELOCITY_WEIGHT),
                entry("BtsMotionDriverResult.size", MotionDriverResult.SIZE),
                entry("BtsMotionDriverResult.motion", MotionDriverResult.MOTION),
                entry("BtsMotionDriverResult.control", MotionDriverResult.CONTROL),
                entry("BtsMotionDriverResult.model_steps", MotionDriverResult.MODEL_STEPS),
                entry("BtsNativeApi.motion_model_registry_create", Api.MOTION_MODEL_REGISTRY_CREATE),
                entry("BtsNativeApi.motion_model_registry_destroy", Api.MOTION_MODEL_REGISTRY_DESTROY),
                entry("BtsNativeApi.motion_model_registry_register", Api.MOTION_MODEL_REGISTRY_REGISTER),
                entry("BtsNativeApi.motion_model_registry_unregister", Api.MOTION_MODEL_REGISTRY_UNREGISTER),
                entry("BtsNativeApi.motion_model_registry_resolve", Api.MOTION_MODEL_REGISTRY_RESOLVE),
                entry("BtsNativeApi.motion_model_registry_copy_ids", Api.MOTION_MODEL_REGISTRY_COPY_IDS),
                entry("BtsNativeApi.motion_model_copy_name", Api.MOTION_MODEL_COPY_NAME),
                entry("BtsNativeApi.motion_model_registry_clear", Api.MOTION_MODEL_REGISTRY_CLEAR),
                entry("BtsNativeApi.smoothing_strategy_create", Api.SMOOTHING_STRATEGY_CREATE),
                entry("BtsNativeApi.smoothing_strategy_destroy", Api.SMOOTHING_STRATEGY_DESTROY),
                entry("BtsNativeApi.trajectory_create_custom", Api.TRAJECTORY_CREATE_CUSTOM),
                entry("BtsNativeApi.movement_set_trajectory_custom", Api.MOVEMENT_SET_TRAJECTORY_CUSTOM),
                entry("BtsQueryPolicyContext.size", QueryPolicyContext.SIZE),
                entry("BtsQueryPolicyContext.domain", QueryPolicyContext.DOMAIN),
                entry("BtsQueryPolicyContext.source", QueryPolicyContext.SOURCE),
                entry("BtsQueryPolicyContext.revision", QueryPolicyContext.REVISION),
                entry("BtsQueryPolicyContext.reference_frame", QueryPolicyContext.REFERENCE_FRAME),
                entry("BtsQueryPolicyContext.frame_revision", QueryPolicyContext.FRAME_REVISION),
                entry("BtsQueryPolicyContext.from", QueryPolicyContext.FROM),
                entry("BtsQueryPolicyContext.to", QueryPolicyContext.TO),
                entry("BtsQueryPolicyContext.from_reference", QueryPolicyContext.FROM_REFERENCE),
                entry("BtsQueryPolicyContext.to_reference", QueryPolicyContext.TO_REFERENCE),
                entry("BtsQueryPolicyContext.operation", QueryPolicyContext.OPERATION),
                entry("BtsQueryPolicyContext.default_value", QueryPolicyContext.DEFAULT_VALUE),
                entry("BtsQueryPolicySettings.size", QueryPolicySettings.SIZE),
                entry("BtsQueryPolicySettings.operations", QueryPolicySettings.OPERATIONS),
                entry("BtsQueryPolicySettings.reserved", QueryPolicySettings.RESERVED),
                entry("BtsQueryPolicySettings.user_data", QueryPolicySettings.USER_DATA),
                entry("BtsQueryPolicySettings.evaluate", QueryPolicySettings.EVALUATE),
                entry("BtsQueryPolicySettings.retain", QueryPolicySettings.RETAIN),
                entry("BtsQueryPolicySettings.release", QueryPolicySettings.RELEASE),
                entry("BtsNavigationPathQuery.custom_policy", PathQuery.CUSTOM_POLICY),
                entry("BtsNativeApi.query_policy_create", Api.QUERY_POLICY_CREATE),
                entry("BtsNativeApi.query_policy_destroy", Api.QUERY_POLICY_DESTROY),
                entry("BtsNativeApi.query_capabilities", Api.QUERY_CAPABILITIES),
                entry("BtsNativeApi.engine_query_capabilities", Api.ENGINE_QUERY_CAPABILITIES),
                entry("BtsInspectionInfo.work_items", InspectionInfo.WORK_ITEMS),
                entry("BtsInspectionInfo.size", InspectionInfo.SIZE),
                entry("BtsInspectionInfo.status", InspectionInfo.STATUS),
                entry("BtsInspectionInfo.supported_layers", InspectionInfo.SUPPORTED_LAYERS),
                entry("BtsInspectionInfo.available_layers", InspectionInfo.AVAILABLE_LAYERS),
                entry("BtsInspectionInfo.truncated_layers", InspectionInfo.TRUNCATED_LAYERS),
                entry("BtsInspectionInfo.domain", InspectionInfo.DOMAIN),
                entry("BtsInspectionInfo.source", InspectionInfo.SOURCE),
                entry("BtsInspectionInfo.revision", InspectionInfo.REVISION),
                entry("BtsInspectionInfo.reference_frame", InspectionInfo.REFERENCE_FRAME),
                entry("BtsInspectionInfo.frame_revision", InspectionInfo.FRAME_REVISION),
                entry("BtsInspectionInfo.primitive_count", InspectionInfo.PRIMITIVE_COUNT),
                entry("BtsInspectionPrimitive.size", InspectionPrimitive.SIZE),
                entry("BtsInspectionPrimitive.kind", InspectionPrimitive.KIND),
                entry("BtsInspectionPrimitive.layer", InspectionPrimitive.LAYER),
                entry("BtsInspectionPrimitive.reference", InspectionPrimitive.REFERENCE),
                entry("BtsInspectionPrimitive.source", InspectionPrimitive.SOURCE),
                entry("BtsInspectionPrimitive.region", InspectionPrimitive.REGION),
                entry("BtsInspectionPrimitive.reserved", InspectionPrimitive.RESERVED),
                entry("BtsInspectionPrimitive.points", InspectionPrimitive.POINTS),
                entry("BtsNativeApi.volume_inspect", Api.VOLUME_INSPECT),
                entry("BtsNativeApi.ground_inspect", Api.GROUND_INSPECT),
                entry("BtsNativeApi.engine_inspect", Api.ENGINE_INSPECT),
                entry("BtsNativeApi.inspection_destroy", Api.INSPECTION_DESTROY),
                entry("BtsNativeApi.inspection_get_info", Api.INSPECTION_GET_INFO),
                entry("BtsNativeApi.inspection_get_primitive", Api.INSPECTION_GET_PRIMITIVE),
                entry("BtsNativeApi.streaming_residency", Api.STREAMING_RESIDENCY),
                entry("BtsNativeApi.streaming_residency_hint", Api.STREAMING_RESIDENCY_HINT),
                entry("BtsNativeApi.streaming_invoker_velocity", Api.STREAMING_INVOKER_VELOCITY),
                entry("BtsNativeApi.surface_streaming_residency", Api.SURFACE_STREAMING_RESIDENCY),
                entry("BtsNativeApi.surface_streaming_residency_hint", Api.SURFACE_STREAMING_RESIDENCY_HINT),
                entry("BtsNativeApi.surface_streaming_invoker_velocity", Api.SURFACE_STREAMING_INVOKER_VELOCITY),
                entry("BtsNavigationResidencySettings.size", NavigationResidencySettings.SIZE),
                entry(
                        "BtsNavigationResidencySettings.prediction_seconds",
                        NavigationResidencySettings.PREDICTION_SECONDS),
                entry(
                        "BtsNavigationResidencySettings.retention_distance",
                        NavigationResidencySettings.RETENTION_DISTANCE),
                entry(
                        "BtsNavigationResidencySettings.rebuild_cost_weight",
                        NavigationResidencySettings.REBUILD_COST_WEIGHT),
                entry(
                        "BtsNavigationResidencySettings.evict_under_pressure",
                        NavigationResidencySettings.EVICT_UNDER_PRESSURE),
                entry("BtsNavigationResidencyHint.size", NavigationResidencyHint.SIZE),
                entry("BtsNavigationResidencyHint.rebuild_cost_ms", NavigationResidencyHint.REBUILD_COST_MS),
                entry("BtsNavigationResidencyHint.pinned", NavigationResidencyHint.PINNED),
                entry("BtsNativeApi.reservations_preview_catalog", Api.RESERVATIONS_PREVIEW_CATALOG),
                entry("BtsNativeApi.reservations_publish_catalog", Api.RESERVATIONS_PUBLISH_CATALOG),
                entry("BtsNativeApi.engine_replan_catalog", Api.ENGINE_REPLAN_CATALOG),
                entry("BtsNativeApi.engine_navigate_catalog", Api.ENGINE_NAVIGATE_CATALOG),
                entry("BtsPreparedReservationCatalog.size", PreparedReservationCatalog.SIZE),
                entry("BtsPreparedReservationCatalog.routes", PreparedReservationCatalog.ROUTES),
                entry("BtsPreparedReservationCatalog.route_count", PreparedReservationCatalog.ROUTE_COUNT),
                entry("BtsPreparedReservationCatalog.destination", PreparedReservationCatalog.DESTINATION),
                entry("BtsReservationCatalogDestination.size", ReservationCatalogDestination.SIZE),
                entry("BtsReservationCatalogDestination.position", ReservationCatalogDestination.POSITION),
                entry("BtsReservationCatalogDestination.tolerance", ReservationCatalogDestination.TOLERANCE),
                entry("BtsReservationRouteCatalogSettings.size", ReservationRouteCatalogSettings.SIZE),
                entry("BtsReservationRouteCatalogSettings.struct_size", ReservationRouteCatalogSettings.STRUCT_SIZE),
                entry(
                        "BtsReservationRouteCatalogSettings.struct_version",
                        ReservationRouteCatalogSettings.STRUCT_VERSION),
                entry("BtsReservationRouteCatalogSettings.algorithm", ReservationRouteCatalogSettings.ALGORITHM),
                entry(
                        "BtsReservationRouteCatalogSettings.exclusion_radius",
                        ReservationRouteCatalogSettings.EXCLUSION_RADIUS),
                entry(
                        "BtsReservationRouteCatalogSettings.maximum_routes",
                        ReservationRouteCatalogSettings.MAXIMUM_ROUTES),
                entry(
                        "BtsReservationRouteCatalogSettings.maximum_bytes",
                        ReservationRouteCatalogSettings.MAXIMUM_BYTES),
                entry("BtsReservationCatalogBuffer.size", ReservationCatalogBuffer.SIZE),
                entry("BtsReservationCatalogBuffer.struct_size", ReservationCatalogBuffer.STRUCT_SIZE),
                entry("BtsReservationCatalogBuffer.struct_version", ReservationCatalogBuffer.STRUCT_VERSION),
                entry("BtsReservationCatalogBuffer.recovery", ReservationCatalogBuffer.RECOVERY),
                entry("BtsReservationCatalogBuffer.selected_routes", ReservationCatalogBuffer.SELECTED_ROUTES),
                entry("BtsReservationCatalogBuffer.selected_capacity", ReservationCatalogBuffer.SELECTED_CAPACITY),
                entry("BtsReservationCatalogBuffer.selected_count", ReservationCatalogBuffer.SELECTED_COUNT),
                entry(
                        "BtsReservationCatalogBuffer.high_level_admissions",
                        ReservationCatalogBuffer.HIGH_LEVEL_ADMISSIONS),
                entry("BtsReservationCatalogBuffer.expansions", ReservationCatalogBuffer.EXPANSIONS),
                entry("BtsReservationCatalogBuffer.conflict_witnesses", ReservationCatalogBuffer.CONFLICT_WITNESSES),
                entry("BtsReservationCatalogBuffer.peak_admitted_bytes", ReservationCatalogBuffer.PEAK_ADMITTED_BYTES),
                entry(
                        "BtsReservationCatalogBuffer.total_arrival_seconds",
                        ReservationCatalogBuffer.TOTAL_ARRIVAL_SECONDS),
                entry("BtsReservationCatalogBuffer.fine_queries", ReservationCatalogBuffer.FINE_QUERIES),
                entry("BtsReservationCatalogBuffer.prepared_routes", ReservationCatalogBuffer.PREPARED_ROUTES),
                entry(
                        "BtsReservationCatalogBuffer.peak_retained_preparation_bytes",
                        ReservationCatalogBuffer.PEAK_RETAINED_PREPARATION_BYTES),
                entry("BtsNativeApi.size", Size.NATIVE_API),
                entry("BtsNativeApi.abi_major", Api.ABI_MAJOR),
                entry("BtsNativeApi.abi_minor", Api.ABI_MINOR),
                entry("BtsNativeApi.api_version", Api.API_VERSION),
                entry("BtsNativeApi.get_version", Api.GET_VERSION),
                entry("BtsNativeApi.get_last_error", Api.GET_LAST_ERROR),
                entry("BtsNativeApi.volume_create", Api.VOLUME_CREATE),
                entry("BtsNativeApi.volume_destroy", Api.VOLUME_DESTROY),
                entry("BtsNativeApi.volume_id", Api.VOLUME_ID),
                entry("BtsNativeApi.volume_set_occupied", Api.VOLUME_SET_OCCUPIED),
                entry("BtsNativeApi.path_find", Api.PATH_FIND),
                entry("BtsNativeApi.path_destroy", Api.PATH_DESTROY),
                entry("BtsNativeApi.path_get_count", Api.PATH_GET_COUNT),
                entry("BtsNativeApi.path_get_point", Api.PATH_GET_POINT),
                entry("BtsNativeApi.path_get_info", Api.PATH_GET_INFO),
                entry("BtsNativeApi.world_create", Api.WORLD_CREATE),
                entry("BtsNativeApi.world_destroy", Api.WORLD_DESTROY),
                entry("BtsNativeApi.world_add_volume", Api.WORLD_ADD_VOLUME),
                entry("BtsNativeApi.world_remove_volume", Api.WORLD_REMOVE_VOLUME),
                entry("BtsNativeApi.world_capture_snapshot", Api.WORLD_CAPTURE_SNAPSHOT),
                entry("BtsNativeApi.snapshot_destroy", Api.SNAPSHOT_DESTROY),
                entry("BtsNativeApi.snapshot_get_info", Api.SNAPSHOT_GET_INFO),
                entry("BtsNativeApi.snapshot_find_path", Api.SNAPSHOT_FIND_PATH),
                entry("BtsNativeApi.scheduler_create", Api.SCHEDULER_CREATE),
                entry("BtsNativeApi.scheduler_destroy", Api.SCHEDULER_DESTROY),
                entry("BtsNativeApi.scheduler_submit", Api.SCHEDULER_SUBMIT),
                entry("BtsNativeApi.scheduler_get_stats", Api.SCHEDULER_GET_STATS),
                entry("BtsNativeApi.query_destroy", Api.QUERY_DESTROY),
                entry("BtsNativeApi.query_id", Api.QUERY_ID),
                entry("BtsNativeApi.query_state", Api.QUERY_STATE),
                entry("BtsNativeApi.query_cancel", Api.QUERY_CANCEL),
                entry("BtsNativeApi.query_wait", Api.QUERY_WAIT),
                entry("BtsNativeApi.query_get_result", Api.QUERY_GET_RESULT),
                entry("BtsNativeApi.trajectory_create", Api.TRAJECTORY_CREATE),
                entry("BtsNativeApi.trajectory_destroy", Api.TRAJECTORY_DESTROY),
                entry("BtsNativeApi.trajectory_get_info", Api.TRAJECTORY_GET_INFO),
                entry("BtsNativeApi.trajectory_sample", Api.TRAJECTORY_SAMPLE),
                entry("BtsNativeApi.movement_create", Api.MOVEMENT_CREATE),
                entry("BtsNativeApi.movement_destroy", Api.MOVEMENT_DESTROY),
                entry("BtsNativeApi.movement_set_path", Api.MOVEMENT_SET_PATH),
                entry("BtsNativeApi.movement_set_trajectory", Api.MOVEMENT_SET_TRAJECTORY),
                entry("BtsNativeApi.movement_update", Api.MOVEMENT_UPDATE),
                entry("BtsNativeApi.movement_clear", Api.MOVEMENT_CLEAR),
                entry("BtsNativeApi.volume_replace_occupied", Api.VOLUME_REPLACE_OCCUPIED),
                entry("BtsNativeApi.ground_create", Api.GROUND_CREATE),
                entry("BtsNativeApi.ground_destroy", Api.GROUND_DESTROY),
                entry("BtsNativeApi.ground_get_info", Api.GROUND_GET_INFO),
                entry("BtsNativeApi.ground_find_path", Api.GROUND_FIND_PATH),
                entry("BtsNativeApi.ground_capture_debug", Api.GROUND_CAPTURE_DEBUG),
                entry("BtsNativeApi.ground_debug_destroy", Api.GROUND_DEBUG_DESTROY),
                entry("BtsNativeApi.ground_debug_get_info", Api.GROUND_DEBUG_GET_INFO),
                entry("BtsNativeApi.ground_debug_get_tile", Api.GROUND_DEBUG_GET_TILE),
                entry("BtsNativeApi.ground_debug_get_polygon", Api.GROUND_DEBUG_GET_POLYGON),
                entry("BtsNativeApi.ground_debug_get_link", Api.GROUND_DEBUG_GET_LINK),
                entry("BtsNativeApi.engine_create", Api.ENGINE_CREATE),
                entry("BtsNativeApi.engine_destroy", Api.ENGINE_DESTROY),
                entry("BtsNativeApi.engine_add_volume", Api.ENGINE_ADD_VOLUME),
                entry("BtsNativeApi.engine_build_surface", Api.ENGINE_BUILD_SURFACE),
                entry("BtsNativeApi.engine_build_ground", Api.ENGINE_BUILD_GROUND),
                entry("BtsNativeApi.engine_remove_region", Api.ENGINE_REMOVE_REGION),
                entry("BtsNativeApi.engine_agent_create", Api.ENGINE_AGENT_CREATE),
                entry("BtsNativeApi.engine_agent_destroy", Api.ENGINE_AGENT_DESTROY),
                entry("BtsNativeApi.engine_navigate", Api.ENGINE_NAVIGATE),
                entry("BtsNativeApi.engine_cancel", Api.ENGINE_CANCEL),
                entry("BtsNativeApi.engine_update", Api.ENGINE_UPDATE),
                entry("BtsNativeApi.engine_update_action", Api.ENGINE_UPDATE_ACTION),
                entry("BtsNativeApi.reservations_compare_prepared", Api.RESERVATIONS_COMPARE_PREPARED),
                entry("BtsNativeApi.engine_set_braking", Api.ENGINE_SET_BRAKING),
                entry("BtsNativeApi.provider_routes_create", Api.PROVIDER_ROUTES_CREATE),
                entry("BtsNativeApi.provider_routes_destroy", Api.PROVIDER_ROUTES_DESTROY),
                entry("BtsNativeApi.provider_routes_find", Api.PROVIDER_ROUTES_FIND),
                entry("BtsNativeApi.provider_routes_field", Api.PROVIDER_ROUTES_FIELD),
                entry("BtsNativeApi.provider_routes_info", Api.PROVIDER_ROUTES_INFO),
                entry("BtsNativeApi.provider_routes_clear", Api.PROVIDER_ROUTES_CLEAR),
                entry("BtsNativeApi.domain_routes_provider_info", Api.DOMAIN_ROUTES_PROVIDER_INFO),
                entry("BtsNativeApi.provider_routes_source", Api.PROVIDER_ROUTES_SOURCE),
                entry("BtsNativeApi.provider_routes_copy", Api.PROVIDER_ROUTES_COPY),
                entry("BtsNativeApi.flow_copy_positions", Api.FLOW_COPY_POSITIONS),
                entry("BtsNativeApi.formation_next", Api.FORMATION_NEXT),
                entry("BtsNativeApi.engine_traffic_playback", Api.ENGINE_TRAFFIC_PLAYBACK),
                entry("BtsNativeApi.engine_formation_playback", Api.ENGINE_FORMATION_PLAYBACK),
                entry("BtsNativeApi.engine_replan_playback", Api.ENGINE_REPLAN_PLAYBACK),
                entry("BtsNativeApi.engine_recover_playback", Api.ENGINE_RECOVER_PLAYBACK),
                entry("BtsNativeApi.playback_schedule", Api.PLAYBACK_SCHEDULE),
                entry("BtsNativeApi.domain_routes_create", Api.DOMAIN_ROUTES_CREATE),
                entry("BtsNativeApi.domain_routes_destroy", Api.DOMAIN_ROUTES_DESTROY),
                entry("BtsNativeApi.domain_routes_clear", Api.DOMAIN_ROUTES_CLEAR),
                entry("BtsNativeApi.domain_routes_info", Api.DOMAIN_ROUTES_INFO),
                entry("BtsNativeApi.engine_set_domain_routes", Api.ENGINE_SET_DOMAIN_ROUTES),
                entry("BtsNativeApi.engine_get_status", Api.ENGINE_GET_STATUS),
                entry("BtsNativeApi.engine_get_route", Api.ENGINE_GET_ROUTE),
                entry("BtsNativeApi.engine_capture_ground_debug", Api.ENGINE_CAPTURE_GROUND_DEBUG),
                entry("BtsNativeApi.engine_get_ground_info", Api.ENGINE_GET_GROUND_INFO),
                entry("BtsNativeApi.engine_navigate_query", Api.ENGINE_NAVIGATE_QUERY),
                entry("BtsNativeApi.engine_build_volume", Api.ENGINE_BUILD_VOLUME),
                entry("BtsNativeApi.engine_connect_regions", Api.ENGINE_CONNECT_REGIONS),
                entry("BtsNativeApi.engine_build_ground_stream", Api.ENGINE_BUILD_GROUND_STREAM),
                entry("BtsNativeApi.engine_synchronize_ground_stream", Api.ENGINE_SYNCHRONIZE_GROUND_STREAM),
                entry("BtsNativeApi.movement_get_progress", Api.MOVEMENT_GET_PROGRESS),
                entry("BtsNativeApi.engine_navigate_async", Api.ENGINE_NAVIGATE_ASYNC),
                entry("BtsNativeApi.engine_navigate_through", Api.ENGINE_NAVIGATE_THROUGH),
                entry("BtsNativeApi.engine_append_destination", Api.ENGINE_APPEND_DESTINATION),
                entry("BtsNativeApi.engine_request_destroy", Api.ENGINE_REQUEST_DESTROY),
                entry("BtsNativeApi.engine_request_id", Api.ENGINE_REQUEST_ID),
                entry("BtsNativeApi.engine_request_state", Api.ENGINE_REQUEST_STATE),
                entry("BtsNativeApi.engine_request_cancel", Api.ENGINE_REQUEST_CANCEL),
                entry("BtsNativeApi.engine_request_wait", Api.ENGINE_REQUEST_WAIT),
                entry("BtsNativeApi.engine_request_get_result", Api.ENGINE_REQUEST_GET_RESULT),
                entry("BtsNativeApi.engine_notify_changed", Api.ENGINE_NOTIFY_CHANGED),
                entry("BtsNativeApi.engine_get_runtime_stats", Api.ENGINE_GET_RUNTIME_STATS),
                entry("BtsNativeApi.engine_observe_temporary_obstacle", Api.ENGINE_OBSERVE_TEMPORARY_OBSTACLE),
                entry("BtsNativeApi.engine_remove_temporary_obstacle", Api.ENGINE_REMOVE_TEMPORARY_OBSTACLE),
                entry("BtsNativeApi.engine_get_motion_plan", Api.ENGINE_GET_MOTION_PLAN),
                entry("BtsNativeApi.motion_plan_destroy", Api.MOTION_PLAN_DESTROY),
                entry("BtsNativeApi.motion_plan_get_info", Api.MOTION_PLAN_GET_INFO),
                entry("BtsNativeApi.motion_plan_sample", Api.MOTION_PLAN_SAMPLE),
                entry("BtsNativeApi.motion_plan_get_path", Api.MOTION_PLAN_GET_PATH),
                entry("BtsNativeApi.motion_plan_get_diagnostics", Api.MOTION_PLAN_GET_DIAGNOSTICS),
                entry("BtsNativeApi.motion_plan_get_segment_count", Api.MOTION_PLAN_GET_SEGMENT_COUNT),
                entry("BtsNativeApi.motion_plan_get_segment", Api.MOTION_PLAN_GET_SEGMENT),
                entry("BtsNativeApi.motion_plan_get_departure", Api.MOTION_PLAN_GET_DEPARTURE),
                entry("BtsNativeApi.motion_plan_get_departure_guide_point", Api.MOTION_PLAN_GET_DEPARTURE_GUIDE_POINT),
                entry("BtsNativeApi.path_get_corridor_count", Api.PATH_GET_CORRIDOR_COUNT),
                entry("BtsNativeApi.path_capture_corridor", Api.PATH_CAPTURE_CORRIDOR),
                entry("BtsNativeApi.corridor_destroy", Api.CORRIDOR_DESTROY),
                entry("BtsNativeApi.corridor_get_info", Api.CORRIDOR_GET_INFO),
                entry("BtsNativeApi.corridor_copy_vertices", Api.CORRIDOR_COPY_VERTICES),
                entry("BtsNativeApi.corridor_copy_triangles", Api.CORRIDOR_COPY_TRIANGLES),
                entry("BtsNativeApi.corridor_copy_cells", Api.CORRIDOR_COPY_CELLS),
                entry("BtsNativeApi.engine_register_external_action", Api.ENGINE_REGISTER_EXTERNAL_ACTION),
                entry("BtsNativeApi.engine_unregister_external_action", Api.ENGINE_UNREGISTER_EXTERNAL_ACTION),
                entry("BtsNativeApi.engine_capture_pending_action", Api.ENGINE_CAPTURE_PENDING_ACTION),
                entry("BtsNativeApi.action_destroy", Api.ACTION_DESTROY),
                entry("BtsNativeApi.action_get_info", Api.ACTION_GET_INFO),
                entry("BtsNativeApi.action_copy_guide_points", Api.ACTION_COPY_GUIDE_POINTS),
                entry("BtsNativeApi.engine_complete_action", Api.ENGINE_COMPLETE_ACTION),
                entry("BtsNativeApi.engine_get_ground_stream_state", Api.ENGINE_GET_GROUND_STREAM_STATE),
                entry("BtsNativeApi.engine_connect_guided_regions", Api.ENGINE_CONNECT_GUIDED_REGIONS),
                entry("BtsNativeApi.engine_build_ground_lod", Api.ENGINE_BUILD_GROUND_LOD),
                entry("BtsNativeApi.steering_evaluate", Api.STEERING_EVALUATE),
                entry("BtsNativeApi.trajectory_create_configured", Api.TRAJECTORY_CREATE_CONFIGURED),
                entry("BtsNativeApi.movement_set_trajectory_configured", Api.MOVEMENT_SET_TRAJECTORY_CONFIGURED),
                entry("BtsGroundLodLevelRequest.size", Size.GROUND_LOD_LEVEL_REQUEST),
                entry("BtsGroundLodLevelRequest.ground", GroundLodLevelRequest.GROUND),
                entry("BtsGroundLodLevelRequest.streaming", GroundLodLevelRequest.STREAMING),
                entry("BtsGroundLodLevelRequest.output_region", GroundLodLevelRequest.OUTPUT_REGION),
                entry("BtsGroundLodLevelRequest.output_update", GroundLodLevelRequest.OUTPUT_UPDATE),
                entry("BtsGroundLodResultInfo.size", Size.GROUND_LOD_RESULT_INFO),
                entry("BtsGroundLodResultInfo.stage", GroundLodResultInfo.STAGE),
                entry("BtsGroundLodResultInfo.reserved", GroundLodResultInfo.RESERVED),
                entry("BtsGroundLodResultInfo.failed_level", GroundLodResultInfo.FAILED_LEVEL),
                entry("BtsGroundLodResultInfo.attempted_level_count", GroundLodResultInfo.ATTEMPTED_LEVEL_COUNT),
                entry("BtsGroundLodResultInfo.input_triangle_count", GroundLodResultInfo.INPUT_TRIANGLE_COUNT),
                entry("BtsTrajectoryConstraintStamp.size", Size.TRAJECTORY_CONSTRAINT_STAMP),
                entry("BtsTrajectoryConstraintStamp.domain", CollisionStamp.DOMAIN),
                entry("BtsTrajectoryConstraintStamp.source", CollisionStamp.SOURCE),
                entry("BtsTrajectoryConstraintStamp.revision", CollisionStamp.REVISION),
                entry("BtsTrajectoryConstraint.preferred_room", Collision.PREFERRED_ROOM),
                entry("BtsNavigationProviderSettings.inspect", ProviderSettings.INSPECT),
                entry("BtsNavigationProviderSettings.capture_constraint", ProviderSettings.CAPTURE_CONSTRAINT),
                entry("BtsTrajectoryConstraint.size", Size.TRAJECTORY_CONSTRAINT),
                entry("BtsTrajectoryConstraint.user_data", Collision.USER_DATA),
                entry("BtsTrajectoryConstraint.stamp", Collision.STAMP),
                entry("BtsTrajectoryConstraint.contains", Collision.CONTAINS),
                entry("BtsTrajectoryConstraint.permits_segment", Collision.PERMITS_SEGMENT),
                entry("BtsNavigationActionPolicy.size", Size.ACTION_POLICY),
                entry("BtsNavigationActionPolicy.capacity", ActionPolicy.CAPACITY),
                entry("BtsNavigationActionPolicy.timeout_seconds", ActionPolicy.TIMEOUT_SECONDS),
                entry("BtsNavigationActionPolicy.reserved", ActionPolicy.RESERVED),
                entry("BtsNavigationActionPolicy.require_landing_support", ActionPolicy.REQUIRE_LANDING_SUPPORT),
                entry("BtsNavigationActionInfo.size", Size.ACTION_INFO),
                entry("BtsNavigationActionInfo.execution_id", ActionInfo.EXECUTION_ID),
                entry("BtsNavigationActionInfo.request_id", ActionInfo.REQUEST_ID),
                entry("BtsNavigationActionInfo.elapsed_seconds", ActionInfo.ELAPSED_SECONDS),
                entry("BtsNavigationActionInfo.timeout_seconds", ActionInfo.TIMEOUT_SECONDS),
                entry("BtsNavigationActionInfo.segment_index", ActionInfo.SEGMENT_INDEX),
                entry("BtsNavigationActionInfo.require_landing_support", ActionInfo.REQUIRE_LANDING_SUPPORT),
                entry("BtsNavigationActionInfo.braking_requested", ActionInfo.BRAKING_REQUESTED),
                entry("BtsNavigationCorridorInfo.size", Size.CORRIDOR_INFO),
                entry("BtsNavigationCorridorInfo.domain", CorridorInfo.DOMAIN),
                entry("BtsNavigationCorridorInfo.source", CorridorInfo.SOURCE),
                entry("BtsNavigationCorridorInfo.first_path_point", CorridorInfo.FIRST_PATH_POINT),
                entry("BtsNavigationCorridorInfo.last_path_point", CorridorInfo.LAST_PATH_POINT),
                entry("BtsNavigationCorridorInfo.vertex_count", CorridorInfo.VERTEX_COUNT),
                entry("BtsNavigationCorridorInfo.triangle_count", CorridorInfo.TRIANGLE_COUNT),
                entry("BtsNavigationCorridorInfo.cell_count", CorridorInfo.CELL_COUNT),
                entry("BtsNavigationCorridorInfo.storage_bytes", CorridorInfo.STORAGE_BYTES),
                entry("BtsNavigationCorridorInfo.baked_agent_radius", CorridorInfo.BAKED_AGENT_RADIUS),
                entry("BtsNavigationCorridorInfo.baked_agent_height", CorridorInfo.BAKED_AGENT_HEIGHT),
                entry("BtsNavigationCorridorInfo.baked_vertical_resolution", CorridorInfo.BAKED_VERTICAL_RESOLUTION),
                entry("BtsNavigationCorridorInfo.geometry", CorridorInfo.GEOMETRY),
                entry("BtsNavigationCorridorInfo.revision", CorridorInfo.REVISION),
                entry("BtsNavigationCorridorInfo.reference_frame", CorridorInfo.REFERENCE_FRAME),
                entry("BtsNavigationCorridorInfo.frame_revision", CorridorInfo.FRAME_REVISION),
                entry("BtsNavigationCorridorCell.size", Size.CORRIDOR_CELL),
                entry("BtsNavigationCorridorCell.reference", CorridorCell.REFERENCE),
                entry("BtsNavigationCorridorCell.first_vertex", CorridorCell.FIRST_VERTEX),
                entry("BtsNavigationCorridorCell.boundary_vertex_count", CorridorCell.BOUNDARY_VERTEX_COUNT),
                entry("BtsNavigationCorridorCell.vertex_count", CorridorCell.VERTEX_COUNT),
                entry("BtsNavigationCorridorCell.first_triangle", CorridorCell.FIRST_TRIANGLE),
                entry("BtsNavigationCorridorCell.triangle_count", CorridorCell.TRIANGLE_COUNT),
                entry("BtsNavigationCorridorCell.transition", CorridorCell.TRANSITION),
                entry("BtsNavigationCorridorTriangle.size", Size.CORRIDOR_TRIANGLE),
                entry("BtsNavigationCorridorTriangle.vertices", CorridorTriangle.VERTICES),
                entry("BtsNavigationEngineHandle.index", EngineHandle.INDEX),
                entry("BtsNavigationEngineHandle.generation", EngineHandle.GENERATION),
                entry(
                        "BtsNavigationEngineCreateInfo.maximum_diagnostic_records",
                        EngineCreateInfo.MAXIMUM_DIAGNOSTIC_RECORDS),
                entry("BtsNavigationEngineCreateInfo.worker_count", EngineCreateInfo.WORKER_COUNT),
                entry("BtsNavigationEngineCreateInfo.maximum_queued_jobs", EngineCreateInfo.MAXIMUM_QUEUED_JOBS),
                entry("BtsNavigationEngineCreateInfo.maximum_cached_paths", EngineCreateInfo.MAXIMUM_CACHED_PATHS),
                entry(
                        "BtsNavigationEngineCreateInfo.maximum_cached_path_bytes",
                        EngineCreateInfo.MAXIMUM_CACHED_PATH_BYTES),
                entry("BtsNavigationEngineCreateInfo.maximum_retained_bytes", EngineCreateInfo.MAXIMUM_RETAINED_BYTES),
                entry("BtsNavigationEngineCreateInfo.local_rebuild_priority", EngineCreateInfo.LOCAL_REBUILD_PRIORITY),
                entry(
                        "BtsNavigationEngineCreateInfo.near_agent_priority_boost",
                        EngineCreateInfo.NEAR_AGENT_PRIORITY_BOOST),
                entry("BtsNavigationEngineCreateInfo.near_agent_distance", EngineCreateInfo.NEAR_AGENT_DISTANCE),
                entry(
                        "BtsNavigationEngineCreateInfo.stationary_obstacle_speed",
                        EngineCreateInfo.STATIONARY_OBSTACLE_SPEED),
                entry(
                        "BtsNavigationEngineCreateInfo.stationary_obstacle_seconds",
                        EngineCreateInfo.STATIONARY_OBSTACLE_SECONDS),
                entry(
                        "BtsNavigationEngineCreateInfo.temporary_obstacle_padding",
                        EngineCreateInfo.TEMPORARY_OBSTACLE_PADDING),
                entry(
                        "BtsSurfaceNavigationSettings.maximum_projection_distance",
                        SurfaceSettings.MAXIMUM_PROJECTION_DISTANCE),
                entry("BtsSurfaceNavigationSettings.maximum_triangles", SurfaceSettings.MAXIMUM_TRIANGLES),
                entry("BtsSurfaceNavigationSettings.maximum_edges", SurfaceSettings.MAXIMUM_EDGES),
                entry("BtsNavigationEngineRegionInfo.handle", EngineRegionInfo.HANDLE),
                entry("BtsNavigationEngineRegionInfo.domain", EngineRegionInfo.DOMAIN),
                entry("BtsNavigationEngineRegionInfo.bounds", EngineRegionInfo.BOUNDS),
                entry("BtsNavigationConnection.from_region", NavigationConnection.FROM_REGION),
                entry("BtsNavigationConnection.to_region", NavigationConnection.TO_REGION),
                entry("BtsNavigationConnection.entry", NavigationConnection.ENTRY),
                entry("BtsNavigationConnection.exit", NavigationConnection.EXIT),
                entry("BtsNavigationConnection.action", NavigationConnection.ACTION),
                entry("BtsNavigationConnection.user_data", NavigationConnection.USER_DATA),
                entry("BtsNavigationConnection.traversal_cost", NavigationConnection.TRAVERSAL_COST),
                entry("BtsNavigationConnection.bidirectional", NavigationConnection.BIDIRECTIONAL),
                entry("BtsNavigationConnection.enabled", NavigationConnection.ENABLED),
                entry("BtsNavigationConnection.motion", NavigationConnection.MOTION),
                entry("BtsNavigationConnection.entry_direction", NavigationConnection.ENTRY_DIRECTION),
                entry("BtsNavigationConnection.exit_direction", NavigationConnection.EXIT_DIRECTION),
                entry(
                        "BtsNavigationConnection.direction_tolerance_radians",
                        NavigationConnection.DIRECTION_TOLERANCE_RADIANS),
                entry("BtsNavigationConnection.minimum_speed", NavigationConnection.MINIMUM_SPEED),
                entry("BtsNavigationConnection.maximum_speed", NavigationConnection.MAXIMUM_SPEED),
                entry("BtsNavigationConnection.duration", NavigationConnection.DURATION),
                entry("BtsNavigationConnection.gravity", NavigationConnection.GRAVITY),
                entry("BtsNavigationConnection.guide_points", NavigationConnection.GUIDE_POINTS),
                entry("BtsNavigationConnection.guide_point_count", NavigationConnection.GUIDE_POINT_COUNT),
                entry("BtsNavigationEngineStartInfo.request_id", EngineStartInfo.REQUEST_ID),
                entry("BtsNavigationEngineStartInfo.path_status", EngineStartInfo.PATH_STATUS),
                entry("BtsNavigationEngineFrame.agent", EngineFrame.AGENT),
                entry("BtsNavigationEngineFrame.request_id", EngineFrame.REQUEST_ID),
                entry("BtsNavigationEngineFrame.state", EngineFrame.STATE),
                entry("BtsNavigationEngineFrame.path_status", EngineFrame.PATH_STATUS),
                entry("BtsNavigationEngineFrame.movement", EngineFrame.MOVEMENT),
                entry("BtsNavigationEngineFrame.destination", EngineFrame.DESTINATION),
                entry("BtsNavigationEngineFrame.segment_index", EngineFrame.SEGMENT_INDEX),
                entry("BtsNavigationEngineFrame.segment_count", EngineFrame.SEGMENT_COUNT),
                entry("BtsNavigationEngineFrame.has_transition", EngineFrame.HAS_TRANSITION),
                entry("BtsNativeVersionInfo.api_major", VersionInfo.API_MAJOR),
                entry("BtsNativeVersionInfo.api_minor", VersionInfo.API_MINOR),
                entry("BtsNativeVersionInfo.api_patch", VersionInfo.API_PATCH),
                entry("BtsNativeVersionInfo.capabilities", VersionInfo.CAPABILITIES),
                entry("BtsNativeVersionInfo.product_major", VersionInfo.PRODUCT_MAJOR),
                entry("BtsNativeVersionInfo.product_minor", VersionInfo.PRODUCT_MINOR),
                entry("BtsNativeVersionInfo.product_patch", VersionInfo.PRODUCT_PATCH),
                entry("BtsErrorInfo.status", ErrorInfo.STATUS),
                entry("BtsErrorInfo.message", ErrorInfo.MESSAGE),
                entry("BtsNavigationVolumeCreateInfo.bounds", VolumeConfig.BOUNDS),
                entry("BtsNavigationVolumeCreateInfo.voxel_size", VolumeConfig.VOXEL_SIZE),
                entry("BtsNavigationVolumeCreateInfo.maximum_voxels", VolumeConfig.MAXIMUM_VOXELS),
                entry(
                        "BtsNavigationVolumeCreateInfo.maximum_distance_field_voxels",
                        VolumeConfig.MAXIMUM_DISTANCE_FIELD_VOXELS),
                entry(
                        "BtsNavigationVolumeCreateInfo.maximum_propagated_distance",
                        VolumeConfig.MAXIMUM_PROPAGATED_DISTANCE),
                entry("BtsNavigationAgentProfile.domains", AgentProfile.DOMAINS),
                entry("BtsNavigationAgentProfile.domain_count", AgentProfile.DOMAIN_COUNT),
                entry("BtsNavigationAgentProfile.actions", AgentProfile.ACTIONS),
                entry("BtsNavigationAgentProfile.action_count", AgentProfile.ACTION_COUNT),
                entry("BtsNavigationAgentProfile.radius", AgentProfile.RADIUS),
                entry("BtsNavigationAgentProfile.height", AgentProfile.HEIGHT),
                entry("BtsNavigationAgentProfile.maximum_speed", AgentProfile.MAXIMUM_SPEED),
                entry("BtsNavigationAgentProfile.maximum_acceleration", AgentProfile.MAXIMUM_ACCELERATION),
                entry("BtsNavigationAgentProfile.maximum_deceleration", AgentProfile.MAXIMUM_DECELERATION),
                entry("BtsNavigationAgentProfile.maximum_jerk", AgentProfile.MAXIMUM_JERK),
                entry("BtsNavigationAgentProfile.maximum_turn_rate_radians", AgentProfile.MAXIMUM_TURN_RATE),
                entry("BtsNavigationAgentProfile.move_only_in_facing_direction", AgentProfile.MOVE_ONLY_FORWARD),
                entry("BtsNavigationPathQuery.start", PathQuery.START),
                entry("BtsNavigationPathQuery.goal", PathQuery.GOAL),
                entry("BtsNavigationPathQuery.agent_radius", PathQuery.AGENT_RADIUS),
                entry("BtsNavigationPathQuery.algorithm", PathQuery.ALGORITHM),
                entry("BtsNavigationPathQuery.maximum_expanded_nodes", PathQuery.MAXIMUM_EXPANDED_NODES),
                entry("BtsNavigationPathQuery.preferred_clearance", PathQuery.PREFERRED_CLEARANCE),
                entry("BtsNavigationPathQuery.clearance_weight", PathQuery.CLEARANCE_WEIGHT),
                entry("BtsNavigationPathQuery.maximum_inter_volume_gap", PathQuery.MAXIMUM_INTER_VOLUME_GAP),
                entry("BtsNavigationPathQuery.allow_partial", PathQuery.ALLOW_PARTIAL),
                entry("BtsNavigationPathQuery.smoothing_subdivisions", PathQuery.SMOOTHING_SUBDIVISIONS),
                entry("BtsNavigationPathQuery.initial_direction", PathQuery.INITIAL_DIRECTION),
                entry("BtsNavigationPathQuery.minimum_turning_radius", PathQuery.MINIMUM_TURNING_RADIUS),
                entry("BtsNavigationPathQuery.maximum_turn_radians_per_step", PathQuery.MAXIMUM_TURN_PER_STEP),
                entry("BtsNavigationPathQuery.maximum_pitch_radians", PathQuery.MAXIMUM_PITCH),
                entry("BtsNavigationPathQuery.allow_reverse", PathQuery.ALLOW_REVERSE),
                entry("BtsNavigationPathPointInfo.point", PathPointInfo.POINT),
                entry("BtsPathPoint.position", PathPoint.POSITION),
                entry("BtsPathPoint.direction", PathPoint.DIRECTION),
                entry("BtsPathPoint.facing_direction", PathPoint.FACING_DIRECTION),
                entry("BtsPathPoint.clearance", PathPoint.CLEARANCE),
                entry("BtsPathPoint.recommended_speed", PathPoint.RECOMMENDED_SPEED),
                entry("BtsNavigationPathInfo.point_count", PathInfo.POINT_COUNT),
                entry("BtsNavigationPathInfo.cost", PathInfo.COST),
                entry("BtsNavigationPathInfo.length", PathInfo.LENGTH),
                entry("BtsNavigationPathInfo.minimum_clearance", PathInfo.MINIMUM_CLEARANCE),
                entry("BtsNavigationPathInfo.expanded_nodes", PathInfo.EXPANDED_NODES),
                entry("BtsNavigationPathInfo.line_of_sight_checks", PathInfo.LINE_OF_SIGHT_CHECKS),
                entry("BtsNavigationSnapshotInfo.generation", SnapshotInfo.GENERATION),
                entry("BtsNavigationSnapshotInfo.volume_count", SnapshotInfo.VOLUME_COUNT),
                entry("BtsNavigationSchedulerCreateInfo.worker_count", SchedulerConfig.WORKER_COUNT),
                entry(
                        "BtsNavigationSchedulerCreateInfo.maximum_queued_queries",
                        SchedulerConfig.MAXIMUM_QUEUED_QUERIES),
                entry("BtsNavigationSchedulerStats.queued", SchedulerStats.QUEUED),
                entry("BtsNavigationSchedulerStats.running", SchedulerStats.RUNNING),
                entry("BtsNavigationSchedulerStats.submitted", SchedulerStats.SUBMITTED),
                entry("BtsNavigationSchedulerStats.completed", SchedulerStats.COMPLETED),
                entry("BtsNavigationSchedulerStats.cancelled", SchedulerStats.CANCELLED),
                entry("BtsNavigationSchedulerStats.timed_out", SchedulerStats.TIMED_OUT),
                entry("BtsNavigationSchedulerStats.rejected", SchedulerStats.REJECTED),
                entry("BtsNavigationSchedulerStats.queue_high_watermark", SchedulerStats.QUEUE_HIGH_WATERMARK),
                entry(
                        "BtsNavigationSchedulerStats.total_queue_wait_nanoseconds",
                        SchedulerStats.TOTAL_QUEUE_WAIT_NANOSECONDS),
                entry(
                        "BtsNavigationSchedulerStats.total_execution_nanoseconds",
                        SchedulerStats.TOTAL_EXECUTION_NANOSECONDS),
                entry("BtsNavigationAsyncQuery.path", AsyncQuery.PATH),
                entry("BtsNavigationAsyncQuery.priority", AsyncQuery.PRIORITY),
                entry("BtsNavigationAsyncQuery.maximum_queue_wait_milliseconds", AsyncQuery.MAXIMUM_QUEUE_WAIT),
                entry("BtsNavigationAsyncQuery.maximum_runtime_milliseconds", AsyncQuery.MAXIMUM_RUNTIME),
                entry("BtsNavigationTrajectorySettings.agent_radius", TrajectoryConfig.AGENT_RADIUS),
                entry("BtsNavigationTrajectorySettings.tangent_scale", TrajectoryConfig.TANGENT_SCALE),
                entry("BtsNavigationTrajectorySettings.maximum_chord_length", TrajectoryConfig.MAXIMUM_CHORD_LENGTH),
                entry(
                        "BtsNavigationTrajectorySettings.maximum_curve_deviation",
                        TrajectoryConfig.MAXIMUM_CURVE_DEVIATION),
                entry("BtsNavigationTrajectorySettings.maximum_samples", TrajectoryConfig.MAXIMUM_SAMPLES),
                entry(
                        "BtsNavigationTrajectorySettings.maximum_repair_iterations",
                        TrajectoryConfig.MAXIMUM_REPAIR_ITERATIONS),
                entry("BtsNavigationTrajectoryInfo.length", TrajectoryInfo.LENGTH),
                entry("BtsNavigationTrajectoryInfo.segment_count", TrajectoryInfo.SEGMENT_COUNT),
                entry("BtsNavigationTrajectoryInfo.sample_count", TrajectoryInfo.SAMPLE_COUNT),
                entry("BtsNavigationTrajectoryInfo.volume_revision", TrajectoryInfo.VOLUME_REVISION),
                entry("BtsNavigationTrajectorySample.position", TrajectorySample.POSITION),
                entry("BtsNavigationTrajectorySample.tangent", TrajectorySample.TANGENT),
                entry("BtsNavigationTrajectorySample.facing", TrajectorySample.FACING),
                entry("BtsNavigationTrajectorySample.distance", TrajectorySample.DISTANCE),
                entry("BtsNavigationTrajectorySample.normalized_distance", TrajectorySample.NORMALIZED_DISTANCE),
                entry("BtsNavigationTrajectorySample.curvature", TrajectorySample.CURVATURE),
                entry("BtsNavigationTrajectorySample.segment", TrajectorySample.SEGMENT),
                entry("BtsMovementControllerSettings.waypoint_tolerance", ControllerConfig.WAYPOINT_TOLERANCE),
                entry("BtsMovementControllerSettings.look_ahead_distance", ControllerConfig.LOOK_AHEAD_DISTANCE),
                entry("BtsMovementControllerSettings.slowdown_distance", ControllerConfig.SLOWDOWN_DISTANCE),
                entry(
                        "BtsMovementControllerSettings.minimum_progress_distance",
                        ControllerConfig.MINIMUM_PROGRESS_DISTANCE),
                entry("BtsMovementControllerSettings.stall_timeout_seconds", ControllerConfig.STALL_TIMEOUT_SECONDS),
                entry(
                        "BtsMovementControllerSettings.maximum_progress_sample_seconds",
                        ControllerConfig.MAXIMUM_PROGRESS_SAMPLE_SECONDS),
                entry("BtsMovementProgress.path_point_index", MovementProgress.PATH_POINT_INDEX),
                entry("BtsMovementProgress.seconds_without_progress", MovementProgress.SECONDS_WITHOUT_PROGRESS),
                entry(
                        "BtsMovementProgress.reference_remaining_distance",
                        MovementProgress.REFERENCE_REMAINING_DISTANCE),
                entry("BtsMovementProgress.status", MovementProgress.STATUS),
                entry("BtsMovementState.position", MovementState.POSITION),
                entry("BtsMovementState.velocity", MovementState.VELOCITY),
                entry("BtsMovementState.acceleration", MovementState.ACCELERATION),
                entry("BtsMovementState.forward", MovementState.FORWARD),
                entry("BtsMovementState.up", MovementState.UP),
                entry("BtsMovementState.support", MovementState.SUPPORT),
                entry("BtsMovementCommand.desired_direction", MovementCommand.DESIRED_DIRECTION),
                entry("BtsMovementCommand.desired_velocity", MovementCommand.DESIRED_VELOCITY),
                entry("BtsMovementCommand.desired_acceleration", MovementCommand.DESIRED_ACCELERATION),
                entry("BtsMovementCommand.desired_jerk", MovementCommand.DESIRED_JERK),
                entry("BtsMovementCommand.desired_forward", MovementCommand.DESIRED_FORWARD),
                entry("BtsMovementCommand.desired_up", MovementCommand.DESIRED_UP),
                entry("BtsMovementCommand.target", MovementCommand.TARGET),
                entry("BtsMovementCommand.desired_speed", MovementCommand.DESIRED_SPEED),
                entry("BtsMovementCommand.remaining_distance", MovementCommand.REMAINING_DISTANCE),
                entry("BtsMovementCommand.path_point_index", MovementCommand.PATH_POINT_INDEX),
                entry("BtsMovementCommand.reached_path_end", MovementCommand.REACHED_PATH_END),
                entry("BtsMovementCommand.valid", MovementCommand.VALID),
                entry("BtsGroundNavigationSettings.cell_size", GroundSettings.CELL_SIZE),
                entry(
                        "BtsGroundNavigationSettings.maximum_straight_path_points",
                        GroundSettings.MAXIMUM_STRAIGHT_PATH_POINTS),
                entry("BtsGroundNavigationSettings.maximum_jump_rise", GroundSettings.MAXIMUM_JUMP_RISE),
                entry("BtsGroundNavigationSettings.maximum_generated_links", GroundSettings.MAXIMUM_GENERATED_LINKS),
                entry("BtsGroundNavigationSettings.maximum_fall_distance", GroundSettings.MAXIMUM_FALL_DISTANCE),
                entry("BtsGroundNavigationInfo.bounds", GroundInfo.BOUNDS),
                entry("BtsGroundNavigationInfo.width", GroundInfo.WIDTH),
                entry("BtsGroundNavigationInfo.polygon_count", GroundInfo.POLYGON_COUNT),
                entry("BtsGroundNavigationInfo.generated_link_count", GroundInfo.GENERATED_LINK_COUNT),
                entry("BtsGroundDebugSnapshotInfo.query_state", GroundDebugInfo.QUERY_STATE),
                entry("BtsGroundDebugSnapshotInfo.extraction_failure", GroundDebugInfo.EXTRACTION_FAILURE),
                entry("BtsGroundDebugSnapshotInfo.query_start", GroundDebugInfo.QUERY_START),
                entry("BtsGroundDebugSnapshotInfo.tile_count", GroundDebugInfo.TILE_COUNT),
                entry("BtsGroundDebugSnapshotInfo.corridor_polygon_count", GroundDebugInfo.CORRIDOR_POLYGON_COUNT),
                entry("BtsGroundDebugTile.bounds", GroundDebugTile.BOUNDS),
                entry("BtsGroundDebugTile.first_polygon", GroundDebugTile.FIRST_POLYGON),
                entry("BtsGroundDebugPolygon.vertices", GroundDebugPolygon.VERTICES),
                entry("BtsGroundDebugPolygon.reference", GroundDebugPolygon.REFERENCE),
                entry("BtsGroundDebugPolygon.flags", GroundDebugPolygon.FLAGS),
                entry("BtsGroundDebugLink.start", GroundDebugLink.START),
                entry("BtsGroundDebugLink.radius", GroundDebugLink.RADIUS),
                entry("BtsGroundDebugLink.flags", GroundDebugLink.FLAGS));
    }

    private static Map.Entry<String, Long> entry(String name, long value) {
        return Map.entry(name, value);
    }
}
