package fr.vriege.rgn.internal.framework.abi;

import java.util.Map;

/** Canonical 64-bit memory contract for native ABI 1.141. */
public final class NativeAbi {
    public static final class StationaryCohortMember {
        public static final int SIZE = 216;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long IDENTITY = 8;
        public static final long INTENTION_REVISION = 16;
        public static final long CONFIGURATION = 24;
        public static final long TERRAIN = 32;
        public static final long EXPECTED_SOURCE = 40;
        public static final long INITIAL = 64;
        public static final long CENTER_OFFSET = 136;
        public static final long TARGET = 148;
        public static final long BODY_RADIUS = 160;
        public static final long CLEARANCE_RADIUS = 164;
        public static final long ARRIVAL_PRECISION = 168;
        public static final long VISIBILITY_POLICY = 172;
        public static final long MAXIMUM_PAIR_CHECKS = 176;
        public static final long ROUTING = 184;
        public static final long MODES = 192;
        public static final long MODE_COUNT = 200;
        public static final long CONTROL = 208;

        private StationaryCohortMember() {}
    }

    public static final class StationaryCohortGrant {
        public static final int SIZE = 48;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MAXIMUM_BODIES = 8;
        public static final long MAXIMUM_ORDERS = 16;
        public static final long MAXIMUM_CERTIFICATE_CHECKS = 24;
        public static final long TRACKING_MARGIN = 32;
        public static final long RESERVED = 36;
        public static final long FORECAST = 40;

        private StationaryCohortGrant() {}
    }

    public static final class StationaryCohortInfo {
        public static final int SIZE = 224;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long EXHAUSTED_ORDER_SPACE = 12;
        public static final long MEMBERS = 16;
        public static final long ORDERS = 24;
        public static final long CANDIDATES = 32;
        public static final long CERTIFICATES = 40;
        public static final long PHYSICAL_STEPS = 48;
        public static final long CERTIFICATE_CHECKS = 56;
        public static final long OBSERVED_ADMITTED_BYTES = 64;
        public static final long BEGIN_SECONDS = 72;
        public static final long END_SECONDS = 80;
        public static final long HAS_GRANT = 88;
        public static final long RESERVED = 92;
        public static final long MAXIMUM_BODIES = 96;
        public static final long MAXIMUM_ORDERS = 104;
        public static final long MAXIMUM_CERTIFICATE_CHECKS = 112;
        public static final long TRACKING_MARGIN = 120;
        public static final long RESERVED2 = 124;
        public static final long FORECAST = 128;
        public static final long HAS_INITIAL_CONFLICT = 192;
        public static final long FIRST_FIXED = 196;
        public static final long FIRST_INDEX = 200;
        public static final long SECOND_FIXED = 208;
        public static final long RESERVED3 = 212;
        public static final long SECOND_INDEX = 216;

        private StationaryCohortInfo() {}
    }

    public static final class StationaryCohortReceipt {
        public static final int SIZE = 152;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long IDENTITY = 8;
        public static final long INTENTION_REVISION = 16;
        public static final long INITIAL = 24;
        public static final long CENTER_OFFSET = 96;
        public static final long BODY_RADIUS = 108;
        public static final long SOURCE = 112;
        public static final long PAIR_CHECKS = 136;
        public static final long EXPANDED_NODES = 144;

        private StationaryCohortReceipt() {}
    }

    public static final class MovementContinuationMember {
        public static final int SIZE = 120;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long CONTROLLER = 8;
        public static final long IDENTITY = 16;
        public static final long INTENTION_REVISION = 24;
        public static final long RADIUS = 32;
        public static final long CENTER_OFFSET = 36;
        public static final long INITIAL = 48;

        private MovementContinuationMember() {}
    }

    public static final class MovementContinuationObservation {
        public static final int SIZE = 96;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long IDENTITY = 8;
        public static final long INTENTION_REVISION = 16;
        public static final long STATE = 24;

        private MovementContinuationObservation() {}
    }

    public static final class MovementContinuationStep {
        public static final int SIZE = 216;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long IDENTITY = 8;
        public static final long CONTROLLED = 16;
        public static final long WAITING = 20;
        public static final long MOVEMENT = 24;
        public static final long NEXT = 144;

        private MovementContinuationStep() {}
    }

    public static final class MovementContinuationInfo {
        public static final int SIZE = 88;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long ACTIVE = 12;
        public static final long IDENTITY = 16;
        public static final long MEMBERS = 24;
        public static final long CONTROLLED = 32;
        public static final long STEPS = 40;
        public static final long NEXT_SECONDS = 48;
        public static final long RESERVATION = 56;

        private MovementContinuationInfo() {}
    }

    public static final class MovementPreparationSettings {
        public static final int SIZE = 40;
        public static final long MODES = 8;
        public static final long MODE_COUNT = 16;
        public static final long SCHEDULE = 24;
        public static final long CONTROL = 32;

        private MovementPreparationSettings() {}
    }

    public static final class MovementPreparationInfo {
        public static final int SIZE = 144;
        public static final long STATUS = 8;
        public static final long SELECTED_MODE = 12;
        public static final long HAS_SELECTED_MODE = 16;
        public static final long REFUSAL = 20;
        public static final long HAS_REFUSAL = 24;
        public static final long RESERVED = 28;
        public static final long ATTEMPTS = 32;
        public static final long PHYSICAL_STEPS = 40;
        public static final long SEGMENT_QUERIES = 48;
        public static final long FORECAST_STEPS = 56;
        public static final long POINT_COUNT = 64;
        public static final long TERMINAL = 72;

        private MovementPreparationInfo() {}
    }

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
        public static final int SIZE = 80;
        public static final long STRUCT_SIZE = 0,
                STRUCT_VERSION = 4,
                MAXIMUM_NODES = 8,
                MAXIMUM_EXPANSIONS = 16,
                MAXIMUM_BYTES = 24,
                MEMORY_BUDGET = 32,
                EXECUTION = 40,
                SEARCH_ALGORITHM = 48,
                RESERVED = 52,
                MAXIMUM_OBJECTIVE_FACTOR = 56,
                BUDGET_MODE = 64,
                RESERVED_BUDGET = 68,
                MAXIMUM_SECONDS = 72;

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

    public static final class DrivenStepReceipt {
        public static final int SIZE = 48;
        public static final long PRESENT = 8;
        public static final long ORIGIN = 12;
        public static final long HAS_CONSTRAINT = 16;
        public static final long RESERVED = 20;
        public static final long CONSTRAINT = 24;

        private DrivenStepReceipt() {}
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
        public static final long CLASSIFY_SEGMENT = 48;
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
        public static final int NATIVE_API = 4664;
        public static final int GROUND_LOD_LEVEL_REQUEST = 40;
        public static final int GROUND_LOD_RESULT_INFO = 40;
        public static final int TRAJECTORY_CONSTRAINT = 56;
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
        public static final int CONTROLLER_CONFIG = 176;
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

        public static final int SIZE = 64;
        public static final long MAXIMUM_AGENTS = 8;
        public static final long MAXIMUM_FORECAST_STEPS = 16;
        public static final long MAXIMUM_PAIR_CHECKS = 24;
        public static final long MAXIMUM_BYTES = 32;
        public static final long RETRY_STEPS = 40;
        public static final long EXECUTION = 48;
        public static final long FORECAST_ALGORITHM = 56;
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

    public static final class ArrivalLayoutParticipant {
        public static final long SIZE = 68;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long START = 8;
        public static final long GOAL = 20;
        public static final long CENTER_OFFSET = 32;
        public static final long RADIUS = 44;
        public static final long UP = 48;
        public static final long ARRIVAL_TOLERANCE = 60;
        public static final long WAYPOINT_TOLERANCE = 64;

        private ArrivalLayoutParticipant() {}
    }

    public static final class StationaryGroundBody {
        public static final int SIZE = 60;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long POSITION = 8;
        public static final long VELOCITY = 20;
        public static final long ACCELERATION = 32;
        public static final long CENTER_OFFSET = 44;
        public static final long RADIUS = 56;

        private StationaryGroundBody() {}
    }

    public static final class StationaryGroundQuery {
        public static final int SIZE = 64;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long MOVER = 8;
        public static final long TARGET = 16;
        public static final long CLEARANCE_RADIUS = 28;
        public static final long SEED_DEVIATION = 32;
        public static final long MAXIMUM_BODIES = 40;
        public static final long MAXIMUM_PAIR_CHECKS = 48;
        public static final long VISIBILITY_POLICY = 56;

        private StationaryGroundQuery() {}
    }

    public static final class StationaryGroundWork {
        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long BROAD_VISITS = 8;
        public static final long PAIR_CHECKS = 16;
        public static final long TERRAIN_CHECKS = 24;

        private StationaryGroundWork() {}
    }

    public static final class StationaryGroundInfo {
        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long RESERVED = 12;
        public static final long WRITTEN = 16;
        public static final long EXPANDED_NODES = 24;

        private StationaryGroundInfo() {}
    }

    public static final class RestedArrivalParticipant {
        public static final int SIZE = 72;
        public static final long STRUCT_SIZE = 0,
                STRUCT_VERSION = 4,
                POSITION = 8,
                VELOCITY = 20,
                ACCELERATION = 32,
                REQUESTED_GOAL = 44,
                REQUESTED_TOLERANCE = 56,
                EXECUTION_TOLERANCE = 60,
                PENDING = 64,
                ALLOW_RETARGET = 68;

        private RestedArrivalParticipant() {}
    }

    public static final class RestedArrivalInfo {
        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0,
                STRUCT_VERSION = 4,
                STATUS = 8,
                RESERVED = 12,
                PROPOSED = 16,
                PEAK_BYTES = 24;

        private RestedArrivalInfo() {}
    }

    public static final class ArrivalPlacementInfo {
        public static final int SIZE = 24;
        public static final long STRUCT_SIZE = 0, STRUCT_VERSION = 4, STATUS = 8, RESERVED = 12, PEAK_BYTES = 16;

        private ArrivalPlacementInfo() {}
    }

    public static final class ArrivalLayoutResult {
        public static final long SIZE = 32;
        public static final long STRUCT_SIZE = 0;
        public static final long STRUCT_VERSION = 4;
        public static final long STATUS = 8;
        public static final long HAS_SUBSET = 12;
        public static final long POSITION = 16;
        public static final long TOLERANCE = 28;

        private ArrivalLayoutResult() {}
    }

    public static final class ReservationRouteCatalogSettings {
        public static final int SIZE = 32;
        public static final long STRUCT_SIZE = 0, STRUCT_VERSION = 4;
        public static final long ALGORITHM = 8, EXCLUSION_RADIUS = 12, MAXIMUM_ROUTES = 16, MAXIMUM_BYTES = 24;

        private ReservationRouteCatalogSettings() {}
    }

    public static final class ReservationCatalogBuffer {
        public static final int SIZE = 128;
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
                PEAK_RETAINED_PREPARATION_BYTES = 96,
                PREPARED_AGENTS = 104,
                SUPPLIED_POINTS = 112,
                POINT_LIMITED = 120;

        private ReservationCatalogBuffer() {}
    }

    public static final class Api {
        public static final long ENGINE_REPLACE_GROUND = 4632;
        public static final long DRIVEN_STEP_WITH_RECEIPT = 4640;
        public static final long DRIVEN_RESERVED_STEP_WITH_RECEIPT = 4648;
        public static final long ENGINE_DRIVEN_STEP_WITH_RECEIPT = 4656;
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
        public static final long ARRIVAL_LAYOUT_PROPOSE = 4440;
        public static final long ARRIVAL_PLACEMENT_PREPARE = 4448;
        public static final long RESTED_ARRIVALS_PROPOSE = 4456;
        public static final long STATIONARY_GROUND_PROPOSE = 4464;
        public static final long STATIONARY_GROUND_CAPACITY = 4472;
        public static final long CONSTRAINT_CLASSIFY_SEGMENT = 4480;
        public static final long MOVEMENT_PREPARE = 4488;
        public static final long MOVEMENT_PREPARATION_DESTROY = 4496;
        public static final long MOVEMENT_PREPARATION_INFO = 4504;
        public static final long MOVEMENT_PREPARATION_POINTS = 4512;
        public static final long MOVEMENT_PREPARATION_CONTROLLER = 4520;
        public static final long MOVEMENT_CONTINUATION_CAPTURE = 4528;
        public static final long MOVEMENT_CONTINUATION_DESTROY = 4536;
        public static final long MOVEMENT_CONTINUATION_INFO = 4544;
        public static final long MOVEMENT_CONTINUATION_STEP = 4552;
        public static final long MOVEMENT_CONTINUATION_REVOKE = 4560;
        public static final long STATIONARY_COHORT_PREPARE = 4568;
        public static final long STATIONARY_COHORT_DESTROY = 4576;
        public static final long STATIONARY_COHORT_INFO = 4584;
        public static final long STATIONARY_COHORT_MEMBER = 4592;
        public static final long STATIONARY_COHORT_ORDER = 4600;
        public static final long STATIONARY_COHORT_POINTS = 4608;
        public static final long STATIONARY_COHORT_CANDIDATE = 4616;
        public static final long STATIONARY_COHORT_SOURCE_STATUS = 4624;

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
        public static final long PREDICTION_MODE = 168;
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
                entry("RgnStationaryCohortMember.size", StationaryCohortMember.SIZE),
                entry("RgnStationaryCohortMember.struct_size", StationaryCohortMember.STRUCT_SIZE),
                entry("RgnStationaryCohortMember.struct_version", StationaryCohortMember.STRUCT_VERSION),
                entry("RgnStationaryCohortMember.identity", StationaryCohortMember.IDENTITY),
                entry("RgnStationaryCohortMember.intention_revision", StationaryCohortMember.INTENTION_REVISION),
                entry("RgnStationaryCohortMember.configuration", StationaryCohortMember.CONFIGURATION),
                entry("RgnStationaryCohortMember.terrain", StationaryCohortMember.TERRAIN),
                entry("RgnStationaryCohortMember.expected_source", StationaryCohortMember.EXPECTED_SOURCE),
                entry("RgnStationaryCohortMember.initial", StationaryCohortMember.INITIAL),
                entry("RgnStationaryCohortMember.center_offset", StationaryCohortMember.CENTER_OFFSET),
                entry("RgnStationaryCohortMember.target", StationaryCohortMember.TARGET),
                entry("RgnStationaryCohortMember.body_radius", StationaryCohortMember.BODY_RADIUS),
                entry("RgnStationaryCohortMember.clearance_radius", StationaryCohortMember.CLEARANCE_RADIUS),
                entry("RgnStationaryCohortMember.arrival_precision", StationaryCohortMember.ARRIVAL_PRECISION),
                entry("RgnStationaryCohortMember.visibility_policy", StationaryCohortMember.VISIBILITY_POLICY),
                entry("RgnStationaryCohortMember.maximum_pair_checks", StationaryCohortMember.MAXIMUM_PAIR_CHECKS),
                entry("RgnStationaryCohortMember.routing", StationaryCohortMember.ROUTING),
                entry("RgnStationaryCohortMember.modes", StationaryCohortMember.MODES),
                entry("RgnStationaryCohortMember.mode_count", StationaryCohortMember.MODE_COUNT),
                entry("RgnStationaryCohortMember.control", StationaryCohortMember.CONTROL),
                entry("RgnStationaryCohortGrant.size", StationaryCohortGrant.SIZE),
                entry("RgnStationaryCohortGrant.struct_size", StationaryCohortGrant.STRUCT_SIZE),
                entry("RgnStationaryCohortGrant.struct_version", StationaryCohortGrant.STRUCT_VERSION),
                entry("RgnStationaryCohortGrant.maximum_bodies", StationaryCohortGrant.MAXIMUM_BODIES),
                entry("RgnStationaryCohortGrant.maximum_orders", StationaryCohortGrant.MAXIMUM_ORDERS),
                entry(
                        "RgnStationaryCohortGrant.maximum_certificate_checks",
                        StationaryCohortGrant.MAXIMUM_CERTIFICATE_CHECKS),
                entry("RgnStationaryCohortGrant.tracking_margin", StationaryCohortGrant.TRACKING_MARGIN),
                entry("RgnStationaryCohortGrant.reserved", StationaryCohortGrant.RESERVED),
                entry("RgnStationaryCohortGrant.forecast", StationaryCohortGrant.FORECAST),
                entry("RgnStationaryCohortInfo.size", StationaryCohortInfo.SIZE),
                entry("RgnStationaryCohortInfo.struct_size", StationaryCohortInfo.STRUCT_SIZE),
                entry("RgnStationaryCohortInfo.struct_version", StationaryCohortInfo.STRUCT_VERSION),
                entry("RgnStationaryCohortInfo.status", StationaryCohortInfo.STATUS),
                entry("RgnStationaryCohortInfo.exhausted_order_space", StationaryCohortInfo.EXHAUSTED_ORDER_SPACE),
                entry("RgnStationaryCohortInfo.members", StationaryCohortInfo.MEMBERS),
                entry("RgnStationaryCohortInfo.orders", StationaryCohortInfo.ORDERS),
                entry("RgnStationaryCohortInfo.candidates", StationaryCohortInfo.CANDIDATES),
                entry("RgnStationaryCohortInfo.certificates", StationaryCohortInfo.CERTIFICATES),
                entry("RgnStationaryCohortInfo.physical_steps", StationaryCohortInfo.PHYSICAL_STEPS),
                entry("RgnStationaryCohortInfo.certificate_checks", StationaryCohortInfo.CERTIFICATE_CHECKS),
                entry("RgnStationaryCohortInfo.observed_admitted_bytes", StationaryCohortInfo.OBSERVED_ADMITTED_BYTES),
                entry("RgnStationaryCohortInfo.begin_seconds", StationaryCohortInfo.BEGIN_SECONDS),
                entry("RgnStationaryCohortInfo.end_seconds", StationaryCohortInfo.END_SECONDS),
                entry("RgnStationaryCohortInfo.has_grant", StationaryCohortInfo.HAS_GRANT),
                entry("RgnStationaryCohortInfo.reserved", StationaryCohortInfo.RESERVED),
                entry("RgnStationaryCohortInfo.maximum_bodies", StationaryCohortInfo.MAXIMUM_BODIES),
                entry("RgnStationaryCohortInfo.maximum_orders", StationaryCohortInfo.MAXIMUM_ORDERS),
                entry(
                        "RgnStationaryCohortInfo.maximum_certificate_checks",
                        StationaryCohortInfo.MAXIMUM_CERTIFICATE_CHECKS),
                entry("RgnStationaryCohortInfo.tracking_margin", StationaryCohortInfo.TRACKING_MARGIN),
                entry("RgnStationaryCohortInfo.reserved2", StationaryCohortInfo.RESERVED2),
                entry("RgnStationaryCohortInfo.forecast", StationaryCohortInfo.FORECAST),
                entry("RgnStationaryCohortInfo.has_initial_conflict", StationaryCohortInfo.HAS_INITIAL_CONFLICT),
                entry("RgnStationaryCohortInfo.first_fixed", StationaryCohortInfo.FIRST_FIXED),
                entry("RgnStationaryCohortInfo.first_index", StationaryCohortInfo.FIRST_INDEX),
                entry("RgnStationaryCohortInfo.second_fixed", StationaryCohortInfo.SECOND_FIXED),
                entry("RgnStationaryCohortInfo.reserved3", StationaryCohortInfo.RESERVED3),
                entry("RgnStationaryCohortInfo.second_index", StationaryCohortInfo.SECOND_INDEX),
                entry("RgnStationaryCohortReceipt.size", StationaryCohortReceipt.SIZE),
                entry("RgnStationaryCohortReceipt.struct_size", StationaryCohortReceipt.STRUCT_SIZE),
                entry("RgnStationaryCohortReceipt.struct_version", StationaryCohortReceipt.STRUCT_VERSION),
                entry("RgnStationaryCohortReceipt.identity", StationaryCohortReceipt.IDENTITY),
                entry("RgnStationaryCohortReceipt.intention_revision", StationaryCohortReceipt.INTENTION_REVISION),
                entry("RgnStationaryCohortReceipt.initial", StationaryCohortReceipt.INITIAL),
                entry("RgnStationaryCohortReceipt.center_offset", StationaryCohortReceipt.CENTER_OFFSET),
                entry("RgnStationaryCohortReceipt.body_radius", StationaryCohortReceipt.BODY_RADIUS),
                entry("RgnStationaryCohortReceipt.source", StationaryCohortReceipt.SOURCE),
                entry("RgnStationaryCohortReceipt.pair_checks", StationaryCohortReceipt.PAIR_CHECKS),
                entry("RgnStationaryCohortReceipt.expanded_nodes", StationaryCohortReceipt.EXPANDED_NODES),
                entry("RgnNativeApi.stationary_cohort_prepare", Api.STATIONARY_COHORT_PREPARE),
                entry("RgnNativeApi.stationary_cohort_destroy", Api.STATIONARY_COHORT_DESTROY),
                entry("RgnNativeApi.stationary_cohort_info", Api.STATIONARY_COHORT_INFO),
                entry("RgnNativeApi.stationary_cohort_member", Api.STATIONARY_COHORT_MEMBER),
                entry("RgnNativeApi.stationary_cohort_order", Api.STATIONARY_COHORT_ORDER),
                entry("RgnNativeApi.stationary_cohort_points", Api.STATIONARY_COHORT_POINTS),
                entry("RgnNativeApi.stationary_cohort_candidate", Api.STATIONARY_COHORT_CANDIDATE),
                entry("RgnNativeApi.stationary_cohort_source_status", Api.STATIONARY_COHORT_SOURCE_STATUS),
                entry("RgnNativeApi.engine_replace_ground", Api.ENGINE_REPLACE_GROUND),
                entry("RgnNativeApi.driven_step_with_receipt", Api.DRIVEN_STEP_WITH_RECEIPT),
                entry("RgnNativeApi.driven_reserved_step_with_receipt", Api.DRIVEN_RESERVED_STEP_WITH_RECEIPT),
                entry("RgnNativeApi.engine_driven_step_with_receipt", Api.ENGINE_DRIVEN_STEP_WITH_RECEIPT),
                entry("RgnDrivenStepReceipt.size", DrivenStepReceipt.SIZE),
                entry("RgnDrivenStepReceipt.present", DrivenStepReceipt.PRESENT),
                entry("RgnDrivenStepReceipt.origin", DrivenStepReceipt.ORIGIN),
                entry("RgnDrivenStepReceipt.has_constraint", DrivenStepReceipt.HAS_CONSTRAINT),
                entry("RgnDrivenStepReceipt.reserved", DrivenStepReceipt.RESERVED),
                entry("RgnDrivenStepReceipt.constraint", DrivenStepReceipt.CONSTRAINT),
                entry("RgnNativeApi.mapf_copy_steps", Api.MAPF_COPY_STEPS),
                entry("RgnMapfRouteInfo.step_count", MapfRouteInfo.STEP_COUNT),
                entry("RgnMovingFormationSettings.size", MovingFormationSettings.SIZE),
                entry("RgnMovingFormationSettings.execution", MovingFormationSettings.EXECUTION),
                entry("RgnExecutionControl.size", ExecutionControl.SIZE),
                entry("RgnExecutionControl.memory_budget", ExecutionControl.MEMORY_BUDGET),
                entry("RgnExecutionControl.cancellation", ExecutionControl.CANCELLATION),
                entry("RgnExecutionControl.maximum_seconds", ExecutionControl.MAXIMUM_SECONDS),
                entry("RgnMovingFormationStepInfo.size", MovingFormationStepInfo.SIZE),
                entry("RgnMovingFormationStepInfo.status", MovingFormationStepInfo.STATUS),
                entry("RgnMovingFormationStepInfo.failure", MovingFormationStepInfo.FAILURE),
                entry("RgnMovingFormationStepInfo.next_point", MovingFormationStepInfo.NEXT_POINT),
                entry("RgnMovingFormationStepInfo.seconds", MovingFormationStepInfo.SECONDS),
                entry("RgnMovingFormationStepInfo.completed", MovingFormationStepInfo.COMPLETED),
                entry("RgnMovingFormationStepInfo.reserved", MovingFormationStepInfo.RESERVED),
                entry("RgnMovingFormationStepInfo.output_count", MovingFormationStepInfo.OUTPUT_COUNT),
                entry("RgnAvoidanceMotionIntent.size", AvoidanceMotionIntent.SIZE),
                entry("RgnAvoidanceMotionIntent.agent", AvoidanceMotionIntent.AGENT),
                entry("RgnAvoidanceMotionIntent.controller", AvoidanceMotionIntent.CONTROLLER),
                entry("RgnAvoidanceMotionIntent.revision", AvoidanceMotionIntent.REVISION),
                entry("RgnAvoidanceIntentSettings.size", AvoidanceIntentSettings.SIZE),
                entry("RgnAvoidanceIntentSettings.maximum_agents", AvoidanceIntentSettings.MAXIMUM_AGENTS),
                entry(
                        "RgnAvoidanceIntentSettings.maximum_forecast_steps",
                        AvoidanceIntentSettings.MAXIMUM_FORECAST_STEPS),
                entry("RgnAvoidanceIntentSettings.maximum_pair_checks", AvoidanceIntentSettings.MAXIMUM_PAIR_CHECKS),
                entry("RgnAvoidanceIntentSettings.maximum_bytes", AvoidanceIntentSettings.MAXIMUM_BYTES),
                entry("RgnAvoidanceIntentSettings.retry_steps", AvoidanceIntentSettings.RETRY_STEPS),
                entry("RgnAvoidanceIntentSettings.execution", AvoidanceIntentSettings.EXECUTION),
                entry("RgnAvoidanceIntentSettings.forecast_algorithm", AvoidanceIntentSettings.FORECAST_ALGORITHM),
                entry("RgnAvoidanceIntentInfo.size", AvoidanceIntentInfo.SIZE),
                entry("RgnAvoidanceIntentInfo.admission", AvoidanceIntentInfo.ADMISSION),
                entry("RgnAvoidanceIntentInfo.status", AvoidanceIntentInfo.STATUS),
                entry("RgnAvoidanceIntentInfo.forecast_status", AvoidanceIntentInfo.FORECAST_STATUS),
                entry("RgnAvoidanceIntentInfo.reactive_status", AvoidanceIntentInfo.REACTIVE_STATUS),
                entry("RgnAvoidanceIntentInfo.agent", AvoidanceIntentInfo.AGENT),
                entry("RgnAvoidanceIntentInfo.other_agent", AvoidanceIntentInfo.OTHER_AGENT),
                entry("RgnAvoidanceIntentInfo.reactive_agent", AvoidanceIntentInfo.REACTIVE_AGENT),
                entry("RgnAvoidanceIntentInfo.forecast_steps", AvoidanceIntentInfo.FORECAST_STEPS),
                entry("RgnAvoidanceIntentInfo.pair_checks", AvoidanceIntentInfo.PAIR_CHECKS),
                entry("RgnAvoidanceIntentInfo.retained_bytes", AvoidanceIntentInfo.RETAINED_BYTES),
                entry("RgnAvoidanceIntentInfo.conflict_seconds", AvoidanceIntentInfo.CONFLICT_SECONDS),
                entry("RgnAvoidanceIntentInfo.reactive_iterations", AvoidanceIntentInfo.REACTIVE_ITERATIONS),
                entry("RgnAvoidanceIntentInfo.reused_refusal", AvoidanceIntentInfo.REUSED_REFUSAL),
                entry("RgnAvoidanceIntentInfo.reserved", AvoidanceIntentInfo.RESERVED),
                entry("RgnNativeApi.avoidance_step_intents", Api.AVOIDANCE_STEP_INTENTS),
                entry("RgnNativeApi.avoidance_capture_intents", Api.AVOIDANCE_CAPTURE_INTENTS),
                entry("RgnNativeApi.prepared_avoidance_intents_execute", Api.PREPARED_AVOIDANCE_INTENTS_EXECUTE),
                entry("RgnNativeApi.prepared_avoidance_intents_info", Api.PREPARED_AVOIDANCE_INTENTS_INFO),
                entry("RgnNativeApi.prepared_avoidance_intents_destroy", Api.PREPARED_AVOIDANCE_INTENTS_DESTROY),
                entry("RgnNativeApi.avoidance_retain_prepared_intents", Api.AVOIDANCE_RETAIN_PREPARED_INTENTS),
                entry("RgnNativeApi.avoidance_admit_prepared_intents", Api.AVOIDANCE_ADMIT_PREPARED_INTENTS),
                entry("RgnNativeApi.avoidance_begin_intent_step", Api.AVOIDANCE_BEGIN_INTENT_STEP),
                entry("RgnNativeApi.avoidance_finish_intent_step", Api.AVOIDANCE_FINISH_INTENT_STEP),
                entry("RgnNativeApi.arrival_layout_propose", Api.ARRIVAL_LAYOUT_PROPOSE),
                entry("RgnNativeApi.rested_arrivals_propose", Api.RESTED_ARRIVALS_PROPOSE),
                entry("RgnNativeApi.stationary_ground_propose", Api.STATIONARY_GROUND_PROPOSE),
                entry("RgnNativeApi.stationary_ground_capacity", Api.STATIONARY_GROUND_CAPACITY),
                entry("RgnNativeApi.constraint_classify_segment", Api.CONSTRAINT_CLASSIFY_SEGMENT),
                entry("RgnMovementContinuationMember.size", MovementContinuationMember.SIZE),
                entry("RgnMovementContinuationMember.struct_size", MovementContinuationMember.STRUCT_SIZE),
                entry("RgnMovementContinuationMember.struct_version", MovementContinuationMember.STRUCT_VERSION),
                entry("RgnMovementContinuationMember.controller", MovementContinuationMember.CONTROLLER),
                entry("RgnMovementContinuationMember.identity", MovementContinuationMember.IDENTITY),
                entry(
                        "RgnMovementContinuationMember.intention_revision",
                        MovementContinuationMember.INTENTION_REVISION),
                entry("RgnMovementContinuationMember.radius", MovementContinuationMember.RADIUS),
                entry("RgnMovementContinuationMember.center_offset", MovementContinuationMember.CENTER_OFFSET),
                entry("RgnMovementContinuationMember.initial", MovementContinuationMember.INITIAL),
                entry("RgnMovementContinuationObservation.size", MovementContinuationObservation.SIZE),
                entry("RgnMovementContinuationObservation.struct_size", MovementContinuationObservation.STRUCT_SIZE),
                entry(
                        "RgnMovementContinuationObservation.struct_version",
                        MovementContinuationObservation.STRUCT_VERSION),
                entry("RgnMovementContinuationObservation.identity", MovementContinuationObservation.IDENTITY),
                entry(
                        "RgnMovementContinuationObservation.intention_revision",
                        MovementContinuationObservation.INTENTION_REVISION),
                entry("RgnMovementContinuationObservation.state", MovementContinuationObservation.STATE),
                entry("RgnMovementContinuationStep.size", MovementContinuationStep.SIZE),
                entry("RgnMovementContinuationStep.struct_size", MovementContinuationStep.STRUCT_SIZE),
                entry("RgnMovementContinuationStep.struct_version", MovementContinuationStep.STRUCT_VERSION),
                entry("RgnMovementContinuationStep.identity", MovementContinuationStep.IDENTITY),
                entry("RgnMovementContinuationStep.controlled", MovementContinuationStep.CONTROLLED),
                entry("RgnMovementContinuationStep.waiting", MovementContinuationStep.WAITING),
                entry("RgnMovementContinuationStep.movement", MovementContinuationStep.MOVEMENT),
                entry("RgnMovementContinuationStep.next", MovementContinuationStep.NEXT),
                entry("RgnMovementContinuationInfo.size", MovementContinuationInfo.SIZE),
                entry("RgnMovementContinuationInfo.struct_size", MovementContinuationInfo.STRUCT_SIZE),
                entry("RgnMovementContinuationInfo.struct_version", MovementContinuationInfo.STRUCT_VERSION),
                entry("RgnMovementContinuationInfo.status", MovementContinuationInfo.STATUS),
                entry("RgnMovementContinuationInfo.active", MovementContinuationInfo.ACTIVE),
                entry("RgnMovementContinuationInfo.identity", MovementContinuationInfo.IDENTITY),
                entry("RgnMovementContinuationInfo.members", MovementContinuationInfo.MEMBERS),
                entry("RgnMovementContinuationInfo.controlled", MovementContinuationInfo.CONTROLLED),
                entry("RgnMovementContinuationInfo.steps", MovementContinuationInfo.STEPS),
                entry("RgnMovementContinuationInfo.next_seconds", MovementContinuationInfo.NEXT_SECONDS),
                entry("RgnMovementContinuationInfo.reservation", MovementContinuationInfo.RESERVATION),
                entry("RgnMovementPreparationSettings.size", MovementPreparationSettings.SIZE),
                entry("RgnMovementPreparationSettings.modes", MovementPreparationSettings.MODES),
                entry("RgnMovementPreparationSettings.mode_count", MovementPreparationSettings.MODE_COUNT),
                entry("RgnMovementPreparationSettings.schedule", MovementPreparationSettings.SCHEDULE),
                entry("RgnMovementPreparationSettings.control", MovementPreparationSettings.CONTROL),
                entry("RgnMovementPreparationInfo.size", MovementPreparationInfo.SIZE),
                entry("RgnMovementPreparationInfo.status", MovementPreparationInfo.STATUS),
                entry("RgnMovementPreparationInfo.selected_mode", MovementPreparationInfo.SELECTED_MODE),
                entry("RgnMovementPreparationInfo.has_selected_mode", MovementPreparationInfo.HAS_SELECTED_MODE),
                entry("RgnMovementPreparationInfo.refusal", MovementPreparationInfo.REFUSAL),
                entry("RgnMovementPreparationInfo.has_refusal", MovementPreparationInfo.HAS_REFUSAL),
                entry("RgnMovementPreparationInfo.reserved", MovementPreparationInfo.RESERVED),
                entry("RgnMovementPreparationInfo.attempts", MovementPreparationInfo.ATTEMPTS),
                entry("RgnMovementPreparationInfo.physical_steps", MovementPreparationInfo.PHYSICAL_STEPS),
                entry("RgnMovementPreparationInfo.segment_queries", MovementPreparationInfo.SEGMENT_QUERIES),
                entry("RgnMovementPreparationInfo.forecast_steps", MovementPreparationInfo.FORECAST_STEPS),
                entry("RgnMovementPreparationInfo.point_count", MovementPreparationInfo.POINT_COUNT),
                entry("RgnMovementPreparationInfo.terminal", MovementPreparationInfo.TERMINAL),
                entry("RgnNativeApi.movement_prepare", Api.MOVEMENT_PREPARE),
                entry("RgnNativeApi.movement_preparation_destroy", Api.MOVEMENT_PREPARATION_DESTROY),
                entry("RgnNativeApi.movement_preparation_info", Api.MOVEMENT_PREPARATION_INFO),
                entry("RgnNativeApi.movement_preparation_points", Api.MOVEMENT_PREPARATION_POINTS),
                entry("RgnNativeApi.movement_continuation_capture", Api.MOVEMENT_CONTINUATION_CAPTURE),
                entry("RgnNativeApi.movement_continuation_destroy", Api.MOVEMENT_CONTINUATION_DESTROY),
                entry("RgnNativeApi.movement_continuation_info", Api.MOVEMENT_CONTINUATION_INFO),
                entry("RgnNativeApi.movement_continuation_step", Api.MOVEMENT_CONTINUATION_STEP),
                entry("RgnNativeApi.movement_continuation_revoke", Api.MOVEMENT_CONTINUATION_REVOKE),
                entry("RgnNativeApi.movement_preparation_controller", Api.MOVEMENT_PREPARATION_CONTROLLER),
                entry("RgnStationaryGroundBody.size", StationaryGroundBody.SIZE),
                entry("RgnStationaryGroundBody.struct_size", StationaryGroundBody.STRUCT_SIZE),
                entry("RgnStationaryGroundBody.struct_version", StationaryGroundBody.STRUCT_VERSION),
                entry("RgnStationaryGroundBody.position", StationaryGroundBody.POSITION),
                entry("RgnStationaryGroundBody.velocity", StationaryGroundBody.VELOCITY),
                entry("RgnStationaryGroundBody.acceleration", StationaryGroundBody.ACCELERATION),
                entry("RgnStationaryGroundBody.center_offset", StationaryGroundBody.CENTER_OFFSET),
                entry("RgnStationaryGroundBody.radius", StationaryGroundBody.RADIUS),
                entry("RgnStationaryGroundQuery.size", StationaryGroundQuery.SIZE),
                entry("RgnStationaryGroundQuery.struct_size", StationaryGroundQuery.STRUCT_SIZE),
                entry("RgnStationaryGroundQuery.struct_version", StationaryGroundQuery.STRUCT_VERSION),
                entry("RgnStationaryGroundQuery.mover", StationaryGroundQuery.MOVER),
                entry("RgnStationaryGroundQuery.target", StationaryGroundQuery.TARGET),
                entry("RgnStationaryGroundQuery.clearance_radius", StationaryGroundQuery.CLEARANCE_RADIUS),
                entry("RgnStationaryGroundQuery.seed_deviation", StationaryGroundQuery.SEED_DEVIATION),
                entry("RgnStationaryGroundQuery.maximum_bodies", StationaryGroundQuery.MAXIMUM_BODIES),
                entry("RgnStationaryGroundQuery.maximum_pair_checks", StationaryGroundQuery.MAXIMUM_PAIR_CHECKS),
                entry("RgnStationaryGroundQuery.visibility_policy", StationaryGroundQuery.VISIBILITY_POLICY),
                entry("RgnStationaryGroundWork.size", StationaryGroundWork.SIZE),
                entry("RgnStationaryGroundWork.struct_size", StationaryGroundWork.STRUCT_SIZE),
                entry("RgnStationaryGroundWork.struct_version", StationaryGroundWork.STRUCT_VERSION),
                entry("RgnStationaryGroundWork.broad_visits", StationaryGroundWork.BROAD_VISITS),
                entry("RgnStationaryGroundWork.pair_checks", StationaryGroundWork.PAIR_CHECKS),
                entry("RgnStationaryGroundWork.terrain_checks", StationaryGroundWork.TERRAIN_CHECKS),
                entry("RgnStationaryGroundInfo.size", StationaryGroundInfo.SIZE),
                entry("RgnStationaryGroundInfo.struct_size", StationaryGroundInfo.STRUCT_SIZE),
                entry("RgnStationaryGroundInfo.struct_version", StationaryGroundInfo.STRUCT_VERSION),
                entry("RgnStationaryGroundInfo.status", StationaryGroundInfo.STATUS),
                entry("RgnStationaryGroundInfo.reserved", StationaryGroundInfo.RESERVED),
                entry("RgnStationaryGroundInfo.written", StationaryGroundInfo.WRITTEN),
                entry("RgnStationaryGroundInfo.expanded_nodes", StationaryGroundInfo.EXPANDED_NODES),
                entry("RgnRestedArrivalParticipant.size", RestedArrivalParticipant.SIZE),
                entry("RgnRestedArrivalParticipant.struct_size", RestedArrivalParticipant.STRUCT_SIZE),
                entry("RgnRestedArrivalParticipant.struct_version", RestedArrivalParticipant.STRUCT_VERSION),
                entry("RgnRestedArrivalParticipant.position", RestedArrivalParticipant.POSITION),
                entry("RgnRestedArrivalParticipant.velocity", RestedArrivalParticipant.VELOCITY),
                entry("RgnRestedArrivalParticipant.acceleration", RestedArrivalParticipant.ACCELERATION),
                entry("RgnRestedArrivalParticipant.requested_goal", RestedArrivalParticipant.REQUESTED_GOAL),
                entry("RgnRestedArrivalParticipant.requested_tolerance", RestedArrivalParticipant.REQUESTED_TOLERANCE),
                entry("RgnRestedArrivalParticipant.execution_tolerance", RestedArrivalParticipant.EXECUTION_TOLERANCE),
                entry("RgnRestedArrivalParticipant.pending", RestedArrivalParticipant.PENDING),
                entry("RgnRestedArrivalParticipant.allow_retarget", RestedArrivalParticipant.ALLOW_RETARGET),
                entry("RgnRestedArrivalInfo.size", RestedArrivalInfo.SIZE),
                entry("RgnRestedArrivalInfo.struct_size", RestedArrivalInfo.STRUCT_SIZE),
                entry("RgnRestedArrivalInfo.struct_version", RestedArrivalInfo.STRUCT_VERSION),
                entry("RgnRestedArrivalInfo.status", RestedArrivalInfo.STATUS),
                entry("RgnRestedArrivalInfo.reserved", RestedArrivalInfo.RESERVED),
                entry("RgnRestedArrivalInfo.proposed", RestedArrivalInfo.PROPOSED),
                entry("RgnRestedArrivalInfo.peak_bytes", RestedArrivalInfo.PEAK_BYTES),
                entry("RgnNativeApi.arrival_placement_prepare", Api.ARRIVAL_PLACEMENT_PREPARE),
                entry("RgnArrivalPlacementInfo.size", ArrivalPlacementInfo.SIZE),
                entry("RgnArrivalPlacementInfo.struct_size", ArrivalPlacementInfo.STRUCT_SIZE),
                entry("RgnArrivalPlacementInfo.struct_version", ArrivalPlacementInfo.STRUCT_VERSION),
                entry("RgnArrivalPlacementInfo.status", ArrivalPlacementInfo.STATUS),
                entry("RgnArrivalPlacementInfo.reserved", ArrivalPlacementInfo.RESERVED),
                entry("RgnArrivalPlacementInfo.peak_bytes", ArrivalPlacementInfo.PEAK_BYTES),
                entry("RgnArrivalLayoutParticipant.size", ArrivalLayoutParticipant.SIZE),
                entry("RgnArrivalLayoutParticipant.struct_size", ArrivalLayoutParticipant.STRUCT_SIZE),
                entry("RgnArrivalLayoutParticipant.struct_version", ArrivalLayoutParticipant.STRUCT_VERSION),
                entry("RgnArrivalLayoutParticipant.start", ArrivalLayoutParticipant.START),
                entry("RgnArrivalLayoutParticipant.goal", ArrivalLayoutParticipant.GOAL),
                entry("RgnArrivalLayoutParticipant.center_offset", ArrivalLayoutParticipant.CENTER_OFFSET),
                entry("RgnArrivalLayoutParticipant.radius", ArrivalLayoutParticipant.RADIUS),
                entry("RgnArrivalLayoutParticipant.up", ArrivalLayoutParticipant.UP),
                entry("RgnArrivalLayoutParticipant.arrival_tolerance", ArrivalLayoutParticipant.ARRIVAL_TOLERANCE),
                entry("RgnArrivalLayoutParticipant.waypoint_tolerance", ArrivalLayoutParticipant.WAYPOINT_TOLERANCE),
                entry("RgnArrivalLayoutResult.size", ArrivalLayoutResult.SIZE),
                entry("RgnArrivalLayoutResult.struct_size", ArrivalLayoutResult.STRUCT_SIZE),
                entry("RgnArrivalLayoutResult.struct_version", ArrivalLayoutResult.STRUCT_VERSION),
                entry("RgnArrivalLayoutResult.status", ArrivalLayoutResult.STATUS),
                entry("RgnArrivalLayoutResult.has_subset", ArrivalLayoutResult.HAS_SUBSET),
                entry("RgnArrivalLayoutResult.position", ArrivalLayoutResult.POSITION),
                entry("RgnArrivalLayoutResult.tolerance", ArrivalLayoutResult.TOLERANCE),
                entry("RgnAvoidanceMotionSettings.size", AvoidanceMotionSettings.SIZE),
                entry("RgnAvoidanceMotionSettings.algorithm", AvoidanceMotionSettings.ALGORITHM),
                entry("RgnAvoidanceMotionSettings.reserved", AvoidanceMotionSettings.RESERVED),
                entry("RgnAvoidanceMotionSettings.maximum_iterations", AvoidanceMotionSettings.MAXIMUM_ITERATIONS),
                entry("RgnAvoidanceMotionSettings.terrain", AvoidanceMotionSettings.TERRAIN),
                entry("RgnAvoidanceMotionSettings.clearance_radius", AvoidanceMotionSettings.CLEARANCE_RADIUS),
                entry("RgnAvoidanceMotionSettings.center_offset", AvoidanceMotionSettings.CENTER_OFFSET),
                entry("RgnAvoidanceStepInfo.size", AvoidanceStepInfo.SIZE),
                entry("RgnAvoidanceStepInfo.status", AvoidanceStepInfo.STATUS),
                entry("RgnAvoidanceStepInfo.reserved", AvoidanceStepInfo.RESERVED),
                entry("RgnAvoidanceStepInfo.agent", AvoidanceStepInfo.AGENT),
                entry("RgnAvoidanceStepInfo.iterations", AvoidanceStepInfo.ITERATIONS),
                entry("RgnNativeApi.cancellation_create", Api.CANCELLATION_CREATE),
                entry("RgnNativeApi.cancellation_cancel", Api.CANCELLATION_CANCEL),
                entry("RgnNativeApi.cancellation_destroy", Api.CANCELLATION_DESTROY),
                entry("RgnNativeApi.moving_formation_step", Api.MOVING_FORMATION_STEP),
                entry("RgnNativeApi.trajectory_sample_span", Api.TRAJECTORY_SAMPLE_SPAN),
                entry("RgnNativeApi.engine_prepare_moving_formation", Api.ENGINE_PREPARE_MOVING_FORMATION),
                entry("RgnNativeApi.engine_update_moving_formation", Api.ENGINE_UPDATE_MOVING_FORMATION),
                entry("RgnNativeApi.avoidance_observe_motion", Api.AVOIDANCE_OBSERVE_MOTION),
                entry("RgnNativeApi.avoidance_update_motion", Api.AVOIDANCE_UPDATE_MOTION),
                entry("RgnNativeApi.avoidance_clear_motion", Api.AVOIDANCE_CLEAR_MOTION),
                entry("RgnNativeApi.avoidance_last_step", Api.AVOIDANCE_LAST_STEP),
                entry("RgnNativeApi.avoidance_motion_state", Api.AVOIDANCE_MOTION_STATE),
                entry("RgnNativeApi.traffic_compare_forecasts", Api.TRAFFIC_COMPARE_FORECASTS),
                entry("RgnMovingFormationSettings.mode", MovingFormationSettings.MODE),
                entry("RgnMovingFormationSettings.formation", MovingFormationSettings.FORMATION),
                entry("RgnMovingFormationSettings.schedule", MovingFormationSettings.SCHEDULE),
                entry(
                        "RgnMovingFormationSettings.maximum_probe_distance",
                        MovingFormationSettings.MAXIMUM_PROBE_DISTANCE),
                entry("RgnMovingFormationSettings.probe_resolution", MovingFormationSettings.PROBE_RESOLUTION),
                entry("RgnMovingFormationSettings.look_ahead_distance", MovingFormationSettings.LOOK_AHEAD_DISTANCE),
                entry("RgnMovingFormationSettings.maximum_frames", MovingFormationSettings.MAXIMUM_FRAMES),
                entry("RgnMovingFormationSettings.maximum_checks", MovingFormationSettings.MAXIMUM_CHECKS),
                entry("RgnMovingFormationSettings.execution_mode", MovingFormationSettings.EXECUTION_MODE),
                entry("RgnMovingFormationSettings.reserved3", MovingFormationSettings.RESERVED3),
                entry("RgnMovingFormationSettings.fitting", MovingFormationSettings.FITTING),
                entry("RgnMovingFormationSettings.smoothing", MovingFormationSettings.SMOOTHING),
                entry(
                        "RgnMovingFormationSettings.maximum_retiming_passes",
                        MovingFormationSettings.MAXIMUM_RETIMING_PASSES),
                entry("RgnMovingFormationSettings.retiming_scale", MovingFormationSettings.RETIMING_SCALE),
                entry("RgnMovingFormationSettings.reserved4", MovingFormationSettings.RESERVED4),
                entry("RgnMovingFormationSettings.reservation_offsets", MovingFormationSettings.RESERVATION_OFFSETS),
                entry("RgnMovingFormationAgent.size", MovingFormationAgent.SIZE),
                entry("RgnMovingFormationAgent.id", MovingFormationAgent.ID),
                entry("RgnMovingFormationAgent.profile", MovingFormationAgent.PROFILE),
                entry("RgnMovingFormationAgent.observed", MovingFormationAgent.OBSERVED),
                entry("RgnMovingFormationAgent.terrain", MovingFormationAgent.TERRAIN),
                entry("RgnMovingFormationAgent.clearance_radius", MovingFormationAgent.CLEARANCE_RADIUS),
                entry("RgnMovingFormationAgent.reservation_radius", MovingFormationAgent.RESERVATION_RADIUS),
                entry("RgnMovingFormationInfo.size", MovingFormationInfo.SIZE),
                entry("RgnMovingFormationInfo.status", MovingFormationInfo.STATUS),
                entry("RgnMovingFormationInfo.failure", MovingFormationInfo.FAILURE),
                entry("RgnMovingFormationInfo.checks", MovingFormationInfo.CHECKS),
                entry("RgnMovingFormationInfo.steps", MovingFormationInfo.STEPS),
                entry("RgnMovingFormationInfo.legs", MovingFormationInfo.LEGS),
                entry("RgnMovingFormationInfo.failed_agent", MovingFormationInfo.FAILED_AGENT),
                entry("RgnMovingFormationInfo.failed_frame", MovingFormationInfo.FAILED_FRAME),
                entry("RgnMovingFormationInfo.frame_count", MovingFormationInfo.FRAME_COUNT),
                entry("RgnMovingFormationInfo.track_count", MovingFormationInfo.TRACK_COUNT),
                entry("RgnMovingFormationInfo.admission", MovingFormationInfo.ADMISSION),
                entry("RgnMovingFormationInfo.restoration_attempted", MovingFormationInfo.RESTORATION_ATTEMPTED),
                entry("RgnMovingFormationInfo.restoration_status", MovingFormationInfo.RESTORATION_STATUS),
                entry("RgnMovingFormationInfo.restoration_failure", MovingFormationInfo.RESTORATION_FAILURE),
                entry("RgnMovingFormationInfo.reserved", MovingFormationInfo.RESERVED),
                entry("RgnMovingFormationFrame.size", MovingFormationFrame.SIZE),
                entry("RgnMovingFormationFrame.frame", MovingFormationFrame.FRAME),
                entry("RgnMovingFormationFrame.measured_width", MovingFormationFrame.MEASURED_WIDTH),
                entry("RgnMovingFormationFrame.selected_width", MovingFormationFrame.SELECTED_WIDTH),
                entry("RgnMovingFormationFrame.shape", MovingFormationFrame.SHAPE),
                entry("RgnMovingFormationFrame.narrowed", MovingFormationFrame.NARROWED),
                entry("RgnMovingFormationFrame.columns", MovingFormationFrame.COLUMNS),
                entry("RgnMovingFormationFrame.seconds", MovingFormationFrame.SECONDS),
                entry("RgnMovingFormationTrack.size", MovingFormationTrack.SIZE),
                entry("RgnMovingFormationTrack.agent", MovingFormationTrack.AGENT),
                entry("RgnMovingFormationTrack.point_count", MovingFormationTrack.POINT_COUNT),
                entry("RgnMovingFormationTrack.radius", MovingFormationTrack.RADIUS),
                entry("RgnNativeApi.moving_formation_build", Api.MOVING_FORMATION_BUILD),
                entry("RgnNativeApi.moving_formation_destroy", Api.MOVING_FORMATION_DESTROY),
                entry("RgnNativeApi.moving_formation_info", Api.MOVING_FORMATION_INFO),
                entry("RgnNativeApi.moving_formation_copy_frames", Api.MOVING_FORMATION_COPY_FRAMES),
                entry("RgnNativeApi.moving_formation_copy_tracks", Api.MOVING_FORMATION_COPY_TRACKS),
                entry("RgnNativeApi.moving_formation_copy_points", Api.MOVING_FORMATION_COPY_POINTS),
                entry("RgnFormationSettings.size", FormationSettings.SIZE),
                entry("RgnFormationSettings.struct_size", FormationSettings.STRUCT_SIZE),
                entry("RgnFormationSettings.struct_version", FormationSettings.STRUCT_VERSION),
                entry("RgnFormationSettings.maximum_agents", FormationSettings.MAXIMUM_AGENTS),
                entry("RgnFormationSettings.maximum_slots", FormationSettings.MAXIMUM_SLOTS),
                entry("RgnFormationSettings.maximum_evaluations", FormationSettings.MAXIMUM_EVALUATIONS),
                entry("RgnFormationSettings.shape", FormationSettings.SHAPE),
                entry("RgnFormationSettings.reserved", FormationSettings.RESERVED),
                entry("RgnFormationSettings.columns", FormationSettings.COLUMNS),
                entry("RgnFormationSettings.spacing", FormationSettings.SPACING),
                entry("RgnFormationSettings.corridor_width", FormationSettings.CORRIDOR_WIDTH),
                entry("RgnFormationSettings.clearance_margin", FormationSettings.CLEARANCE_MARGIN),
                entry("RgnFormationSettings.reserved2", FormationSettings.RESERVED2),
                entry("RgnFormationSettings.switch_penalty", FormationSettings.SWITCH_PENALTY),
                entry("RgnFormationSettings.maximum_assignments", FormationSettings.MAXIMUM_ASSIGNMENTS),
                entry("RgnFormationAgent.size", FormationAgent.SIZE),
                entry("RgnFormationAgent.id", FormationAgent.ID),
                entry("RgnFormationAgent.position", FormationAgent.POSITION),
                entry("RgnFormationAgent.radius", FormationAgent.RADIUS),
                entry("RgnFormationAgent.maximum_speed", FormationAgent.MAXIMUM_SPEED),
                entry("RgnFormationAgent.reserved", FormationAgent.RESERVED),
                entry("RgnFormationAgent.previous_slot", FormationAgent.PREVIOUS_SLOT),
                entry("RgnFormationSlot.size", FormationSlot.SIZE),
                entry("RgnFormationSlot.id", FormationSlot.ID),
                entry("RgnFormationSlot.position", FormationSlot.POSITION),
                entry("RgnFormationSlot.clearance", FormationSlot.CLEARANCE),
                entry("RgnFormationAssignment.size", FormationAssignment.SIZE),
                entry("RgnFormationAssignment.agent", FormationAssignment.AGENT),
                entry("RgnFormationAssignment.slot", FormationAssignment.SLOT),
                entry("RgnFormationAssignment.position", FormationAssignment.POSITION),
                entry("RgnFormationAssignment.reserved", FormationAssignment.RESERVED),
                entry("RgnFormationAssignment.cost", FormationAssignment.COST),
                entry("RgnFormationLayoutInfo.size", FormationLayoutInfo.SIZE),
                entry("RgnFormationInfo.size", FormationInfo.SIZE),
                entry("RgnFormationLayoutInfo.struct_size", FormationLayoutInfo.STRUCT_SIZE),
                entry("RgnFormationLayoutInfo.struct_version", FormationLayoutInfo.STRUCT_VERSION),
                entry("RgnFormationLayoutInfo.status", FormationLayoutInfo.STATUS),
                entry("RgnFormationLayoutInfo.shape", FormationLayoutInfo.SHAPE),
                entry("RgnFormationLayoutInfo.narrowed", FormationLayoutInfo.NARROWED),
                entry("RgnFormationLayoutInfo.reserved", FormationLayoutInfo.RESERVED),
                entry("RgnFormationLayoutInfo.columns", FormationLayoutInfo.COLUMNS),
                entry("RgnFormationLayoutInfo.evaluations", FormationLayoutInfo.EVALUATIONS),
                entry("RgnFormationLayoutInfo.slot_count", FormationLayoutInfo.SLOT_COUNT),
                entry("RgnNativeApi.formation_layout", Api.FORMATION_LAYOUT),
                entry("RgnNativeApi.movement_snapshot", Api.MOVEMENT_SNAPSHOT),
                entry("RgnNativeApi.movement_set_motion_plan", Api.MOVEMENT_SET_MOTION_PLAN),
                entry("RgnNativeApi.engine_reconsider_reservations", Api.ENGINE_RECONSIDER_RESERVATIONS),
                entry("RgnReservationRecoveryBuffer.size", ReservationRecoveryBuffer.SIZE),
                entry("RgnReservationRecoveryBuffer.struct_size", ReservationRecoveryBuffer.STRUCT_SIZE),
                entry("RgnReservationRecoveryBuffer.struct_version", ReservationRecoveryBuffer.STRUCT_VERSION),
                entry("RgnReservationRecoveryBuffer.schedules", ReservationRecoveryBuffer.SCHEDULES),
                entry("RgnReservationRecoveryBuffer.schedule_capacity", ReservationRecoveryBuffer.SCHEDULE_CAPACITY),
                entry("RgnReservationRecoveryBuffer.points", ReservationRecoveryBuffer.POINTS),
                entry("RgnReservationRecoveryBuffer.point_capacity", ReservationRecoveryBuffer.POINT_CAPACITY),
                entry("RgnReservationRecoveryBuffer.info", ReservationRecoveryBuffer.INFO),
                entry("RgnFormationInfo.struct_size", FormationInfo.STRUCT_SIZE),
                entry("RgnFormationInfo.struct_version", FormationInfo.STRUCT_VERSION),
                entry("RgnFormationInfo.status", FormationInfo.STATUS),
                entry("RgnFormationInfo.shape", FormationInfo.SHAPE),
                entry("RgnFormationInfo.narrowed", FormationInfo.NARROWED),
                entry("RgnFormationInfo.reserved", FormationInfo.RESERVED),
                entry("RgnFormationInfo.columns", FormationInfo.COLUMNS),
                entry("RgnFormationInfo.evaluations", FormationInfo.EVALUATIONS),
                entry("RgnFormationInfo.assignment_count", FormationInfo.ASSIGNMENT_COUNT),
                entry("RgnFormationInfo.total_cost", FormationInfo.TOTAL_COST),
                entry("RgnNativeApi.engine_agent_create_configured", Api.ENGINE_AGENT_CREATE_CONFIGURED),
                entry("RgnNavigationObservationSettings.size", ObservationSettings.SIZE),
                entry("RgnNavigationObservationSettings.struct_size", ObservationSettings.STRUCT_SIZE),
                entry("RgnNavigationObservationSettings.struct_version", ObservationSettings.STRUCT_VERSION),
                entry("RgnNavigationObservationSettings.no_locomotion", ObservationSettings.NO_LOCOMOTION),
                entry("RgnNavigationObservationSettings.replan_on_deviation", ObservationSettings.REPLAN_ON_DEVIATION),
                entry("RgnNavigationObservationSettings.maximum_deviation", ObservationSettings.MAXIMUM_DEVIATION),
                entry(
                        "RgnNavigationObservationSettings.replan_interval_seconds",
                        ObservationSettings.REPLAN_INTERVAL_SECONDS),
                entry("RgnNativeApi.engine_set_congestion", Api.ENGINE_SET_CONGESTION),
                entry("RgnNativeApi.congestion_collect", Api.CONGESTION_COLLECT),
                entry("RgnNativeApi.engine_collect_congestion", Api.ENGINE_COLLECT_CONGESTION),
                entry("RgnNativeApi.reservations_reserve_all", Api.RESERVATIONS_RESERVE_ALL),
                entry("RgnNativeApi.reservations_sample", Api.RESERVATIONS_SAMPLE),
                entry("RgnNativeApi.reservations_check_step", Api.RESERVATIONS_CHECK_STEP),
                entry("RgnNativeApi.engine_set_reservation_execution", Api.ENGINE_SET_RESERVATION_EXECUTION),
                entry("RgnNativeApi.engine_reservation_execution_status", Api.ENGINE_RESERVATION_EXECUTION_STATUS),
                entry("RgnNativeApi.engine_reservation_trajectory", Api.ENGINE_RESERVATION_TRAJECTORY),
                entry("RgnNativeApi.engine_recover_reservations", Api.ENGINE_RECOVER_RESERVATIONS),
                entry("RgnNativeApi.engine_replan_reservations", Api.ENGINE_REPLAN_RESERVATIONS),
                entry("RgnNativeApi.engine_navigate_reservations", Api.ENGINE_NAVIGATE_RESERVATIONS),
                entry("RgnNativeApi.engine_navigate_formation", Api.ENGINE_NAVIGATE_FORMATION),
                entry("RgnTrafficSettings.size", TrafficSettings.SIZE),
                entry("RgnTrafficSettings.struct_size", TrafficSettings.STRUCT_SIZE),
                entry("RgnTrafficSettings.struct_version", TrafficSettings.STRUCT_VERSION),
                entry("RgnTrafficSettings.enabled", TrafficSettings.ENABLED),
                entry("RgnTrafficSettings.reserved", TrafficSettings.RESERVED),
                entry("RgnTrafficSettings.interval_seconds", TrafficSettings.INTERVAL_SECONDS),
                entry("RgnTrafficSettings.cooldown_seconds", TrafficSettings.COOLDOWN_SECONDS),
                entry("RgnTrafficSettings.minimum_gain_seconds", TrafficSettings.MINIMUM_GAIN_SECONDS),
                entry("RgnTrafficSettings.minimum_gain_ratio", TrafficSettings.MINIMUM_GAIN_RATIO),
                entry("RgnTrafficSettings.forecast_time_step", TrafficSettings.FORECAST_TIME_STEP),
                entry("RgnTrafficSettings.reserved2", TrafficSettings.RESERVED2),
                entry("RgnTrafficSettings.maximum_forecast_steps", TrafficSettings.MAXIMUM_FORECAST_STEPS),
                entry("RgnTrafficForecast.size", TrafficForecast.SIZE),
                entry("RgnTrafficForecast.struct_size", TrafficForecast.STRUCT_SIZE),
                entry("RgnTrafficForecast.struct_version", TrafficForecast.STRUCT_VERSION),
                entry("RgnTrafficForecast.path_status", TrafficForecast.PATH_STATUS),
                entry("RgnTrafficForecast.reserved", TrafficForecast.RESERVED),
                entry("RgnTrafficForecast.schedule", TrafficForecast.SCHEDULE),
                entry("RgnTrafficForecast.points", TrafficForecast.POINTS),
                entry("RgnTrafficForecast.point_count", TrafficForecast.POINT_COUNT),
                entry("RgnTrafficForecast.stamps", TrafficForecast.STAMPS),
                entry("RgnTrafficForecast.stamp_count", TrafficForecast.STAMP_COUNT),
                entry("RgnTrafficForecast.maximum_speed", TrafficForecast.MAXIMUM_SPEED),
                entry("RgnTrafficForecast.destination", TrafficForecast.DESTINATION),
                entry("RgnTrafficInfo.size", TrafficInfo.SIZE),
                entry("RgnTrafficInfo.struct_size", TrafficInfo.STRUCT_SIZE),
                entry("RgnTrafficInfo.struct_version", TrafficInfo.STRUCT_VERSION),
                entry("RgnTrafficInfo.decision", TrafficInfo.DECISION),
                entry("RgnTrafficInfo.status", TrafficInfo.STATUS),
                entry("RgnTrafficInfo.current_seconds", TrafficInfo.CURRENT_SECONDS),
                entry("RgnTrafficInfo.candidate_seconds", TrafficInfo.CANDIDATE_SECONDS),
                entry("RgnTrafficInfo.forecast_steps", TrafficInfo.FORECAST_STEPS),
                entry("RgnNativeApi.engine_set_traffic", Api.ENGINE_SET_TRAFFIC),
                entry("RgnNativeApi.engine_get_traffic", Api.ENGINE_GET_TRAFFIC),
                entry("RgnNativeApi.movement_set_braking", Api.MOVEMENT_SET_BRAKING),
                entry("RgnNativeApi.movement_get_braking", Api.MOVEMENT_GET_BRAKING),
                entry("RgnNativeApi.reservations_preview_cbs", Api.RESERVATIONS_PREVIEW_CBS),
                entry("RgnNativeApi.compute_capabilities", Api.COMPUTE_CAPABILITIES),
                entry("RgnNativeApi.moving_formation_copy_offsets", Api.MOVING_FORMATION_COPY_OFFSETS),
                entry("RgnReservationCbsSettings.size", ReservationCbsSettings.SIZE),
                entry("RgnReservationCbsSettings.struct_size", ReservationCbsSettings.STRUCT_SIZE),
                entry("RgnReservationCbsSettings.struct_version", ReservationCbsSettings.STRUCT_VERSION),
                entry("RgnReservationCbsSettings.maximum_nodes", ReservationCbsSettings.MAXIMUM_NODES),
                entry("RgnReservationCbsSettings.maximum_expansions", ReservationCbsSettings.MAXIMUM_EXPANSIONS),
                entry("RgnReservationCbsSettings.maximum_bytes", ReservationCbsSettings.MAXIMUM_BYTES),
                entry("RgnReservationCbsSettings.memory_budget", ReservationCbsSettings.MEMORY_BUDGET),
                entry("RgnReservationCbsSettings.execution", ReservationCbsSettings.EXECUTION),
                entry("RgnReservationCbsSettings.search_algorithm", ReservationCbsSettings.SEARCH_ALGORITHM),
                entry("RgnReservationCbsSettings.reserved", ReservationCbsSettings.RESERVED),
                entry("RgnReservationCbsSettings.budget_mode", ReservationCbsSettings.BUDGET_MODE),
                entry("RgnReservationCbsSettings.reserved_budget", ReservationCbsSettings.RESERVED_BUDGET),
                entry("RgnReservationCbsSettings.maximum_seconds", ReservationCbsSettings.MAXIMUM_SECONDS),
                entry(
                        "RgnReservationCbsSettings.maximum_objective_factor",
                        ReservationCbsSettings.MAXIMUM_OBJECTIVE_FACTOR),
                entry("RgnReservationRecoverySettings.algorithm", ReservationRecoverySettings.ALGORITHM),
                entry("RgnReservationRecoverySettings.reserved5", ReservationRecoverySettings.RESERVED5),
                entry("RgnReservationRecoverySettings.cbs_settings", ReservationRecoverySettings.CBS_SETTINGS),
                entry("RgnReservationRecoverySettings.size", ReservationRecoverySettings.SIZE),
                entry(
                        "RgnReservationRecoverySettings.maximum_priority_orders",
                        ReservationRecoverySettings.MAXIMUM_PRIORITY_ORDERS),
                entry("RgnReservationRecoverySettings.braking", ReservationRecoverySettings.BRAKING),
                entry("RgnReservationRecoverySettings.delay_departure", ReservationRecoverySettings.DELAY_DEPARTURE),
                entry("RgnReservationRecoverySettings.reserved4", ReservationRecoverySettings.RESERVED4),
                entry("RgnReservationRecoverySettings.reserved3", ReservationRecoverySettings.RESERVED3),
                entry("RgnReservationRecoverySettings.struct_size", ReservationRecoverySettings.STRUCT_SIZE),
                entry("RgnReservationRecoverySettings.struct_version", ReservationRecoverySettings.STRUCT_VERSION),
                entry("RgnReservationRecoverySettings.time_step", ReservationRecoverySettings.TIME_STEP),
                entry("RgnReservationRecoverySettings.tracking_margin", ReservationRecoverySettings.TRACKING_MARGIN),
                entry("RgnReservationRecoverySettings.maximum_steps", ReservationRecoverySettings.MAXIMUM_STEPS),
                entry(
                        "RgnReservationRecoverySettings.goal_hold_seconds",
                        ReservationRecoverySettings.GOAL_HOLD_SECONDS),
                entry("RgnReservationRecoverySettings.maximum_agents", ReservationRecoverySettings.MAXIMUM_AGENTS),
                entry("RgnReservationRecoverySettings.maximum_points", ReservationRecoverySettings.MAXIMUM_POINTS),
                entry("RgnReservationRecoveryObservation.size", ReservationRecoveryObservation.SIZE),
                entry("RgnReservationRecoveryObservation.agent", ReservationRecoveryObservation.AGENT),
                entry("RgnReservationRecoveryObservation.observed", ReservationRecoveryObservation.OBSERVED),
                entry("RgnReservationRecoverySchedule.size", ReservationRecoverySchedule.SIZE),
                entry("RgnReservationRecoverySchedule.point_offset", ReservationRecoverySchedule.POINT_OFFSET),
                entry("RgnReservationRecoverySchedule.point_count", ReservationRecoverySchedule.POINT_COUNT),
                entry("RgnReservationRecoverySchedule.steps", ReservationRecoverySchedule.STEPS),
                entry("RgnReservationRecoverySchedule.terminal", ReservationRecoverySchedule.TERMINAL),
                entry("RgnReservationRecoveryInfo.size", ReservationRecoveryInfo.SIZE),
                entry("RgnReservationRecoveryInfo.struct_size", ReservationRecoveryInfo.STRUCT_SIZE),
                entry("RgnReservationRecoveryInfo.struct_version", ReservationRecoveryInfo.STRUCT_VERSION),
                entry("RgnReservationRecoveryInfo.path_status", ReservationRecoveryInfo.PATH_STATUS),
                entry("RgnReservationRecoveryInfo.reservation_status", ReservationRecoveryInfo.RESERVATION_STATUS),
                entry("RgnReservationRecoveryInfo.failed_agent", ReservationRecoveryInfo.FAILED_AGENT),
                entry("RgnReservationRecoveryInfo.other_agent", ReservationRecoveryInfo.OTHER_AGENT),
                entry("RgnReservationRecoveryInfo.conflict_seconds", ReservationRecoveryInfo.CONFLICT_SECONDS),
                entry("RgnReservationRecoveryInfo.schedule_count", ReservationRecoveryInfo.SCHEDULE_COUNT),
                entry("RgnReservationRecoveryInfo.point_count", ReservationRecoveryInfo.POINT_COUNT),
                entry("RgnMotionScheduleSettings.size", MotionScheduleSettings.SIZE),
                entry("RgnMotionScheduleSettings.braking", MotionScheduleSettings.BRAKING),
                entry("RgnMotionScheduleSettings.reserved3", MotionScheduleSettings.RESERVED3),
                entry("RgnMotionScheduleSettings.struct_size", MotionScheduleSettings.STRUCT_SIZE),
                entry("RgnMotionScheduleSettings.struct_version", MotionScheduleSettings.STRUCT_VERSION),
                entry("RgnMotionScheduleSettings.start_seconds", MotionScheduleSettings.START_SECONDS),
                entry("RgnMotionScheduleSettings.time_step", MotionScheduleSettings.TIME_STEP),
                entry("RgnMotionScheduleSettings.reserved", MotionScheduleSettings.RESERVED),
                entry("RgnMotionScheduleSettings.maximum_steps", MotionScheduleSettings.MAXIMUM_STEPS),
                entry("RgnMotionScheduleSettings.goal_hold_seconds", MotionScheduleSettings.GOAL_HOLD_SECONDS),
                entry("RgnMotionScheduleSettings.center_offset", MotionScheduleSettings.CENTER_OFFSET),
                entry("RgnMotionScheduleSettings.reserved2", MotionScheduleSettings.RESERVED2),
                entry("RgnReservationSample.size", ReservationSample.SIZE),
                entry("RgnReservationSample.struct_size", ReservationSample.STRUCT_SIZE),
                entry("RgnReservationSample.struct_version", ReservationSample.STRUCT_VERSION),
                entry("RgnReservationSample.status", ReservationSample.STATUS),
                entry("RgnReservationSample.reserved", ReservationSample.RESERVED),
                entry("RgnReservationSample.position", ReservationSample.POSITION),
                entry("RgnReservationSample.velocity", ReservationSample.VELOCITY),
                entry("RgnReservationSample.next_seconds", ReservationSample.NEXT_SECONDS),
                entry("RgnReservationSample.radius", ReservationSample.RADIUS),
                entry("RgnReservationSample.reserved2", ReservationSample.RESERVED2),
                entry("RgnReservationRequest.size", ReservationRequest.SIZE),
                entry("RgnReservationRequest.agent", ReservationRequest.AGENT),
                entry("RgnReservationRequest.radius", ReservationRequest.RADIUS),
                entry("RgnReservationRequest.reserved", ReservationRequest.RESERVED),
                entry("RgnReservationRequest.points", ReservationRequest.POINTS),
                entry("RgnReservationRequest.point_count", ReservationRequest.POINT_COUNT),
                entry("RgnNativeApi.formation_create", Api.FORMATION_CREATE),
                entry("RgnNativeApi.formation_destroy", Api.FORMATION_DESTROY),
                entry("RgnNativeApi.formation_frame", Api.FORMATION_FRAME),
                entry("RgnNativeApi.formation_add", Api.FORMATION_ADD),
                entry("RgnNativeApi.formation_slots", Api.FORMATION_SLOTS),
                entry("RgnNativeApi.formation_costs", Api.FORMATION_COSTS),
                entry("RgnNativeApi.formation_execute", Api.FORMATION_EXECUTE),
                entry("RgnNativeApi.formation_cancel", Api.FORMATION_CANCEL),
                entry("RgnNativeApi.formation_info", Api.FORMATION_INFO),
                entry("RgnNativeApi.formation_copy_assignments", Api.FORMATION_COPY_ASSIGNMENTS),
                entry("RgnMapfStep.size", MapfStep.SIZE),
                entry("RgnMapfStep.from", MapfStep.FROM),
                entry("RgnMapfStep.to", MapfStep.TO),
                entry("RgnMapfStep.portal_index", MapfStep.PORTAL_INDEX),
                entry("RgnMapfStep.begin_seconds", MapfStep.BEGIN_SECONDS),
                entry("RgnMapfStep.end_seconds", MapfStep.END_SECONDS),
                entry("RgnMapfSettings.size", MapfSettings.SIZE),
                entry("RgnMapfSettings.struct_size", MapfSettings.STRUCT_SIZE),
                entry("RgnMapfSettings.struct_version", MapfSettings.STRUCT_VERSION),
                entry("RgnMapfSettings.maximum_agents", MapfSettings.MAXIMUM_AGENTS),
                entry("RgnMapfSettings.maximum_nodes", MapfSettings.MAXIMUM_NODES),
                entry("RgnMapfSettings.maximum_portals", MapfSettings.MAXIMUM_PORTALS),
                entry("RgnMapfSettings.maximum_time_steps", MapfSettings.MAXIMUM_TIME_STEPS),
                entry("RgnMapfSettings.maximum_high_level_nodes", MapfSettings.MAXIMUM_HIGH_LEVEL_NODES),
                entry("RgnMapfSettings.maximum_low_level_states", MapfSettings.MAXIMUM_LOW_LEVEL_STATES),
                entry("RgnMapfSettings.maximum_expansions", MapfSettings.MAXIMUM_EXPANSIONS),
                entry("RgnMapfSettings.maximum_retained_steps", MapfSettings.MAXIMUM_RETAINED_STEPS),
                entry("RgnMapfSettings.time_step_seconds", MapfSettings.TIME_STEP_SECONDS),
                entry("RgnMapfAgent.size", MapfAgent.SIZE),
                entry("RgnMapfAgent.id", MapfAgent.ID),
                entry("RgnMapfAgent.start", MapfAgent.START),
                entry("RgnMapfAgent.goal", MapfAgent.GOAL),
                entry("RgnMapfAgent.radius", MapfAgent.RADIUS),
                entry("RgnMapfAgent.maximum_speed", MapfAgent.MAXIMUM_SPEED),
                entry("RgnMapfInfo.size", MapfInfo.SIZE),
                entry("RgnMapfInfo.struct_size", MapfInfo.STRUCT_SIZE),
                entry("RgnMapfInfo.struct_version", MapfInfo.STRUCT_VERSION),
                entry("RgnMapfInfo.status", MapfInfo.STATUS),
                entry("RgnMapfInfo.reserved", MapfInfo.RESERVED),
                entry("RgnMapfInfo.generation", MapfInfo.GENERATION),
                entry("RgnMapfInfo.high_level_nodes", MapfInfo.HIGH_LEVEL_NODES),
                entry("RgnMapfInfo.expanded_states", MapfInfo.EXPANDED_STATES),
                entry("RgnMapfInfo.conflicts", MapfInfo.CONFLICTS),
                entry("RgnMapfInfo.route_count", MapfInfo.ROUTE_COUNT),
                entry("RgnMapfInfo.sum_arrival_seconds", MapfInfo.SUM_ARRIVAL_SECONDS),
                entry("RgnMapfRouteInfo.size", MapfRouteInfo.SIZE),
                entry("RgnMapfRouteInfo.struct_size", MapfRouteInfo.STRUCT_SIZE),
                entry("RgnMapfRouteInfo.struct_version", MapfRouteInfo.STRUCT_VERSION),
                entry("RgnMapfRouteInfo.agent", MapfRouteInfo.AGENT),
                entry("RgnMapfRouteInfo.arrival_seconds", MapfRouteInfo.ARRIVAL_SECONDS),
                entry("RgnMapfRouteInfo.point_count", MapfRouteInfo.POINT_COUNT),
                entry("RgnNativeApi.mapf_create", Api.MAPF_CREATE),
                entry("RgnNativeApi.mapf_destroy", Api.MAPF_DESTROY),
                entry("RgnNativeApi.mapf_add", Api.MAPF_ADD),
                entry("RgnNativeApi.mapf_execute", Api.MAPF_EXECUTE),
                entry("RgnNativeApi.mapf_cancel", Api.MAPF_CANCEL),
                entry("RgnNativeApi.mapf_info", Api.MAPF_INFO),
                entry("RgnNativeApi.mapf_route_info", Api.MAPF_ROUTE_INFO),
                entry("RgnNativeApi.mapf_copy_points", Api.MAPF_COPY_POINTS),
                entry("RgnIncrementalSettings.size", IncrementalSettings.SIZE),
                entry("RgnIncrementalSettings.struct_size", IncrementalSettings.STRUCT_SIZE),
                entry("RgnIncrementalSettings.struct_version", IncrementalSettings.STRUCT_VERSION),
                entry("RgnIncrementalSettings.maximum_nodes", IncrementalSettings.MAXIMUM_NODES),
                entry("RgnIncrementalSettings.maximum_portals", IncrementalSettings.MAXIMUM_PORTALS),
                entry("RgnIncrementalSettings.maximum_expansions", IncrementalSettings.MAXIMUM_EXPANSIONS),
                entry("RgnIncrementalSettings.algorithm", IncrementalSettings.ALGORITHM),
                entry("RgnIncrementalSettings.reserved", IncrementalSettings.RESERVED),
                entry("RgnIncrementalSettings.fine_graph", IncrementalSettings.FINE_GRAPH),
                entry("RgnIncrementalSettings.reserved2", IncrementalSettings.RESERVED2),
                entry("RgnIncrementalSettings.memory_budget", IncrementalSettings.MEMORY_BUDGET),
                entry("RgnIncrementalSettings.compute_backend", IncrementalSettings.COMPUTE_BACKEND),
                entry("RgnIncrementalSettings.reserved3", IncrementalSettings.RESERVED3),
                entry("RgnComputeCapabilities.size", ComputeCapabilities.SIZE),
                entry("RgnComputeCapabilities.struct_size", ComputeCapabilities.STRUCT_SIZE),
                entry("RgnComputeCapabilities.struct_version", ComputeCapabilities.STRUCT_VERSION),
                entry("RgnComputeCapabilities.backend", ComputeCapabilities.BACKEND),
                entry("RgnComputeCapabilities.status", ComputeCapabilities.STATUS),
                entry("RgnComputeCapabilities.flags", ComputeCapabilities.FLAGS),
                entry("RgnComputeCapabilities.algorithm", ComputeCapabilities.ALGORITHM),
                entry("RgnComputeCapabilities.maximum_storage_bytes", ComputeCapabilities.MAXIMUM_STORAGE_BYTES),
                entry("RgnComputeCapabilities.device", ComputeCapabilities.DEVICE),
                entry("RgnComputeCapabilities.message", ComputeCapabilities.MESSAGE),
                entry("RgnIncrementalInfo.size", IncrementalInfo.SIZE),
                entry("RgnIncrementalInfo.struct_size", IncrementalInfo.STRUCT_SIZE),
                entry("RgnIncrementalInfo.struct_version", IncrementalInfo.STRUCT_VERSION),
                entry("RgnIncrementalInfo.status", IncrementalInfo.STATUS),
                entry("RgnIncrementalInfo.reserved", IncrementalInfo.RESERVED),
                entry("RgnIncrementalInfo.generation", IncrementalInfo.GENERATION),
                entry("RgnIncrementalInfo.goal", IncrementalInfo.GOAL),
                entry("RgnIncrementalInfo.node_count", IncrementalInfo.NODE_COUNT),
                entry("RgnIncrementalInfo.portal_count", IncrementalInfo.PORTAL_COUNT),
                entry("RgnIncrementalInfo.expanded_nodes", IncrementalInfo.EXPANDED_NODES),
                entry("RgnIncrementalInfo.reused_nodes", IncrementalInfo.REUSED_NODES),
                entry("RgnIncrementalInfo.queued_nodes", IncrementalInfo.QUEUED_NODES),
                entry("RgnFlowEntry.size", FlowEntry.SIZE),
                entry("RgnFlowEntry.node", FlowEntry.NODE),
                entry("RgnFlowEntry.next", FlowEntry.NEXT),
                entry("RgnFlowEntry.cost", FlowEntry.COST),
                entry("RgnFlowEntry.direction", FlowEntry.DIRECTION),
                entry("RgnFlowEntry.reachable", FlowEntry.REACHABLE),
                entry("RgnFlowEntry.portal_index", FlowEntry.PORTAL_INDEX),
                entry("RgnNativeApi.incremental_create", Api.INCREMENTAL_CREATE),
                entry("RgnNativeApi.incremental_destroy", Api.INCREMENTAL_DESTROY),
                entry("RgnNativeApi.incremental_refresh", Api.INCREMENTAL_REFRESH),
                entry("RgnNativeApi.incremental_find", Api.INCREMENTAL_FIND),
                entry("RgnNativeApi.incremental_flow", Api.INCREMENTAL_FLOW),
                entry("RgnNativeApi.incremental_info", Api.INCREMENTAL_INFO),
                entry("RgnNativeApi.flow_destroy", Api.FLOW_DESTROY),
                entry("RgnNativeApi.flow_info", Api.FLOW_INFO),
                entry("RgnNativeApi.flow_copy_entries", Api.FLOW_COPY_ENTRIES),
                entry("RgnNativeApi.surface_streaming_create", Api.SURFACE_STREAMING_CREATE),
                entry("RgnNativeApi.surface_streaming_destroy", Api.SURFACE_STREAMING_DESTROY),
                entry("RgnNativeApi.surface_streaming_register", Api.SURFACE_STREAMING_REGISTER),
                entry("RgnNativeApi.surface_streaming_unregister", Api.SURFACE_STREAMING_UNREGISTER),
                entry("RgnNativeApi.surface_streaming_add_invoker", Api.SURFACE_STREAMING_ADD_INVOKER),
                entry("RgnNativeApi.surface_streaming_update_invoker", Api.SURFACE_STREAMING_UPDATE_INVOKER),
                entry("RgnNativeApi.surface_streaming_remove_invoker", Api.SURFACE_STREAMING_REMOVE_INVOKER),
                entry("RgnNativeApi.surface_streaming_update", Api.SURFACE_STREAMING_UPDATE),
                entry("RgnNativeApi.surface_streaming_clear", Api.SURFACE_STREAMING_CLEAR),
                entry("RgnNativeApi.surface_streaming_rebuild", Api.SURFACE_STREAMING_REBUILD),
                entry("RgnNativeApi.surface_streaming_find_path", Api.SURFACE_STREAMING_FIND_PATH),
                entry("RgnNativeApi.surface_streaming_project", Api.SURFACE_STREAMING_PROJECT),
                entry("RgnNativeApi.surface_streaming_tile", Api.SURFACE_STREAMING_TILE),
                entry("RgnNativeApi.surface_streaming_stats", Api.SURFACE_STREAMING_STATS),
                entry("RgnNativeApi.surface_load_complete", Api.SURFACE_LOAD_COMPLETE),
                entry("RgnNativeApi.volume_capture_provider", Api.VOLUME_CAPTURE_PROVIDER),
                entry("RgnNativeApi.provider_volume_view", Api.PROVIDER_VOLUME_VIEW),
                entry("RgnPluginTransform.size", Transform.SIZE),
                entry("RgnPluginTransform.translation", Transform.TRANSLATION),
                entry("RgnPluginTransform.forward", Transform.FORWARD),
                entry("RgnPluginTransform.up", Transform.UP),
                entry("RgnNativeApi.constraint_callbacks", Api.CONSTRAINT_CALLBACKS),
                entry("RgnNativeApi.volume_repair", Api.VOLUME_REPAIR),
                entry("RgnNativeApi.replan_destroy", Api.REPLAN_DESTROY),
                entry("RgnNativeApi.replan_info", Api.REPLAN_INFO),
                entry("RgnNativeApi.replan_path", Api.REPLAN_PATH),
                entry("RgnNativeApi.replan_message", Api.REPLAN_MESSAGE),
                entry("RgnSpatialQuerySettings.size", SpatialQuerySettings.SIZE),
                entry("RgnSpatialQuerySettings.struct_size", SpatialQuerySettings.STRUCT_SIZE),
                entry("RgnSpatialQuerySettings.struct_version", SpatialQuerySettings.STRUCT_VERSION),
                entry("RgnSpatialQuerySettings.agent_radius", SpatialQuerySettings.AGENT_RADIUS),
                entry(
                        "RgnSpatialQuerySettings.maximum_projection_distance",
                        SpatialQuerySettings.MAXIMUM_PROJECTION_DISTANCE),
                entry("RgnSpatialQuerySettings.maximum_visited_voxels", SpatialQuerySettings.MAXIMUM_VISITED_VOXELS),
                entry("RgnSpatialQuerySettings.random_attempt_budget", SpatialQuerySettings.RANDOM_ATTEMPT_BUDGET),
                entry("RgnSpatialQuerySettings.random_seed", SpatialQuerySettings.RANDOM_SEED),
                entry("RgnSpatialQuerySettings.scratch_budget", SpatialQuerySettings.SCRATCH_BUDGET),
                entry("RgnSpatialProjection.size", SpatialProjection.SIZE),
                entry("RgnSpatialProjection.struct_size", SpatialProjection.STRUCT_SIZE),
                entry("RgnSpatialProjection.struct_version", SpatialProjection.STRUCT_VERSION),
                entry("RgnSpatialProjection.position", SpatialProjection.POSITION),
                entry("RgnSpatialProjection.voxel", SpatialProjection.VOXEL),
                entry("RgnSpatialProjection.distance", SpatialProjection.DISTANCE),
                entry("RgnSpatialProjection.found", SpatialProjection.FOUND),
                entry("RgnNativeApi.volume_spatial_queries", Api.VOLUME_SPATIAL_QUERIES),
                entry("RgnNativeApi.provider_spatial_queries", Api.PROVIDER_SPATIAL_QUERIES),
                entry("RgnNativeApi.spatial_destroy", Api.SPATIAL_DESTROY),
                entry("RgnNativeApi.spatial_navigable", Api.SPATIAL_NAVIGABLE),
                entry("RgnNativeApi.spatial_navigable_batch", Api.SPATIAL_NAVIGABLE_BATCH),
                entry("RgnNativeApi.spatial_project", Api.SPATIAL_PROJECT),
                entry("RgnNativeApi.spatial_project_batch", Api.SPATIAL_PROJECT_BATCH),
                entry("RgnNativeApi.spatial_random", Api.SPATIAL_RANDOM),
                entry("RgnRaycastQuery.size", RaycastQuery.SIZE),
                entry("RgnRaycastQuery.struct_size", RaycastQuery.STRUCT_SIZE),
                entry("RgnRaycastQuery.struct_version", RaycastQuery.STRUCT_VERSION),
                entry("RgnRaycastQuery.start", RaycastQuery.START),
                entry("RgnRaycastQuery.end", RaycastQuery.END),
                entry("RgnRaycastQuery.radius", RaycastQuery.RADIUS),
                entry("RgnRaycastQuery.collect_traversal", RaycastQuery.COLLECT_TRAVERSAL),
                entry("RgnVolumeVoxel.size", VolumeVoxel.SIZE),
                entry("RgnVolumeVoxel.volume", VolumeVoxel.VOLUME),
                entry("RgnVolumeVoxel.voxel", VolumeVoxel.VOXEL),
                entry("RgnVolumeVoxel.reserved", VolumeVoxel.RESERVED),
                entry("RgnRaycastInfo.size", RaycastInfo.SIZE),
                entry("RgnRaycastInfo.struct_size", RaycastInfo.STRUCT_SIZE),
                entry("RgnRaycastInfo.struct_version", RaycastInfo.STRUCT_VERSION),
                entry("RgnRaycastInfo.blocked", RaycastInfo.BLOCKED),
                entry("RgnRaycastInfo.fraction", RaycastInfo.FRACTION),
                entry("RgnRaycastInfo.position", RaycastInfo.POSITION),
                entry("RgnRaycastInfo.normal", RaycastInfo.NORMAL),
                entry("RgnRaycastInfo.voxel", RaycastInfo.VOXEL),
                entry("RgnRaycastInfo.reserved", RaycastInfo.RESERVED),
                entry("RgnRaycastInfo.visited_voxel_count", RaycastInfo.VISITED_VOXEL_COUNT),
                entry("RgnRaycastInfo.volume", RaycastInfo.VOLUME),
                entry("RgnRaycastInfo.traversal_count", RaycastInfo.TRAVERSAL_COUNT),
                entry("RgnRaycastInfo.hit_traversal_count", RaycastInfo.HIT_TRAVERSAL_COUNT),
                entry("RgnConeCastQuery.size", ConeCastQuery.SIZE),
                entry("RgnConeCastQuery.struct_size", ConeCastQuery.STRUCT_SIZE),
                entry("RgnConeCastQuery.struct_version", ConeCastQuery.STRUCT_VERSION),
                entry("RgnConeCastQuery.origin", ConeCastQuery.ORIGIN),
                entry("RgnConeCastQuery.direction", ConeCastQuery.DIRECTION),
                entry("RgnConeCastQuery.length", ConeCastQuery.LENGTH),
                entry("RgnConeCastQuery.half_angle_radians", ConeCastQuery.HALF_ANGLE_RADIANS),
                entry("RgnConeCastQuery.maximum_results", ConeCastQuery.MAXIMUM_RESULTS),
                entry("RgnConeCastInfo.size", ConeCastInfo.SIZE),
                entry("RgnConeCastInfo.struct_size", ConeCastInfo.STRUCT_SIZE),
                entry("RgnConeCastInfo.struct_version", ConeCastInfo.STRUCT_VERSION),
                entry("RgnConeCastInfo.tested_voxel_count", ConeCastInfo.TESTED_VOXEL_COUNT),
                entry("RgnConeCastInfo.voxel_count", ConeCastInfo.VOXEL_COUNT),
                entry("RgnConeCastInfo.truncated", ConeCastInfo.TRUNCATED),
                entry("RgnConeCastInfo.reserved", ConeCastInfo.RESERVED),
                entry("RgnNativeApi.spatial_trace", Api.SPATIAL_TRACE),
                entry("RgnNativeApi.spatial_trace_many", Api.SPATIAL_TRACE_MANY),
                entry("RgnNativeApi.raycast_destroy", Api.RAYCAST_DESTROY),
                entry("RgnNativeApi.raycast_info", Api.RAYCAST_INFO),
                entry("RgnNativeApi.raycast_traversal", Api.RAYCAST_TRAVERSAL),
                entry("RgnNativeApi.spatial_cone", Api.SPATIAL_CONE),
                entry("RgnNativeApi.spatial_cone_many", Api.SPATIAL_CONE_MANY),
                entry("RgnNativeApi.cone_destroy", Api.CONE_DESTROY),
                entry("RgnNativeApi.cone_info", Api.CONE_INFO),
                entry("RgnNativeApi.cone_voxels", Api.CONE_VOXELS),
                entry("RgnReachabilityDistance.size", ReachabilityDistance.SIZE),
                entry("RgnReachabilityDistance.length", ReachabilityDistance.LENGTH),
                entry("RgnReachabilityDistance.found", ReachabilityDistance.FOUND),
                entry("RgnReachablePoint.size", ReachablePoint.SIZE),
                entry("RgnReachablePoint.position", ReachablePoint.POSITION),
                entry("RgnReachablePoint.path_length", ReachablePoint.PATH_LENGTH),
                entry("RgnNativeApi.spatial_path_length", Api.SPATIAL_PATH_LENGTH),
                entry("RgnNativeApi.spatial_path_lengths", Api.SPATIAL_PATH_LENGTHS),
                entry("RgnNativeApi.spatial_random_reachable", Api.SPATIAL_RANDOM_REACHABLE),
                entry("RgnNativeApi.path_sample", Api.PATH_SAMPLE),
                entry("RgnNativeApi.path_samples_destroy", Api.PATH_SAMPLES_DESTROY),
                entry("RgnNativeApi.path_samples_count", Api.PATH_SAMPLES_COUNT),
                entry("RgnNativeApi.path_samples_copy", Api.PATH_SAMPLES_COPY),
                entry("RgnTacticalSettings.size", TacticalSettings.SIZE),
                entry("RgnTacticalSettings.struct_size", TacticalSettings.STRUCT_SIZE),
                entry("RgnTacticalSettings.struct_version", TacticalSettings.STRUCT_VERSION),
                entry("RgnTacticalSettings.maximum_enumerated_voxels", TacticalSettings.MAXIMUM_ENUMERATED_VOXELS),
                entry("RgnTacticalSettings.maximum_regions", TacticalSettings.MAXIMUM_REGIONS),
                entry("RgnTacticalSettings.maximum_visibility_pairs", TacticalSettings.MAXIMUM_VISIBILITY_PAIRS),
                entry("RgnTacticalSettings.build_visibility", TacticalSettings.BUILD_VISIBILITY),
                entry("RgnTacticalSettings.reserved", TacticalSettings.RESERVED),
                entry("RgnTacticalInfo.size", TacticalInfo.SIZE),
                entry("RgnTacticalInfo.struct_size", TacticalInfo.STRUCT_SIZE),
                entry("RgnTacticalInfo.struct_version", TacticalInfo.STRUCT_VERSION),
                entry("RgnTacticalInfo.status", TacticalInfo.STATUS),
                entry("RgnTacticalInfo.reserved", TacticalInfo.RESERVED),
                entry("RgnTacticalInfo.volume", TacticalInfo.VOLUME),
                entry("RgnTacticalInfo.revision", TacticalInfo.REVISION),
                entry("RgnTacticalInfo.region_count", TacticalInfo.REGION_COUNT),
                entry("RgnTacticalRegion.size", TacticalRegion.SIZE),
                entry("RgnTacticalRegion.struct_size", TacticalRegion.STRUCT_SIZE),
                entry("RgnTacticalRegion.struct_version", TacticalRegion.STRUCT_VERSION),
                entry("RgnTacticalRegion.id", TacticalRegion.ID),
                entry("RgnTacticalRegion.reserved", TacticalRegion.RESERVED),
                entry("RgnTacticalRegion.bounds", TacticalRegion.BOUNDS),
                entry("RgnTacticalRegion.center", TacticalRegion.CENTER),
                entry("RgnTacticalRegion.reserved2", TacticalRegion.RESERVED2),
                entry("RgnTacticalRegion.voxel_count", TacticalRegion.VOXEL_COUNT),
                entry("RgnTacticalRegion.adjacent_count", TacticalRegion.ADJACENT_COUNT),
                entry("RgnTacticalRegion.visible_count", TacticalRegion.VISIBLE_COUNT),
                entry("RgnTacticalQuery.size", TacticalQuery.SIZE),
                entry("RgnTacticalQuery.struct_size", TacticalQuery.STRUCT_SIZE),
                entry("RgnTacticalQuery.struct_version", TacticalQuery.STRUCT_VERSION),
                entry("RgnTacticalQuery.origin", TacticalQuery.ORIGIN),
                entry("RgnTacticalQuery.visibility", TacticalQuery.VISIBILITY),
                entry("RgnTacticalQuery.observers", TacticalQuery.OBSERVERS),
                entry("RgnTacticalQuery.observer_count", TacticalQuery.OBSERVER_COUNT),
                entry("RgnTacticalQuery.distance_weight", TacticalQuery.DISTANCE_WEIGHT),
                entry("RgnTacticalQuery.visibility_weight", TacticalQuery.VISIBILITY_WEIGHT),
                entry("RgnTacticalQuery.space_weight", TacticalQuery.SPACE_WEIGHT),
                entry("RgnTacticalQuery.reserved", TacticalQuery.RESERVED),
                entry("RgnTacticalQuery.maximum_results", TacticalQuery.MAXIMUM_RESULTS),
                entry("RgnTacticalCandidate.size", TacticalCandidate.SIZE),
                entry("RgnTacticalCandidate.region", TacticalCandidate.REGION),
                entry("RgnTacticalCandidate.reserved", TacticalCandidate.RESERVED),
                entry("RgnTacticalCandidate.position", TacticalCandidate.POSITION),
                entry("RgnTacticalCandidate.score", TacticalCandidate.SCORE),
                entry("RgnTacticalCandidate.visible_observer_count", TacticalCandidate.VISIBLE_OBSERVER_COUNT),
                entry("RgnNativeApi.tactical_create", Api.TACTICAL_CREATE),
                entry("RgnNativeApi.tactical_destroy", Api.TACTICAL_DESTROY),
                entry("RgnNativeApi.tactical_info", Api.TACTICAL_INFO),
                entry("RgnNativeApi.tactical_message", Api.TACTICAL_MESSAGE),
                entry("RgnNativeApi.tactical_region", Api.TACTICAL_REGION),
                entry("RgnNativeApi.tactical_region_indices", Api.TACTICAL_REGION_INDICES),
                entry("RgnNativeApi.tactical_find_best", Api.TACTICAL_FIND_BEST),
                entry("RgnTrajectoryTrackingSettings.size", TrajectoryTrackingSettings.SIZE),
                entry("RgnTrajectoryTrackingSettings.struct_size", TrajectoryTrackingSettings.STRUCT_SIZE),
                entry("RgnTrajectoryTrackingSettings.struct_version", TrajectoryTrackingSettings.STRUCT_VERSION),
                entry("RgnTrajectoryTrackingSettings.maximum_deviation", TrajectoryTrackingSettings.MAXIMUM_DEVIATION),
                entry(
                        "RgnTrajectoryTrackingSettings.target_movement_threshold",
                        TrajectoryTrackingSettings.TARGET_MOVEMENT_THRESHOLD),
                entry(
                        "RgnTrajectoryTrackingSettings.projection_spacing",
                        TrajectoryTrackingSettings.PROJECTION_SPACING),
                entry("RgnTrajectoryTrackingSettings.reserved", TrajectoryTrackingSettings.RESERVED),
                entry(
                        "RgnTrajectoryTrackingSettings.maximum_projection_samples",
                        TrajectoryTrackingSettings.MAXIMUM_PROJECTION_SAMPLES),
                entry("RgnTrajectoryTrackingInfo.size", TrajectoryTrackingInfo.SIZE),
                entry("RgnTrajectoryTrackingInfo.struct_size", TrajectoryTrackingInfo.STRUCT_SIZE),
                entry("RgnTrajectoryTrackingInfo.struct_version", TrajectoryTrackingInfo.STRUCT_VERSION),
                entry("RgnTrajectoryTrackingInfo.status", TrajectoryTrackingInfo.STATUS),
                entry("RgnTrajectoryTrackingInfo.projected_distance", TrajectoryTrackingInfo.PROJECTED_DISTANCE),
                entry("RgnTrajectoryTrackingInfo.deviation", TrajectoryTrackingInfo.DEVIATION),
                entry("RgnTrajectoryTrackingInfo.reserved", TrajectoryTrackingInfo.RESERVED),
                entry("RgnNativeApi.tracker_create", Api.TRACKER_CREATE),
                entry("RgnNativeApi.tracker_destroy", Api.TRACKER_DESTROY),
                entry("RgnNativeApi.tracker_update", Api.TRACKER_UPDATE),
                entry("RgnNativeApi.tracker_info", Api.TRACKER_INFO),
                entry("RgnNativeApi.tracker_reset", Api.TRACKER_RESET),
                entry("RgnNavigationMoveSettings.size", NavigationMoveSettings.SIZE),
                entry("RgnNavigationMoveSettings.struct_size", NavigationMoveSettings.STRUCT_SIZE),
                entry("RgnNavigationMoveSettings.struct_version", NavigationMoveSettings.STRUCT_VERSION),
                entry("RgnNavigationMoveSettings.query", NavigationMoveSettings.QUERY),
                entry("RgnNavigationMoveSettings.usage", NavigationMoveSettings.USAGE),
                entry(
                        "RgnNavigationMoveSettings.maximum_inter_volume_gap",
                        NavigationMoveSettings.MAXIMUM_INTER_VOLUME_GAP),
                entry("RgnNavigationMoveSettings.arrival_distance", NavigationMoveSettings.ARRIVAL_DISTANCE),
                entry(
                        "RgnNavigationMoveSettings.tracked_target_repath_distance",
                        NavigationMoveSettings.TRACKED_TARGET_REPATH_DISTANCE),
                entry("RgnNavigationMoveSettings.replan_check_interval", NavigationMoveSettings.REPLAN_CHECK_INTERVAL),
                entry("RgnNavigationMoveSettings.query_priority", NavigationMoveSettings.QUERY_PRIORITY),
                entry("RgnNavigationMoveSettings.reserved", NavigationMoveSettings.RESERVED),
                entry("RgnNavigationMoveSettings.maximum_replans", NavigationMoveSettings.MAXIMUM_REPLANS),
                entry(
                        "RgnNavigationMoveSettings.maximum_query_runtime_ms",
                        NavigationMoveSettings.MAXIMUM_QUERY_RUNTIME_MS),
                entry("RgnNavigatorInfo.size", NavigatorInfo.SIZE),
                entry("RgnNavigatorInfo.struct_size", NavigatorInfo.STRUCT_SIZE),
                entry("RgnNavigatorInfo.struct_version", NavigatorInfo.STRUCT_VERSION),
                entry("RgnNavigatorInfo.state", NavigatorInfo.STATE),
                entry("RgnNavigatorInfo.reserved", NavigatorInfo.RESERVED),
                entry("RgnNavigatorInfo.request", NavigatorInfo.REQUEST),
                entry("RgnNavigatorOutput.size", NavigatorOutput.SIZE),
                entry("RgnNavigatorOutput.struct_size", NavigatorOutput.STRUCT_SIZE),
                entry("RgnNavigatorOutput.struct_version", NavigatorOutput.STRUCT_VERSION),
                entry("RgnNavigatorOutput.state", NavigatorOutput.STATE),
                entry("RgnNavigatorOutput.reserved", NavigatorOutput.RESERVED),
                entry("RgnNavigatorOutput.request", NavigatorOutput.REQUEST),
                entry("RgnNavigatorOutput.movement", NavigatorOutput.MOVEMENT),
                entry("RgnNavigatorOutput.destination", NavigatorOutput.DESTINATION),
                entry("RgnNavigatorOutput.reserved2", NavigatorOutput.RESERVED2),
                entry("RgnNavigatorOutput.destinations_remaining", NavigatorOutput.DESTINATIONS_REMAINING),
                entry("RgnNavigatorOutput.replan_count", NavigatorOutput.REPLAN_COUNT),
                entry("RgnNavigationMoveEvent.size", NavigationMoveEvent.SIZE),
                entry("RgnNavigationMoveEvent.type", NavigationMoveEvent.TYPE),
                entry("RgnNavigationMoveEvent.path_status", NavigationMoveEvent.PATH_STATUS),
                entry("RgnNavigationMoveEvent.request", NavigationMoveEvent.REQUEST),
                entry("RgnNavigationMoveEvent.destination", NavigationMoveEvent.DESTINATION),
                entry("RgnNavigationMoveEvent.reserved", NavigationMoveEvent.RESERVED),
                entry("RgnNativeApi.navigator_create", Api.NAVIGATOR_CREATE),
                entry("RgnNativeApi.navigator_destroy", Api.NAVIGATOR_DESTROY),
                entry("RgnNativeApi.navigator_request", Api.NAVIGATOR_REQUEST),
                entry("RgnNativeApi.navigator_update_target", Api.NAVIGATOR_UPDATE_TARGET),
                entry("RgnNativeApi.navigator_append_destination", Api.NAVIGATOR_APPEND_DESTINATION),
                entry("RgnNativeApi.navigator_look_target", Api.NAVIGATOR_LOOK_TARGET),
                entry("RgnNativeApi.navigator_stop", Api.NAVIGATOR_STOP),
                entry("RgnNativeApi.navigator_cancel", Api.NAVIGATOR_CANCEL),
                entry("RgnNativeApi.navigator_reset", Api.NAVIGATOR_RESET),
                entry("RgnNativeApi.navigator_update", Api.NAVIGATOR_UPDATE),
                entry("RgnNativeApi.navigator_info", Api.NAVIGATOR_INFO),
                entry("RgnNativeApi.navigator_drain_events", Api.NAVIGATOR_DRAIN_EVENTS),
                entry("RgnNativeApi.navigator_events_destroy", Api.NAVIGATOR_EVENTS_DESTROY),
                entry("RgnNativeApi.navigator_events_count", Api.NAVIGATOR_EVENTS_COUNT),
                entry("RgnNativeApi.navigator_event", Api.NAVIGATOR_EVENT),
                entry("RgnNativeApi.navigator_event_message", Api.NAVIGATOR_EVENT_MESSAGE),
                entry("RgnRetainedConstraintSettings.size", RetainedConstraintSettings.SIZE),
                entry("RgnRetainedConstraintSettings.struct_size", RetainedConstraintSettings.STRUCT_SIZE),
                entry("RgnRetainedConstraintSettings.struct_version", RetainedConstraintSettings.STRUCT_VERSION),
                entry("RgnRetainedConstraintSettings.callbacks", RetainedConstraintSettings.CALLBACKS),
                entry("RgnRetainedConstraintSettings.user_data", RetainedConstraintSettings.USER_DATA),
                entry("RgnRetainedConstraintSettings.retain", RetainedConstraintSettings.RETAIN),
                entry("RgnRetainedConstraintSettings.release", RetainedConstraintSettings.RELEASE),
                entry("RgnNativeApi.inspection_create", Api.INSPECTION_CREATE),
                entry("RgnNativeApi.constraint_create", Api.CONSTRAINT_CREATE),
                entry("RgnNativeApi.constraint_retain", Api.CONSTRAINT_RETAIN),
                entry("RgnSegmentEvaluation.size", SegmentEvaluation.SIZE),
                entry("RgnSegmentEvaluation.struct_size", SegmentEvaluation.STRUCT_SIZE),
                entry("RgnSegmentEvaluation.struct_version", SegmentEvaluation.STRUCT_VERSION),
                entry("RgnSegmentEvaluation.valid", SegmentEvaluation.VALID),
                entry("RgnSegmentEvaluation.cost", SegmentEvaluation.COST),
                entry("RgnSegmentEvaluation.minimum_clearance", SegmentEvaluation.MINIMUM_CLEARANCE),
                entry("RgnSegmentEvaluation.reserved", SegmentEvaluation.RESERVED),
                entry("RgnSegmentEvaluation.validation_samples", SegmentEvaluation.VALIDATION_SAMPLES),
                entry("RgnPathValidation.size", PathValidation.SIZE),
                entry("RgnPathValidation.struct_size", PathValidation.STRUCT_SIZE),
                entry("RgnPathValidation.struct_version", PathValidation.STRUCT_VERSION),
                entry("RgnPathValidation.valid", PathValidation.VALID),
                entry("RgnPathValidation.reserved", PathValidation.RESERVED),
                entry("RgnPathValidation.validation_samples", PathValidation.VALIDATION_SAMPLES),
                entry("RgnNativeApi.spatial_evaluate_segment", Api.SPATIAL_EVALUATE_SEGMENT),
                entry("RgnNativeApi.spatial_validate_path", Api.SPATIAL_VALIDATE_PATH),
                entry("RgnNativeApi.spatial_process_path", Api.SPATIAL_PROCESS_PATH),
                entry("RgnNativeApi.batch_create", Api.BATCH_CREATE),
                entry("RgnNativeApi.batch_add", Api.BATCH_ADD),
                entry("RgnNativeApi.batch_execute", Api.BATCH_EXECUTE),
                entry("RgnNativeApi.batch_cancel", Api.BATCH_CANCEL),
                entry("RgnNativeApi.batch_count", Api.BATCH_COUNT),
                entry("RgnNativeApi.batch_result", Api.BATCH_RESULT),
                entry("RgnNativeApi.batch_destroy", Api.BATCH_DESTROY),
                entry("RgnNativeApi.ground_capture_provider", Api.GROUND_CAPTURE_PROVIDER),
                entry("RgnPathBatchSettings.size", PathBatchSettings.SIZE),
                entry("RgnCongestionSettings.size", CongestionSettings.SIZE),
                entry("RgnCongestionSettings.struct_size", CongestionSettings.STRUCT_SIZE),
                entry("RgnCongestionSettings.struct_version", CongestionSettings.STRUCT_VERSION),
                entry("RgnCongestionSettings.maximum_observations", CongestionSettings.MAXIMUM_OBSERVATIONS),
                entry("RgnCongestionSettings.half_life_seconds", CongestionSettings.HALF_LIFE_SECONDS),
                entry("RgnCongestionSettings.expiry_seconds", CongestionSettings.EXPIRY_SECONDS),
                entry("RgnCongestionSettings.blend_factor", CongestionSettings.BLEND_FACTOR),
                entry("RgnCongestionSettings.deadband", CongestionSettings.DEADBAND),
                entry("RgnCongestionSettings.maximum_penalty", CongestionSettings.MAXIMUM_PENALTY),
                entry("RgnCongestionSettings.scope", CongestionSettings.SCOPE),
                entry("RgnReservationSettings.size", ReservationSettings.SIZE),
                entry("RgnReservationSettings.delay_step_seconds", ReservationSettings.DELAY_STEP_SECONDS),
                entry("RgnReservationSettings.maximum_delay_steps", ReservationSettings.MAXIMUM_DELAY_STEPS),
                entry("RgnNativeApi.reservations_schedule", Api.RESERVATIONS_SCHEDULE),
                entry("RgnReservationSettings.struct_size", ReservationSettings.STRUCT_SIZE),
                entry("RgnReservationSettings.struct_version", ReservationSettings.STRUCT_VERSION),
                entry("RgnReservationSettings.maximum_agents", ReservationSettings.MAXIMUM_AGENTS),
                entry("RgnReservationSettings.maximum_points", ReservationSettings.MAXIMUM_POINTS),
                entry("RgnTimedPoint.size", TimedPoint.SIZE),
                entry("RgnTimedPoint.position", TimedPoint.POSITION),
                entry("RgnTimedPoint.reserved", TimedPoint.RESERVED),
                entry("RgnTimedPoint.seconds", TimedPoint.SECONDS),
                entry("RgnCongestionObservation.size", CongestionObservation.SIZE),
                entry("RgnCongestionObservation.id", CongestionObservation.ID),
                entry("RgnCongestionObservation.bounds", CongestionObservation.BOUNDS),
                entry("RgnCongestionObservation.pressure", CongestionObservation.PRESSURE),
                entry("RgnCongestionObservation.reserved", CongestionObservation.RESERVED),
                entry("RgnCongestionObservation.seconds", CongestionObservation.SECONDS),
                entry("RgnReservationConflict.size", ReservationConflict.SIZE),
                entry("RgnReservationConflict.struct_size", ReservationConflict.STRUCT_SIZE),
                entry("RgnReservationConflict.struct_version", ReservationConflict.STRUCT_VERSION),
                entry("RgnReservationConflict.status", ReservationConflict.STATUS),
                entry("RgnReservationConflict.reserved", ReservationConflict.RESERVED),
                entry("RgnReservationConflict.other_agent", ReservationConflict.OTHER_AGENT),
                entry("RgnReservationConflict.seconds", ReservationConflict.SECONDS),
                entry("RgnReservationInfo.size", ReservationInfo.SIZE),
                entry("RgnReservationInfo.struct_size", ReservationInfo.STRUCT_SIZE),
                entry("RgnReservationInfo.struct_version", ReservationInfo.STRUCT_VERSION),
                entry("RgnReservationInfo.revision", ReservationInfo.REVISION),
                entry("RgnReservationInfo.seconds", ReservationInfo.SECONDS),
                entry("RgnReservationInfo.agents", ReservationInfo.AGENTS),
                entry("RgnReservationInfo.points", ReservationInfo.POINTS),
                entry("RgnNativeApi.congestion_create", Api.CONGESTION_CREATE),
                entry("RgnNativeApi.congestion_destroy", Api.CONGESTION_DESTROY),
                entry("RgnNativeApi.congestion_advance", Api.CONGESTION_ADVANCE),
                entry("RgnNativeApi.congestion_observe", Api.CONGESTION_OBSERVE),
                entry("RgnNativeApi.congestion_capture", Api.CONGESTION_CAPTURE),
                entry("RgnNativeApi.congestion_observations", Api.CONGESTION_OBSERVATIONS),
                entry("RgnNativeApi.reservations_create", Api.RESERVATIONS_CREATE),
                entry("RgnNativeApi.reservations_destroy", Api.RESERVATIONS_DESTROY),
                entry("RgnNativeApi.reservations_advance", Api.RESERVATIONS_ADVANCE),
                entry("RgnNativeApi.reservations_release", Api.RESERVATIONS_RELEASE),
                entry("RgnNativeApi.reservations_check", Api.RESERVATIONS_CHECK),
                entry("RgnNativeApi.reservations_reserve", Api.RESERVATIONS_RESERVE),
                entry("RgnNativeApi.reservations_info", Api.RESERVATIONS_INFO),
                entry("RgnPathBatchSettings.maximum_queries", PathBatchSettings.MAXIMUM_QUERIES),
                entry("RgnPathBatchSettings.maximum_result_bytes", PathBatchSettings.MAXIMUM_RESULT_BYTES),
                entry("RgnPathBatchSettings.worker_count", PathBatchSettings.WORKER_COUNT),
                entry("RgnSemanticArea.size", SemanticArea.SIZE),
                entry("RgnSemanticArea.struct_size", SemanticArea.STRUCT_SIZE),
                entry("RgnSemanticArea.struct_version", SemanticArea.STRUCT_VERSION),
                entry("RgnSemanticArea.id", SemanticArea.ID),
                entry("RgnSemanticArea.bounds", SemanticArea.BOUNDS),
                entry("RgnSemanticArea.action", SemanticArea.ACTION),
                entry("RgnSemanticArea.user_data", SemanticArea.USER_DATA),
                entry("RgnSemanticArea.semantic", SemanticArea.SEMANTIC),
                entry("RgnSemanticArea.traversal_cost_multiplier", SemanticArea.TRAVERSAL_COST_MULTIPLIER),
                entry("RgnSemanticArea.priority", SemanticArea.PRIORITY),
                entry("RgnSemanticArea.blocked", SemanticArea.BLOCKED),
                entry("RgnSemanticAnnotation.size", SemanticAnnotation.SIZE),
                entry("RgnSemanticAnnotation.path_point_index", SemanticAnnotation.PATH_POINT_INDEX),
                entry("RgnSemanticAnnotation.area", SemanticAnnotation.AREA),
                entry("RgnSemanticPolicySettings.size", SemanticPolicySettings.SIZE),
                entry("RgnSemanticPolicySettings.struct_size", SemanticPolicySettings.STRUCT_SIZE),
                entry("RgnSemanticPolicySettings.struct_version", SemanticPolicySettings.STRUCT_VERSION),
                entry(
                        "RgnSemanticPolicySettings.allowed_semantics_mask",
                        SemanticPolicySettings.ALLOWED_SEMANTICS_MASK),
                entry("RgnSemanticPolicySettings.allow_blocked_areas", SemanticPolicySettings.ALLOW_BLOCKED_AREAS),
                entry("RgnNativeApi.semantic_create", Api.SEMANTIC_CREATE),
                entry("RgnNativeApi.semantic_destroy", Api.SEMANTIC_DESTROY),
                entry("RgnNativeApi.semantic_put", Api.SEMANTIC_PUT),
                entry("RgnNativeApi.semantic_remove", Api.SEMANTIC_REMOVE),
                entry("RgnNativeApi.semantic_clear", Api.SEMANTIC_CLEAR),
                entry("RgnNativeApi.semantic_revision", Api.SEMANTIC_REVISION),
                entry("RgnNativeApi.semantic_snapshot", Api.SEMANTIC_SNAPSHOT),
                entry("RgnNativeApi.semantic_snapshot_destroy", Api.SEMANTIC_SNAPSHOT_DESTROY),
                entry("RgnNativeApi.semantic_snapshot_info", Api.SEMANTIC_SNAPSHOT_INFO),
                entry("RgnNativeApi.semantic_snapshot_area", Api.SEMANTIC_SNAPSHOT_AREA),
                entry("RgnNativeApi.semantic_snapshot_find", Api.SEMANTIC_SNAPSHOT_FIND),
                entry("RgnNativeApi.semantic_snapshot_resolve", Api.SEMANTIC_SNAPSHOT_RESOLVE),
                entry("RgnNativeApi.semantic_snapshot_annotate", Api.SEMANTIC_SNAPSHOT_ANNOTATE),
                entry("RgnNativeApi.semantic_snapshot_policy", Api.SEMANTIC_SNAPSHOT_POLICY),
                entry("RgnReplanSettings.size", ReplanSettings.SIZE),
                entry("RgnReplanSettings.struct_size", ReplanSettings.STRUCT_SIZE),
                entry("RgnReplanSettings.struct_version", ReplanSettings.STRUCT_VERSION),
                entry("RgnReplanSettings.maximum_validated_segments", ReplanSettings.MAXIMUM_VALIDATED_SEGMENTS),
                entry("RgnReplanSettings.maximum_repair_candidates", ReplanSettings.MAXIMUM_REPAIR_CANDIDATES),
                entry("RgnReplanSettings.enable_partial_replan", ReplanSettings.ENABLE_PARTIAL_REPLAN),
                entry("RgnReplanSettings.reserved", ReplanSettings.RESERVED),
                entry("RgnReplanInfo.size", ReplanInfo.SIZE),
                entry("RgnReplanInfo.struct_size", ReplanInfo.STRUCT_SIZE),
                entry("RgnReplanInfo.struct_version", ReplanInfo.STRUCT_VERSION),
                entry("RgnReplanInfo.level", ReplanInfo.LEVEL),
                entry("RgnReplanInfo.status", ReplanInfo.STATUS),
                entry("RgnReplanInfo.rejoin_point_index", ReplanInfo.REJOIN_POINT_INDEX),
                entry("RgnReplanInfo.validated_segments", ReplanInfo.VALIDATED_SEGMENTS),
                entry("RgnReplanInfo.repair_candidates_evaluated", ReplanInfo.REPAIR_CANDIDATES_EVALUATED),
                entry("RgnReplanInfo.reused_path_points", ReplanInfo.REUSED_PATH_POINTS),
                entry("RgnReplanInfo.searched_nodes", ReplanInfo.SEARCHED_NODES),
                entry("RgnReplanInfo.has_path", ReplanInfo.HAS_PATH),
                entry("RgnReplanInfo.reserved", ReplanInfo.RESERVED),
                entry("RgnNativeApi.provider_info", Api.PROVIDER_INFO),
                entry("RgnNativeApi.provider_query_capabilities", Api.PROVIDER_QUERY_CAPABILITIES),
                entry("RgnNativeApi.provider_inspect", Api.PROVIDER_INSPECT),
                entry("RgnNativeApi.provider_capture_constraint", Api.PROVIDER_CAPTURE_CONSTRAINT),
                entry("RgnNativeApi.constraint_destroy", Api.CONSTRAINT_DESTROY),
                entry("RgnNativeApi.constraint_stamp", Api.CONSTRAINT_STAMP),
                entry("RgnNativeApi.constraint_contains", Api.CONSTRAINT_CONTAINS),
                entry("RgnNativeApi.constraint_permits_segment", Api.CONSTRAINT_PERMITS_SEGMENT),
                entry("RgnNativeApi.constraint_preferred_room", Api.CONSTRAINT_PREFERRED_ROOM),
                entry("RgnNativeApi.provider_estimate", Api.PROVIDER_ESTIMATE),
                entry("RgnNativeApi.estimate_destroy", Api.ESTIMATE_DESTROY),
                entry("RgnNativeApi.estimate_info", Api.ESTIMATE_INFO),
                entry("RgnNativeApi.estimate_path", Api.ESTIMATE_PATH),
                entry("RgnNativeApi.estimate_message", Api.ESTIMATE_MESSAGE),
                entry("RgnProviderInfo.size", ProviderInfo.SIZE),
                entry("RgnProviderInfo.struct_size", ProviderInfo.STRUCT_SIZE),
                entry("RgnProviderInfo.struct_version", ProviderInfo.STRUCT_VERSION),
                entry("RgnProviderInfo.domain", ProviderInfo.DOMAIN),
                entry("RgnProviderInfo.bounds", ProviderInfo.BOUNDS),
                entry("RgnProviderInfo.revision", ProviderInfo.REVISION),
                entry("RgnProviderInfo.query_revision", ProviderInfo.QUERY_REVISION),
                entry("RgnProviderInfo.valid", ProviderInfo.VALID),
                entry("RgnProviderInfo.has_query_revision", ProviderInfo.HAS_QUERY_REVISION),
                entry("RgnEstimateInfo.size", EstimateInfo.SIZE),
                entry("RgnEstimateInfo.struct_size", EstimateInfo.STRUCT_SIZE),
                entry("RgnEstimateInfo.struct_version", EstimateInfo.STRUCT_VERSION),
                entry("RgnEstimateInfo.status", EstimateInfo.STATUS),
                entry("RgnEstimateInfo.cost", EstimateInfo.COST),
                entry("RgnEstimateInfo.endpoint", EstimateInfo.ENDPOINT),
                entry("RgnEstimateInfo.endpoint_projection_tolerance", EstimateInfo.ENDPOINT_PROJECTION_TOLERANCE),
                entry("RgnEstimateInfo.has_path", EstimateInfo.HAS_PATH),
                entry("RgnEstimateInfo.reserved", EstimateInfo.RESERVED),
                entry("RgnNativeApi.retained_budget_create", Api.RETAINED_BUDGET_CREATE),
                entry("RgnNativeApi.retained_budget_destroy", Api.RETAINED_BUDGET_DESTROY),
                entry("RgnNativeApi.retained_budget_info", Api.RETAINED_BUDGET_INFO),
                entry("RgnNativeApi.occlusion_create", Api.OCCLUSION_CREATE),
                entry("RgnNativeApi.occlusion_destroy", Api.OCCLUSION_DESTROY),
                entry("RgnNativeApi.occlusion_update", Api.OCCLUSION_UPDATE),
                entry("RgnNativeApi.occlusion_update_shape", Api.OCCLUSION_UPDATE_SHAPE),
                entry("RgnNativeApi.occlusion_clear", Api.OCCLUSION_CLEAR),
                entry("RgnNativeApi.occlusion_info", Api.OCCLUSION_INFO),
                entry("RgnNativeApi.occlusion_copy_voxels", Api.OCCLUSION_COPY_VOXELS),
                entry("RgnRetainedBudgetInfo.size", RetainedBudgetInfo.SIZE),
                entry("RgnRetainedBudgetInfo.struct_size", RetainedBudgetInfo.STRUCT_SIZE),
                entry("RgnRetainedBudgetInfo.struct_version", RetainedBudgetInfo.STRUCT_VERSION),
                entry("RgnRetainedBudgetInfo.maximum_bytes", RetainedBudgetInfo.MAXIMUM_BYTES),
                entry("RgnRetainedBudgetInfo.used_bytes", RetainedBudgetInfo.USED_BYTES),
                entry("RgnOcclusionInfo.size", OcclusionInfo.SIZE),
                entry("RgnOcclusionInfo.struct_size", OcclusionInfo.STRUCT_SIZE),
                entry("RgnOcclusionInfo.struct_version", OcclusionInfo.STRUCT_VERSION),
                entry("RgnOcclusionInfo.volume_id", OcclusionInfo.VOLUME_ID),
                entry("RgnOcclusionInfo.voxel_count", OcclusionInfo.VOXEL_COUNT),
                entry("RgnNativeApi.modifiers_create", Api.MODIFIERS_CREATE),
                entry("RgnNativeApi.modifiers_destroy", Api.MODIFIERS_DESTROY),
                entry("RgnNativeApi.modifiers_add", Api.MODIFIERS_ADD),
                entry("RgnNativeApi.modifiers_update", Api.MODIFIERS_UPDATE),
                entry("RgnNativeApi.modifiers_remove", Api.MODIFIERS_REMOVE),
                entry("RgnNativeApi.modifiers_clear", Api.MODIFIERS_CLEAR),
                entry("RgnNativeApi.modifiers_revision", Api.MODIFIERS_REVISION),
                entry("RgnNativeApi.modifiers_path_affected", Api.MODIFIERS_PATH_AFFECTED),
                entry("RgnNativeApi.modifiers_snapshot", Api.MODIFIERS_SNAPSHOT),
                entry("RgnNativeApi.modifier_snapshot_destroy", Api.MODIFIER_SNAPSHOT_DESTROY),
                entry("RgnNativeApi.modifier_snapshot_info", Api.MODIFIER_SNAPSHOT_INFO),
                entry("RgnNativeApi.modifier_snapshot_volume", Api.MODIFIER_SNAPSHOT_VOLUME),
                entry("RgnNativeApi.modifier_snapshot_sample", Api.MODIFIER_SNAPSHOT_SAMPLE),
                entry("RgnNativeApi.modifier_snapshot_policy", Api.MODIFIER_SNAPSHOT_POLICY),
                entry("RgnNativeApi.query_policy_retain", Api.QUERY_POLICY_RETAIN),
                entry("RgnNativeApi.query_policy_evaluate", Api.QUERY_POLICY_EVALUATE),
                entry("RgnModifierVolume.size", ModifierVolume.SIZE),
                entry("RgnModifierVolume.struct_size", ModifierVolume.STRUCT_SIZE),
                entry("RgnModifierVolume.struct_version", ModifierVolume.STRUCT_VERSION),
                entry("RgnModifierVolume.id", ModifierVolume.ID),
                entry("RgnModifierVolume.bounds", ModifierVolume.BOUNDS),
                entry("RgnModifierVolume.cost_multiplier", ModifierVolume.COST_MULTIPLIER),
                entry("RgnModifierVolume.usage_flags", ModifierVolume.USAGE_FLAGS),
                entry("RgnModifierVolume.enabled", ModifierVolume.ENABLED),
                entry("RgnModifierVolume.reserved", ModifierVolume.RESERVED),
                entry("RgnUsagePolicy.size", UsagePolicy.SIZE),
                entry("RgnUsagePolicy.struct_size", UsagePolicy.STRUCT_SIZE),
                entry("RgnUsagePolicy.struct_version", UsagePolicy.STRUCT_VERSION),
                entry("RgnUsagePolicy.allowed", UsagePolicy.ALLOWED),
                entry("RgnUsagePolicy.required", UsagePolicy.REQUIRED),
                entry("RgnUsagePolicy.blocked", UsagePolicy.BLOCKED),
                entry("RgnModifierSnapshotInfo.size", ModifierSnapshotInfo.SIZE),
                entry("RgnModifierSnapshotInfo.struct_size", ModifierSnapshotInfo.STRUCT_SIZE),
                entry("RgnModifierSnapshotInfo.struct_version", ModifierSnapshotInfo.STRUCT_VERSION),
                entry("RgnModifierSnapshotInfo.revision", ModifierSnapshotInfo.REVISION),
                entry("RgnModifierSnapshotInfo.count", ModifierSnapshotInfo.COUNT),
                entry("RgnNativeApi.resolution_create", Api.RESOLUTION_CREATE),
                entry("RgnNativeApi.resolution_destroy", Api.RESOLUTION_DESTROY),
                entry("RgnNativeApi.resolution_build", Api.RESOLUTION_BUILD),
                entry("RgnNativeApi.resolution_find_path", Api.RESOLUTION_FIND_PATH),
                entry("RgnNativeApi.resolution_clear", Api.RESOLUTION_CLEAR),
                entry("RgnNativeApi.resolution_info", Api.RESOLUTION_INFO),
                entry("RgnNativeApi.resolution_region", Api.RESOLUTION_REGION),
                entry("RgnNativeApi.resolution_provider", Api.RESOLUTION_PROVIDER),
                entry("RgnNativeApi.resolution_provider_at", Api.RESOLUTION_PROVIDER_AT),
                entry("RgnResolutionSettings.size", ResolutionSettings.SIZE),
                entry("RgnResolutionSettings.struct_size", ResolutionSettings.STRUCT_SIZE),
                entry("RgnResolutionSettings.struct_version", ResolutionSettings.STRUCT_VERSION),
                entry("RgnResolutionSettings.maximum_regions", ResolutionSettings.MAXIMUM_REGIONS),
                entry("RgnResolutionSettings.maximum_connection_gap", ResolutionSettings.MAXIMUM_CONNECTION_GAP),
                entry("RgnResolutionSettings.reject_overlaps", ResolutionSettings.REJECT_OVERLAPS),
                entry("RgnResolutionRegion.size", ResolutionRegion.SIZE),
                entry("RgnResolutionRegion.struct_size", ResolutionRegion.STRUCT_SIZE),
                entry("RgnResolutionRegion.struct_version", ResolutionRegion.STRUCT_VERSION),
                entry("RgnResolutionRegion.volume", ResolutionRegion.VOLUME),
                entry("RgnResolutionRegion.name", ResolutionRegion.NAME),
                entry("RgnResolutionRegion.name_length", ResolutionRegion.NAME_LENGTH),
                entry("RgnResolutionBuildResult.size", ResolutionBuildResult.SIZE),
                entry("RgnResolutionBuildResult.struct_size", ResolutionBuildResult.STRUCT_SIZE),
                entry("RgnResolutionBuildResult.struct_version", ResolutionBuildResult.STRUCT_VERSION),
                entry("RgnResolutionBuildResult.status", ResolutionBuildResult.STATUS),
                entry("RgnResolutionBuildResult.reserved", ResolutionBuildResult.RESERVED),
                entry("RgnResolutionBuildResult.built_regions", ResolutionBuildResult.BUILT_REGIONS),
                entry("RgnResolutionBuildResult.message", ResolutionBuildResult.MESSAGE),
                entry("RgnResolutionInfo.size", ResolutionInfo.SIZE),
                entry("RgnResolutionInfo.struct_size", ResolutionInfo.STRUCT_SIZE),
                entry("RgnResolutionInfo.struct_version", ResolutionInfo.STRUCT_VERSION),
                entry("RgnResolutionInfo.region_count", ResolutionInfo.REGION_COUNT),
                entry("RgnResolutionInfo.generation", ResolutionInfo.GENERATION),
                entry("RgnNavigationTransitionGenerationSettings.size", TransitionGenerationSettings.SIZE),
                entry(
                        "RgnNavigationTransitionGenerationSettings.struct_size",
                        TransitionGenerationSettings.STRUCT_SIZE),
                entry(
                        "RgnNavigationTransitionGenerationSettings.struct_version",
                        TransitionGenerationSettings.STRUCT_VERSION),
                entry(
                        "RgnNavigationTransitionGenerationSettings.maximum_gap",
                        TransitionGenerationSettings.MAXIMUM_GAP),
                entry(
                        "RgnNavigationTransitionGenerationSettings.endpoint_inset",
                        TransitionGenerationSettings.ENDPOINT_INSET),
                entry(
                        "RgnNavigationTransitionGenerationSettings.base_traversal_cost",
                        TransitionGenerationSettings.BASE_TRAVERSAL_COST),
                entry(
                        "RgnNavigationTransitionGenerationSettings.cost_per_unit",
                        TransitionGenerationSettings.COST_PER_UNIT),
                entry(
                        "RgnNavigationTransitionGenerationSettings.maximum_provider_pairs",
                        TransitionGenerationSettings.MAXIMUM_PROVIDER_PAIRS),
                entry(
                        "RgnNavigationTransitionGenerationSettings.maximum_generated_transitions",
                        TransitionGenerationSettings.MAXIMUM_GENERATED_TRANSITIONS),
                entry("RgnNavigationTransitionGenerationSettings.action", TransitionGenerationSettings.ACTION),
                entry(
                        "RgnNavigationTransitionGenerationSettings.bidirectional",
                        TransitionGenerationSettings.BIDIRECTIONAL),
                entry(
                        "RgnNavigationTransitionGenerationSettings.validate_endpoints",
                        TransitionGenerationSettings.VALIDATE_ENDPOINTS),
                entry(
                        "RgnNavigationTransitionGenerationSettings.require_matching_domains",
                        TransitionGenerationSettings.REQUIRE_MATCHING_DOMAINS),
                entry("RgnNavigationTransitionGenerationSettings.reserved", TransitionGenerationSettings.RESERVED),
                entry("RgnSurfaceStreamingSettings.size", SurfaceStreamingSettings.SIZE),
                entry("RgnSurfaceStreamingSettings.struct_size", SurfaceStreamingSettings.STRUCT_SIZE),
                entry("RgnSurfaceStreamingSettings.struct_version", SurfaceStreamingSettings.STRUCT_VERSION),
                entry(
                        "RgnSurfaceStreamingSettings.maximum_loaded_tiles",
                        SurfaceStreamingSettings.MAXIMUM_LOADED_TILES),
                entry("RgnSurfaceStreamingSettings.memory_budget_bytes", SurfaceStreamingSettings.MEMORY_BUDGET_BYTES),
                entry("RgnSurfaceStreamingSettings.transitions", SurfaceStreamingSettings.TRANSITIONS),
                entry("RgnSurfaceTileSettings.size", SurfaceTileSettings.SIZE),
                entry("RgnSurfaceTileSettings.struct_size", SurfaceTileSettings.STRUCT_SIZE),
                entry("RgnSurfaceTileSettings.struct_version", SurfaceTileSettings.STRUCT_VERSION),
                entry("RgnSurfaceTileSettings.id", SurfaceTileSettings.ID),
                entry("RgnSurfaceTileSettings.bounds", SurfaceTileSettings.BOUNDS),
                entry("RgnSurfaceTileSettings.estimated_bytes", SurfaceTileSettings.ESTIMATED_BYTES),
                entry("RgnSurfaceTileSettings.build", SurfaceTileSettings.BUILD),
                entry("RgnSurfaceTileSettings.user_data", SurfaceTileSettings.USER_DATA),
                entry("RgnSurfaceTileSettings.load", SurfaceTileSettings.LOAD),
                entry("RgnSurfaceTileSettings.retain", SurfaceTileSettings.RETAIN),
                entry("RgnSurfaceTileSettings.release", SurfaceTileSettings.RELEASE),
                entry("RgnSurfaceStreamingStats.size", SurfaceStreamingStats.SIZE),
                entry("RgnSurfaceStreamingStats.struct_size", SurfaceStreamingStats.STRUCT_SIZE),
                entry("RgnSurfaceStreamingStats.struct_version", SurfaceStreamingStats.STRUCT_VERSION),
                entry("RgnSurfaceStreamingStats.registered_tiles", SurfaceStreamingStats.REGISTERED_TILES),
                entry("RgnSurfaceStreamingStats.loaded_tiles", SurfaceStreamingStats.LOADED_TILES),
                entry("RgnSurfaceStreamingStats.loaded_bytes", SurfaceStreamingStats.LOADED_BYTES),
                entry("RgnSurfaceStreamingStats.load_count", SurfaceStreamingStats.LOAD_COUNT),
                entry("RgnSurfaceStreamingStats.unload_count", SurfaceStreamingStats.UNLOAD_COUNT),
                entry("RgnSurfaceStreamingStats.rebuild_count", SurfaceStreamingStats.REBUILD_COUNT),
                entry("RgnSurfaceStreamingStats.failed_build_count", SurfaceStreamingStats.FAILED_BUILD_COUNT),
                entry("RgnSurfaceProjection.size", SurfaceProjection.SIZE),
                entry("RgnSurfaceProjection.struct_size", SurfaceProjection.STRUCT_SIZE),
                entry("RgnSurfaceProjection.struct_version", SurfaceProjection.STRUCT_VERSION),
                entry("RgnSurfaceProjection.patch", SurfaceProjection.PATCH),
                entry("RgnSurfaceProjection.position", SurfaceProjection.POSITION),
                entry("RgnSurfaceProjection.normal", SurfaceProjection.NORMAL),
                entry("RgnSurfaceProjection.distance", SurfaceProjection.DISTANCE),
                entry("RgnSurfaceProjection.found", SurfaceProjection.FOUND),
                entry("RgnNativeApi.streaming_route", Api.STREAMING_ROUTE),
                entry("RgnNativeApi.connectivity_create", Api.CONNECTIVITY_CREATE),
                entry("RgnNativeApi.connectivity_destroy", Api.CONNECTIVITY_DESTROY),
                entry("RgnNativeApi.connectivity_rebuild", Api.CONNECTIVITY_REBUILD),
                entry("RgnNativeApi.connectivity_clear", Api.CONNECTIVITY_CLEAR),
                entry("RgnNativeApi.connectivity_get_info", Api.CONNECTIVITY_GET_INFO),
                entry("RgnNativeApi.connectivity_copy_nodes", Api.CONNECTIVITY_COPY_NODES),
                entry("RgnNativeApi.connectivity_copy_portals", Api.CONNECTIVITY_COPY_PORTALS),
                entry("RgnNativeApi.connectivity_route_nodes", Api.CONNECTIVITY_ROUTE_NODES),
                entry("RgnNativeApi.connectivity_route_points", Api.CONNECTIVITY_ROUTE_POINTS),
                entry("RgnNativeApi.coarse_route_destroy", Api.COARSE_ROUTE_DESTROY),
                entry("RgnNativeApi.coarse_route_get_info", Api.COARSE_ROUTE_GET_INFO),
                entry("RgnNativeApi.coarse_route_copy_nodes", Api.COARSE_ROUTE_COPY_NODES),
                entry("RgnNativeApi.coarse_route_copy_portals", Api.COARSE_ROUTE_COPY_PORTALS),
                entry("RgnNavigationTopologyNode.size", TopologyNode.SIZE),
                entry("RgnNavigationTopologyNode.id", TopologyNode.ID),
                entry("RgnNavigationTopologyNode.bounds", TopologyNode.BOUNDS),
                entry("RgnNavigationTopologyPortal.size", TopologyPortal.SIZE),
                entry("RgnNavigationTopologyPortal.to", TopologyPortal.TO),
                entry("RgnNavigationTopologyPortal.exit", TopologyPortal.EXIT),
                entry("RgnNavigationTopologyPortal.entry", TopologyPortal.ENTRY),
                entry("RgnNavigationTopologyPortal.traversal_cost", TopologyPortal.TRAVERSAL_COST),
                entry("RgnNavigationTopologyPortal.reserved", TopologyPortal.RESERVED),
                entry("RgnNavigationTopologyPortal.user_data", TopologyPortal.USER_DATA),
                entry("RgnNavigationTopologyPortal.from", TopologyPortal.FROM),
                entry("RgnNavigationConnectivityInput.size", ConnectivityInput.SIZE),
                entry("RgnNavigationConnectivityInput.struct_size", ConnectivityInput.STRUCT_SIZE),
                entry("RgnNavigationConnectivityInput.struct_version", ConnectivityInput.STRUCT_VERSION),
                entry(
                        "RgnNavigationConnectivityInput.maximum_connection_gap",
                        ConnectivityInput.MAXIMUM_CONNECTION_GAP),
                entry("RgnNavigationConnectivityInput.mode", ConnectivityInput.MODE),
                entry("RgnNavigationConnectivityInput.node_count", ConnectivityInput.NODE_COUNT),
                entry("RgnNavigationConnectivityInput.nodes", ConnectivityInput.NODES),
                entry("RgnNavigationConnectivityInput.portal_count", ConnectivityInput.PORTAL_COUNT),
                entry("RgnNavigationConnectivityInput.portals", ConnectivityInput.PORTALS),
                entry("RgnNavigationTopologyInfo.size", TopologyInfo.SIZE),
                entry("RgnNavigationTopologyInfo.struct_size", TopologyInfo.STRUCT_SIZE),
                entry("RgnNavigationTopologyInfo.struct_version", TopologyInfo.STRUCT_VERSION),
                entry("RgnNavigationTopologyInfo.node_count", TopologyInfo.NODE_COUNT),
                entry("RgnNavigationTopologyInfo.portal_count", TopologyInfo.PORTAL_COUNT),
                entry("RgnNavigationTopologyInfo.generation", TopologyInfo.GENERATION),
                entry("RgnNavigationCoarseRouteInfo.size", CoarseRouteInfo.SIZE),
                entry("RgnNavigationCoarseRouteInfo.struct_size", CoarseRouteInfo.STRUCT_SIZE),
                entry("RgnNavigationCoarseRouteInfo.struct_version", CoarseRouteInfo.STRUCT_VERSION),
                entry("RgnNavigationCoarseRouteInfo.node_count", CoarseRouteInfo.NODE_COUNT),
                entry("RgnNavigationCoarseRouteInfo.portal_count", CoarseRouteInfo.PORTAL_COUNT),
                entry("RgnNavigationCoarseRouteInfo.generation", CoarseRouteInfo.GENERATION),
                entry("RgnNavigationCoarseRouteInfo.estimated_cost", CoarseRouteInfo.ESTIMATED_COST),
                entry("RgnNavigationCoarseRouteInfo.reserved", CoarseRouteInfo.RESERVED),
                entry("RgnNativeApi.chunk_read", Api.CHUNK_READ),
                entry("RgnNativeApi.chunk_write", Api.CHUNK_WRITE),
                entry("RgnNativeApi.chunk_get_info", Api.CHUNK_GET_INFO),
                entry("RgnNativeApi.chunk_get_volume", Api.CHUNK_GET_VOLUME),
                entry("RgnNativeApi.chunk_add_volume", Api.CHUNK_ADD_VOLUME),
                entry("RgnNativeApi.chunk_clear_volumes", Api.CHUNK_CLEAR_VOLUMES),
                entry("RgnNativeApi.chunk_set_boundaries", Api.CHUNK_SET_BOUNDARIES),
                entry("RgnNativeApi.chunk_get_boundary", Api.CHUNK_GET_BOUNDARY),
                entry("RgnNativeApi.chunk_replace_occupied", Api.CHUNK_REPLACE_OCCUPIED),
                entry("RgnNativeApi.world_archive_create", Api.WORLD_ARCHIVE_CREATE),
                entry("RgnNativeApi.world_archive_destroy", Api.WORLD_ARCHIVE_DESTROY),
                entry("RgnNativeApi.world_archive_read", Api.WORLD_ARCHIVE_READ),
                entry("RgnNativeApi.world_archive_write", Api.WORLD_ARCHIVE_WRITE),
                entry("RgnNativeApi.world_archive_add_chunk", Api.WORLD_ARCHIVE_ADD_CHUNK),
                entry("RgnNativeApi.world_archive_prepare", Api.WORLD_ARCHIVE_PREPARE),
                entry("RgnNativeApi.world_archive_add_delta", Api.WORLD_ARCHIVE_ADD_DELTA),
                entry("RgnNativeApi.world_archive_apply_deltas", Api.WORLD_ARCHIVE_APPLY_DELTAS),
                entry("RgnNativeApi.world_archive_install", Api.WORLD_ARCHIVE_INSTALL),
                entry("RgnNativeApi.world_archive_clear", Api.WORLD_ARCHIVE_CLEAR),
                entry("RgnNativeApi.world_archive_get_info", Api.WORLD_ARCHIVE_GET_INFO),
                entry("RgnNativeApi.world_archive_get_chunk", Api.WORLD_ARCHIVE_GET_CHUNK),
                entry("RgnNativeApi.world_archive_get_delta", Api.WORLD_ARCHIVE_GET_DELTA),
                entry("RgnNavigationReadStream.size", ReadStream.SIZE),
                entry("RgnNavigationReadStream.struct_size", ReadStream.STRUCT_SIZE),
                entry("RgnNavigationReadStream.struct_version", ReadStream.STRUCT_VERSION),
                entry("RgnNavigationReadStream.user_data", ReadStream.USER_DATA),
                entry("RgnNavigationReadStream.read", ReadStream.READ),
                entry("RgnNavigationReadStream.data", ReadStream.DATA),
                entry("RgnNavigationReadStream.data_size", ReadStream.DATA_SIZE),
                entry("RgnNavigationWriteStream.size", WriteStream.SIZE),
                entry("RgnNavigationWriteStream.struct_size", WriteStream.STRUCT_SIZE),
                entry("RgnNavigationWriteStream.struct_version", WriteStream.STRUCT_VERSION),
                entry("RgnNavigationWriteStream.user_data", WriteStream.USER_DATA),
                entry("RgnNavigationWriteStream.write", WriteStream.WRITE),
                entry("RgnNavigationChunkLimits.size", ChunkLimits.SIZE),
                entry("RgnNavigationChunkLimits.struct_size", ChunkLimits.STRUCT_SIZE),
                entry("RgnNavigationChunkLimits.struct_version", ChunkLimits.STRUCT_VERSION),
                entry("RgnNavigationChunkLimits.maximum_volumes", ChunkLimits.MAXIMUM_VOLUMES),
                entry("RgnNavigationChunkLimits.maximum_boundary_voxels", ChunkLimits.MAXIMUM_BOUNDARY_VOXELS),
                entry("RgnNavigationChunkLimits.maximum_adjacency_entries", ChunkLimits.MAXIMUM_ADJACENCY_ENTRIES),
                entry("RgnNavigationChunkLimits.maximum_voxel_count", ChunkLimits.MAXIMUM_VOXEL_COUNT),
                entry(
                        "RgnNavigationChunkLimits.maximum_occupied_voxel_count",
                        ChunkLimits.MAXIMUM_OCCUPIED_VOXEL_COUNT),
                entry("RgnNavigationWorldArchiveLimits.size", WorldArchiveLimits.SIZE),
                entry("RgnNavigationWorldArchiveLimits.struct_size", WorldArchiveLimits.STRUCT_SIZE),
                entry("RgnNavigationWorldArchiveLimits.struct_version", WorldArchiveLimits.STRUCT_VERSION),
                entry(
                        "RgnNavigationWorldArchiveLimits.maximum_archive_bytes",
                        WorldArchiveLimits.MAXIMUM_ARCHIVE_BYTES),
                entry("RgnNavigationWorldArchiveLimits.maximum_chunks", WorldArchiveLimits.MAXIMUM_CHUNKS),
                entry("RgnNavigationWorldArchiveLimits.maximum_deltas", WorldArchiveLimits.MAXIMUM_DELTAS),
                entry("RgnNavigationWorldArchiveLimits.maximum_delta_voxels", WorldArchiveLimits.MAXIMUM_DELTA_VOXELS),
                entry("RgnNavigationWorldArchiveLimits.chunk_limits", WorldArchiveLimits.CHUNK_LIMITS),
                entry("RgnNavigationChunkBuildSettings.size", ChunkBuildSettings.SIZE),
                entry("RgnNavigationChunkBuildSettings.struct_size", ChunkBuildSettings.STRUCT_SIZE),
                entry("RgnNavigationChunkBuildSettings.struct_version", ChunkBuildSettings.STRUCT_VERSION),
                entry(
                        "RgnNavigationChunkBuildSettings.maximum_connection_gap",
                        ChunkBuildSettings.MAXIMUM_CONNECTION_GAP),
                entry("RgnNavigationChunkBuildSettings.reserved", ChunkBuildSettings.RESERVED),
                entry(
                        "RgnNavigationChunkBuildSettings.maximum_boundary_voxels_per_chunk",
                        ChunkBuildSettings.MAXIMUM_BOUNDARY_VOXELS_PER_CHUNK),
                entry(
                        "RgnNavigationChunkBuildSettings.maximum_neighbours_per_voxel",
                        ChunkBuildSettings.MAXIMUM_NEIGHBOURS_PER_VOXEL),
                entry("RgnNavigationChunkBuildSettings.worker_count", ChunkBuildSettings.WORKER_COUNT),
                entry("RgnNavigationChunkBuildStats.size", ChunkBuildStats.SIZE),
                entry("RgnNavigationChunkBuildStats.struct_size", ChunkBuildStats.STRUCT_SIZE),
                entry("RgnNavigationChunkBuildStats.struct_version", ChunkBuildStats.STRUCT_VERSION),
                entry("RgnNavigationChunkBuildStats.chunks", ChunkBuildStats.CHUNKS),
                entry("RgnNavigationChunkBuildStats.chunks_evaluated", ChunkBuildStats.CHUNKS_EVALUATED),
                entry("RgnNavigationChunkBuildStats.chunks_rebuilt", ChunkBuildStats.CHUNKS_REBUILT),
                entry("RgnNavigationChunkBuildStats.chunks_reused", ChunkBuildStats.CHUNKS_REUSED),
                entry("RgnNavigationChunkBuildStats.volumes", ChunkBuildStats.VOLUMES),
                entry("RgnNavigationChunkBuildStats.boundary_voxels", ChunkBuildStats.BOUNDARY_VOXELS),
                entry("RgnNavigationChunkBuildStats.connections", ChunkBuildStats.CONNECTIONS),
                entry("RgnNavigationChunkBuildStats.spatial_buckets", ChunkBuildStats.SPATIAL_BUCKETS),
                entry("RgnNavigationChunkBuildStats.candidate_pairs_tested", ChunkBuildStats.CANDIDATE_PAIRS_TESTED),
                entry("RgnNavigationChunkBuildStats.workers_used", ChunkBuildStats.WORKERS_USED),
                entry("RgnNavigationChunkUpdateStats.size", ChunkUpdateStats.SIZE),
                entry("RgnNavigationChunkUpdateStats.struct_size", ChunkUpdateStats.STRUCT_SIZE),
                entry("RgnNavigationChunkUpdateStats.struct_version", ChunkUpdateStats.STRUCT_VERSION),
                entry("RgnNavigationChunkUpdateStats.volumes_touched", ChunkUpdateStats.VOLUMES_TOUCHED),
                entry("RgnNavigationChunkUpdateStats.voxels_changed", ChunkUpdateStats.VOXELS_CHANGED),
                entry(
                        "RgnNavigationChunkUpdateStats.hierarchy_nodes_touched",
                        ChunkUpdateStats.HIERARCHY_NODES_TOUCHED),
                entry("RgnNavigationWorldDeltaStats.size", WorldDeltaStats.SIZE),
                entry("RgnNavigationWorldDeltaStats.struct_size", WorldDeltaStats.STRUCT_SIZE),
                entry("RgnNavigationWorldDeltaStats.struct_version", WorldDeltaStats.STRUCT_VERSION),
                entry("RgnNavigationWorldDeltaStats.deltas_applied", WorldDeltaStats.DELTAS_APPLIED),
                entry("RgnNavigationWorldDeltaStats.volumes_touched", WorldDeltaStats.VOLUMES_TOUCHED),
                entry("RgnNavigationWorldDeltaStats.voxels_changed", WorldDeltaStats.VOXELS_CHANGED),
                entry("RgnNavigationWorldDeltaStats.hierarchy_nodes_touched", WorldDeltaStats.HIERARCHY_NODES_TOUCHED),
                entry("RgnNavigationChunkInfo.size", ChunkInfo.SIZE),
                entry("RgnNavigationChunkInfo.struct_size", ChunkInfo.STRUCT_SIZE),
                entry("RgnNavigationChunkInfo.struct_version", ChunkInfo.STRUCT_VERSION),
                entry("RgnNavigationChunkInfo.volume_count", ChunkInfo.VOLUME_COUNT),
                entry("RgnNavigationChunkInfo.boundary_count", ChunkInfo.BOUNDARY_COUNT),
                entry("RgnNavigationChunkInfo.bounds", ChunkInfo.BOUNDS),
                entry("RgnNavigationChunkInfo.has_bounds", ChunkInfo.HAS_BOUNDS),
                entry("RgnNavigationChunkInfo.reserved", ChunkInfo.RESERVED),
                entry("RgnNavigationChunkAdjacentVoxel.size", ChunkAdjacentVoxel.SIZE),
                entry("RgnNavigationChunkAdjacentVoxel.volume", ChunkAdjacentVoxel.VOLUME),
                entry("RgnNavigationChunkAdjacentVoxel.spatial_code", ChunkAdjacentVoxel.SPATIAL_CODE),
                entry("RgnNavigationChunkBoundaryVoxel.size", ChunkBoundaryVoxel.SIZE),
                entry("RgnNavigationChunkBoundaryVoxel.spatial_code", ChunkBoundaryVoxel.SPATIAL_CODE),
                entry("RgnNavigationChunkBoundaryVoxel.volume_index", ChunkBoundaryVoxel.VOLUME_INDEX),
                entry("RgnNavigationChunkBoundaryVoxel.layer", ChunkBoundaryVoxel.LAYER),
                entry("RgnNavigationChunkBoundaryVoxel.boundary_faces", ChunkBoundaryVoxel.BOUNDARY_FACES),
                entry("RgnNavigationChunkBoundaryVoxel.navigable", ChunkBoundaryVoxel.NAVIGABLE),
                entry("RgnNavigationChunkBoundaryVoxel.reserved", ChunkBoundaryVoxel.RESERVED),
                entry("RgnNavigationChunkBoundaryVoxel.adjacency_count", ChunkBoundaryVoxel.ADJACENCY_COUNT),
                entry("RgnNavigationChunkBoundaryVoxel.adjacent", ChunkBoundaryVoxel.ADJACENT),
                entry("RgnNavigationWorldChunkRecord.size", WorldChunkRecord.SIZE),
                entry("RgnNavigationWorldChunkRecord.id", WorldChunkRecord.ID),
                entry("RgnNavigationWorldChunkRecord.estimated_bytes", WorldChunkRecord.ESTIMATED_BYTES),
                entry("RgnNavigationWorldChunkRecord.data", WorldChunkRecord.DATA),
                entry("RgnNavigationWorldDelta.size", WorldDelta.SIZE),
                entry("RgnNavigationWorldDelta.sequence", WorldDelta.SEQUENCE),
                entry("RgnNavigationWorldDelta.chunk", WorldDelta.CHUNK),
                entry("RgnNavigationWorldDelta.bounds", WorldDelta.BOUNDS),
                entry("RgnNavigationWorldDelta.occupied_count", WorldDelta.OCCUPIED_COUNT),
                entry("RgnNavigationWorldDelta.occupied", WorldDelta.OCCUPIED),
                entry("RgnNavigationWorldArchiveInfo.size", WorldArchiveInfo.SIZE),
                entry("RgnNavigationWorldArchiveInfo.struct_size", WorldArchiveInfo.STRUCT_SIZE),
                entry("RgnNavigationWorldArchiveInfo.struct_version", WorldArchiveInfo.STRUCT_VERSION),
                entry("RgnNavigationWorldArchiveInfo.chunk_count", WorldArchiveInfo.CHUNK_COUNT),
                entry("RgnNavigationWorldArchiveInfo.delta_count", WorldArchiveInfo.DELTA_COUNT),
                entry("RgnNativeApi.chunk_create", Api.CHUNK_CREATE),
                entry("RgnNativeApi.chunk_destroy", Api.CHUNK_DESTROY),
                entry("RgnNativeApi.chunk_load_complete", Api.CHUNK_LOAD_COMPLETE),
                entry("RgnNativeApi.streaming_create", Api.STREAMING_CREATE),
                entry("RgnNativeApi.streaming_destroy", Api.STREAMING_DESTROY),
                entry("RgnNativeApi.streaming_register_chunk", Api.STREAMING_REGISTER_CHUNK),
                entry("RgnNativeApi.streaming_unregister_chunk", Api.STREAMING_UNREGISTER_CHUNK),
                entry("RgnNativeApi.streaming_add_invoker", Api.STREAMING_ADD_INVOKER),
                entry("RgnNativeApi.streaming_update_invoker", Api.STREAMING_UPDATE_INVOKER),
                entry("RgnNativeApi.streaming_remove_invoker", Api.STREAMING_REMOVE_INVOKER),
                entry("RgnNativeApi.streaming_update", Api.STREAMING_UPDATE),
                entry("RgnNativeApi.streaming_clear", Api.STREAMING_CLEAR),
                entry("RgnNativeApi.streaming_get_stats", Api.STREAMING_GET_STATS),
                entry("RgnNativeApi.streaming_loaded_chunks", Api.STREAMING_LOADED_CHUNKS),
                entry("RgnNativeApi.streaming_capture_snapshot", Api.STREAMING_CAPTURE_SNAPSHOT),
                entry("RgnNavigationStreamingSettings.size", StreamingSettings.SIZE),
                entry("RgnNavigationStreamingSettings.struct_size", StreamingSettings.STRUCT_SIZE),
                entry("RgnNavigationStreamingSettings.struct_version", StreamingSettings.STRUCT_VERSION),
                entry("RgnNavigationStreamingSettings.maximum_loaded_chunks", StreamingSettings.MAXIMUM_LOADED_CHUNKS),
                entry("RgnNavigationStreamingSettings.memory_budget_bytes", StreamingSettings.MEMORY_BUDGET_BYTES),
                entry(
                        "RgnNavigationStreamingSettings.maximum_connection_gap",
                        StreamingSettings.MAXIMUM_CONNECTION_GAP),
                entry("RgnNavigationStreamingSettings.reserved", StreamingSettings.RESERVED),
                entry("RgnNavigationStreamingSettings.events", StreamingSettings.EVENTS),
                entry("RgnNavigationChunkLoaderSettings.size", ChunkLoaderSettings.SIZE),
                entry("RgnNavigationChunkLoaderSettings.struct_size", ChunkLoaderSettings.STRUCT_SIZE),
                entry("RgnNavigationChunkLoaderSettings.struct_version", ChunkLoaderSettings.STRUCT_VERSION),
                entry("RgnNavigationChunkLoaderSettings.id", ChunkLoaderSettings.ID),
                entry("RgnNavigationChunkLoaderSettings.bounds", ChunkLoaderSettings.BOUNDS),
                entry("RgnNavigationChunkLoaderSettings.estimated_bytes", ChunkLoaderSettings.ESTIMATED_BYTES),
                entry("RgnNavigationChunkLoaderSettings.user_data", ChunkLoaderSettings.USER_DATA),
                entry("RgnNavigationChunkLoaderSettings.load", ChunkLoaderSettings.LOAD),
                entry("RgnNavigationChunkLoaderSettings.retain", ChunkLoaderSettings.RETAIN),
                entry("RgnNavigationChunkLoaderSettings.release", ChunkLoaderSettings.RELEASE),
                entry("RgnNavigationStreamingInvoker.size", StreamingInvoker.SIZE),
                entry("RgnNavigationStreamingInvoker.id", StreamingInvoker.ID),
                entry("RgnNavigationStreamingInvoker.position", StreamingInvoker.POSITION),
                entry("RgnNavigationStreamingInvoker.load_radius", StreamingInvoker.LOAD_RADIUS),
                entry("RgnNavigationStreamingInvoker.unload_radius", StreamingInvoker.UNLOAD_RADIUS),
                entry("RgnNavigationStreamingInvoker.reserved", StreamingInvoker.RESERVED),
                entry("RgnNavigationStreamingStats.size", StreamingStats.SIZE),
                entry("RgnNavigationStreamingStats.struct_size", StreamingStats.STRUCT_SIZE),
                entry("RgnNavigationStreamingStats.struct_version", StreamingStats.STRUCT_VERSION),
                entry("RgnNavigationStreamingStats.registered_chunks", StreamingStats.REGISTERED_CHUNKS),
                entry("RgnNavigationStreamingStats.loaded_chunks", StreamingStats.LOADED_CHUNKS),
                entry("RgnNavigationStreamingStats.loaded_volumes", StreamingStats.LOADED_VOLUMES),
                entry("RgnNavigationStreamingStats.estimated_loaded_bytes", StreamingStats.ESTIMATED_LOADED_BYTES),
                entry("RgnNavigationStreamingStats.load_count", StreamingStats.LOAD_COUNT),
                entry("RgnNavigationStreamingStats.unload_count", StreamingStats.UNLOAD_COUNT),
                entry("RgnNavigationStreamingStats.failed_load_count", StreamingStats.FAILED_LOAD_COUNT),
                entry("RgnNativeApi.path_data_destroy", Api.PATH_DATA_DESTROY),
                entry("RgnNativeApi.path_capture_data", Api.PATH_CAPTURE_DATA),
                entry("RgnNativeApi.path_create_data", Api.PATH_CREATE_DATA),
                entry("RgnPathDataPoint.size", PathDataPoint.SIZE),
                entry("RgnPathDataPoint.position", PathDataPoint.POSITION),
                entry("RgnPathDataPoint.voxel", PathDataPoint.VOXEL),
                entry("RgnPathDataPoint.volume", PathDataPoint.VOLUME),
                entry("RgnPathDataPoint.direction", PathDataPoint.DIRECTION),
                entry("RgnPathDataPoint.facing_direction", PathDataPoint.FACING_DIRECTION),
                entry("RgnPathDataPoint.clearance", PathDataPoint.CLEARANCE),
                entry("RgnPathDataPoint.curvature", PathDataPoint.CURVATURE),
                entry("RgnPathDataPoint.recommended_speed", PathDataPoint.RECOMMENDED_SPEED),
                entry("RgnPathDataPoint.reserved", PathDataPoint.RESERVED),
                entry("RgnPathDataPoint.reference_frame", PathDataPoint.REFERENCE_FRAME),
                entry("RgnPathDataSample.size", PathDataSample.SIZE),
                entry("RgnPathDataSample.center", PathDataSample.CENTER),
                entry("RgnPathDataSample.voxel", PathDataSample.VOXEL),
                entry("RgnPathDataSample.available_radius", PathDataSample.AVAILABLE_RADIUS),
                entry("RgnPathDataSample.reserved", PathDataSample.RESERVED),
                entry("RgnPathDataSample.volume", PathDataSample.VOLUME),
                entry("RgnPathDataSample.reference_frame", PathDataSample.REFERENCE_FRAME),
                entry("RgnPathDataRevision.size", PathDataRevision.SIZE),
                entry("RgnPathDataRevision.volume", PathDataRevision.VOLUME),
                entry("RgnPathDataRevision.revision", PathDataRevision.REVISION),
                entry("RgnPathDataFrame.size", PathDataFrame.SIZE),
                entry("RgnPathDataFrame.frame", PathDataFrame.FRAME),
                entry("RgnPathDataFrame.revision", PathDataFrame.REVISION),
                entry("RgnPathDataFrame.translation", PathDataFrame.TRANSLATION),
                entry("RgnPathDataFrame.forward", PathDataFrame.FORWARD),
                entry("RgnPathDataFrame.up", PathDataFrame.UP),
                entry("RgnPathDataFrame.reserved", PathDataFrame.RESERVED),
                entry("RgnPathDataPortal.size", PathDataPortal.SIZE),
                entry("RgnPathDataPortal.from", PathDataPortal.FROM),
                entry("RgnPathDataPortal.to", PathDataPortal.TO),
                entry("RgnPathDataPortal.exit", PathDataPortal.EXIT),
                entry("RgnPathDataPortal.entry", PathDataPortal.ENTRY),
                entry("RgnPathDataPortal.traversal_cost", PathDataPortal.TRAVERSAL_COST),
                entry("RgnPathDataPortal.reserved", PathDataPortal.RESERVED),
                entry("RgnPathDataPortal.user_data", PathDataPortal.USER_DATA),
                entry("RgnPathDataPortal.path_point", PathDataPortal.PATH_POINT),
                entry("RgnPathDataDiscontinuity.size", PathDataDiscontinuity.SIZE),
                entry("RgnPathDataDiscontinuity.source", PathDataDiscontinuity.SOURCE),
                entry("RgnPathDataDiscontinuity.reference", PathDataDiscontinuity.REFERENCE),
                entry("RgnPathDataDiscontinuity.entry_path_point", PathDataDiscontinuity.ENTRY_PATH_POINT),
                entry("RgnPathDataDiscontinuity.exit_path_point", PathDataDiscontinuity.EXIT_PATH_POINT),
                entry("RgnPathDataSummary.size", PathDataSummary.SIZE),
                entry("RgnPathDataSummary.cost", PathDataSummary.COST),
                entry("RgnPathDataSummary.length", PathDataSummary.LENGTH),
                entry("RgnPathDataSummary.minimum_clearance", PathDataSummary.MINIMUM_CLEARANCE),
                entry("RgnPathDataSummary.hierarchy_layer", PathDataSummary.HIERARCHY_LAYER),
                entry("RgnPathDataSummary.expanded_nodes", PathDataSummary.EXPANDED_NODES),
                entry("RgnPathDataSummary.line_of_sight_checks", PathDataSummary.LINE_OF_SIGHT_CHECKS),
                entry("RgnPathDataSummary.volume_revision", PathDataSummary.VOLUME_REVISION),
                entry("RgnPathDataSummary.hierarchy_expanded_nodes", PathDataSummary.HIERARCHY_EXPANDED_NODES),
                entry("RgnPathDataSummary.hierarchy_fallback", PathDataSummary.HIERARCHY_FALLBACK),
                entry("RgnPathDataSummary.reserved", PathDataSummary.RESERVED),
                entry("RgnPathDataSummary.raw_point_count", PathDataSummary.RAW_POINT_COUNT),
                entry("RgnPathDataSummary.final_point_count", PathDataSummary.FINAL_POINT_COUNT),
                entry("RgnPathDataSummary.shortcut_attempts", PathDataSummary.SHORTCUT_ATTEMPTS),
                entry("RgnPathDataSummary.accepted_shortcuts", PathDataSummary.ACCEPTED_SHORTCUTS),
                entry("RgnPathDataSummary.smoothing_attempts", PathDataSummary.SMOOTHING_ATTEMPTS),
                entry("RgnPathDataSummary.accepted_smooth_segments", PathDataSummary.ACCEPTED_SMOOTH_SEGMENTS),
                entry("RgnPathDataSummary.validation_samples", PathDataSummary.VALIDATION_SAMPLES),
                entry("RgnPathDataSummary.reverted_to_raw_path", PathDataSummary.REVERTED_TO_RAW_PATH),
                entry("RgnPathDataSnapshot.size", PathDataSnapshot.SIZE),
                entry("RgnPathDataSnapshot.domain", PathDataSnapshot.DOMAIN),
                entry("RgnPathDataSnapshot.source", PathDataSnapshot.SOURCE),
                entry("RgnPathDataSnapshot.revision", PathDataSnapshot.REVISION),
                entry("RgnPathDataSnapshot.reference_frame", PathDataSnapshot.REFERENCE_FRAME),
                entry("RgnPathDataSnapshot.frame_revision", PathDataSnapshot.FRAME_REVISION),
                entry("RgnPathDataSnapshot.baked_agent_radius", PathDataSnapshot.BAKED_AGENT_RADIUS),
                entry("RgnPathDataSnapshot.baked_agent_height", PathDataSnapshot.BAKED_AGENT_HEIGHT),
                entry("RgnPathDataSnapshot.baked_vertical_resolution", PathDataSnapshot.BAKED_VERTICAL_RESOLUTION),
                entry("RgnPathDataSnapshot.geometry", PathDataSnapshot.GEOMETRY),
                entry("RgnPathDataSnapshot.vertex_count", PathDataSnapshot.VERTEX_COUNT),
                entry("RgnPathDataSnapshot.vertices", PathDataSnapshot.VERTICES),
                entry("RgnPathDataSnapshot.triangle_count", PathDataSnapshot.TRIANGLE_COUNT),
                entry("RgnPathDataSnapshot.triangles", PathDataSnapshot.TRIANGLES),
                entry("RgnPathDataSnapshot.cell_count", PathDataSnapshot.CELL_COUNT),
                entry("RgnPathDataSnapshot.cells", PathDataSnapshot.CELLS),
                entry("RgnPathDataSpan.size", PathDataSpan.SIZE),
                entry("RgnPathDataSpan.snapshot", PathDataSpan.SNAPSHOT),
                entry("RgnPathDataSpan.first_cell", PathDataSpan.FIRST_CELL),
                entry("RgnPathDataSpan.cell_count", PathDataSpan.CELL_COUNT),
                entry("RgnPathDataSpan.first_path_point", PathDataSpan.FIRST_PATH_POINT),
                entry("RgnPathDataSpan.last_path_point", PathDataSpan.LAST_PATH_POINT),
                entry("RgnNavigationPathData.size", PathData.SIZE),
                entry("RgnNavigationPathData.struct_size", PathData.STRUCT_SIZE),
                entry("RgnNavigationPathData.struct_version", PathData.STRUCT_VERSION),
                entry("RgnNavigationPathData.summary", PathData.SUMMARY),
                entry("RgnNavigationPathData.point_count", PathData.POINT_COUNT),
                entry("RgnNavigationPathData.points", PathData.POINTS),
                entry("RgnNavigationPathData.sample_count", PathData.SAMPLE_COUNT),
                entry("RgnNavigationPathData.samples", PathData.SAMPLES),
                entry("RgnNavigationPathData.volume_revision_count", PathData.VOLUME_REVISION_COUNT),
                entry("RgnNavigationPathData.volume_revisions", PathData.VOLUME_REVISIONS),
                entry("RgnNavigationPathData.frame_revision_count", PathData.FRAME_REVISION_COUNT),
                entry("RgnNavigationPathData.frame_revisions", PathData.FRAME_REVISIONS),
                entry("RgnNavigationPathData.portal_count", PathData.PORTAL_COUNT),
                entry("RgnNavigationPathData.portals", PathData.PORTALS),
                entry("RgnNavigationPathData.span_count", PathData.SPAN_COUNT),
                entry("RgnNavigationPathData.spans", PathData.SPANS),
                entry("RgnNavigationPathData.discontinuity_count", PathData.DISCONTINUITY_COUNT),
                entry("RgnNavigationPathData.discontinuities", PathData.DISCONTINUITIES),
                entry("RgnPluginQueryServices.size", PluginQueryServices.SIZE),
                entry("RgnPluginQueryServices.context", PluginQueryServices.CONTEXT),
                entry("RgnPluginQueryServices.available_features", PluginQueryServices.AVAILABLE_FEATURES),
                entry("RgnPluginQueryServices.evaluate_policy", PluginQueryServices.EVALUATE_POLICY),
                entry("RgnPluginQueryServices.evaluate_voxel", PluginQueryServices.EVALUATE_VOXEL),
                entry("RgnPluginQueryServices.expanded", PluginQueryServices.EXPANDED),
                entry("RgnPluginPlannerDescriptor.query_services", PluginPlannerDescriptor.QUERY_SERVICES),
                entry("RgnPluginProviderDescriptor.query_services", PluginProviderDescriptor.QUERY_SERVICES),
                entry("RgnPluginPathRequest.services", PluginPathRequest.SERVICES),
                entry("RgnNavigationPlannerSettings.size", PlannerSettings.SIZE),
                entry("RgnNavigationPlannerSettings.descriptor", PlannerSettings.DESCRIPTOR),
                entry("RgnNavigationPlannerSettings.user_data", PlannerSettings.USER_DATA),
                entry("RgnNavigationPlannerSettings.retain", PlannerSettings.RETAIN),
                entry("RgnNavigationPlannerSettings.release", PlannerSettings.RELEASE),
                entry("RgnPluginPlannerDescriptor.size", PluginPlannerDescriptor.SIZE),
                entry("RgnPluginPlannerDescriptor.name", PluginPlannerDescriptor.NAME),
                entry("RgnPluginPlannerDescriptor.user_data", PluginPlannerDescriptor.USER_DATA),
                entry("RgnPluginPlannerDescriptor.plan", PluginPlannerDescriptor.PLAN),
                entry("RgnPluginVolumeView.size", PluginVolumeView.SIZE),
                entry("RgnPluginVolumeView.context", PluginVolumeView.CONTEXT),
                entry("RgnPluginVolumeView.bounds", PluginVolumeView.BOUNDS),
                entry("RgnPluginVolumeView.dimensions", PluginVolumeView.DIMENSIONS),
                entry("RgnPluginVolumeView.voxel_size", PluginVolumeView.VOXEL_SIZE),
                entry("RgnPluginVolumeView.revision", PluginVolumeView.REVISION),
                entry("RgnPluginVolumeView.contains", PluginVolumeView.CONTAINS),
                entry("RgnPluginVolumeView.occupied", PluginVolumeView.OCCUPIED),
                entry("RgnPluginVolumeView.clearance", PluginVolumeView.CLEARANCE),
                entry("RgnPluginVolumeView.voxel_center", PluginVolumeView.VOXEL_CENTER),
                entry("RgnPluginPathRequest.volume", PluginPathRequest.VOLUME),
                entry("RgnNavigationProviderSettings.size", ProviderSettings.SIZE),
                entry("RgnNavigationProviderSettings.descriptor", ProviderSettings.DESCRIPTOR),
                entry("RgnNavigationProviderSettings.user_data", ProviderSettings.USER_DATA),
                entry("RgnNavigationProviderSettings.retain", ProviderSettings.RETAIN),
                entry("RgnNavigationProviderSettings.release", ProviderSettings.RELEASE),
                entry("RgnPluginProviderDescriptor.size", PluginProviderDescriptor.SIZE),
                entry("RgnPluginProviderDescriptor.name", PluginProviderDescriptor.NAME),
                entry("RgnPluginProviderDescriptor.domain", PluginProviderDescriptor.DOMAIN),
                entry("RgnPluginProviderDescriptor.bounds", PluginProviderDescriptor.BOUNDS),
                entry("RgnPluginProviderDescriptor.user_data", PluginProviderDescriptor.USER_DATA),
                entry("RgnPluginProviderDescriptor.plan", PluginProviderDescriptor.PLAN),
                entry("RgnPluginProviderDescriptor.query_capabilities", PluginProviderDescriptor.QUERY_CAPABILITIES),
                entry("RgnPluginProviderDescriptor.revision", PluginProviderDescriptor.REVISION),
                entry("RgnPluginProviderDescriptor.checked_revision", PluginProviderDescriptor.CHECKED_REVISION),
                entry("RgnPluginPathRequest.size", PluginPathRequest.SIZE),
                entry("RgnPluginPathRequest.start", PluginPathRequest.START),
                entry("RgnPluginPathRequest.goal", PluginPathRequest.GOAL),
                entry("RgnPluginPathRequest.control", PluginPathRequest.CONTROL),
                entry("RgnPluginPathRequest.writer", PluginPathRequest.WRITER),
                entry("RgnPluginPathRequest.configuration", PluginPathRequest.CONFIGURATION),
                entry("RgnPluginQueryConfiguration.size", PluginQueryConfiguration.SIZE),
                entry("RgnPluginQueryConfiguration.path", PluginQueryConfiguration.PATH),
                entry("RgnPluginQueryConfiguration.slope_weight", PluginQueryConfiguration.SLOPE_WEIGHT),
                entry("RgnPluginQueryConfiguration.action_weight", PluginQueryConfiguration.ACTION_WEIGHT),
                entry("RgnPluginQueryConfiguration.attached_features", PluginQueryConfiguration.ATTACHED_FEATURES),
                entry("RgnPluginQueryControl.size", PluginQueryControl.SIZE),
                entry("RgnPluginQueryControl.context", PluginQueryControl.CONTEXT),
                entry("RgnPluginQueryControl.cancelled", PluginQueryControl.CANCELLED),
                entry(
                        "RgnPluginQueryControl.remaining_time_nanoseconds",
                        PluginQueryControl.REMAINING_TIME_NANOSECONDS),
                entry("RgnPluginPathWriter.size", PluginPathWriter.SIZE),
                entry("RgnPluginPathWriter.context", PluginPathWriter.CONTEXT),
                entry("RgnPluginPathWriter.append", PluginPathWriter.APPEND),
                entry("RgnPluginPathWriter.set_summary", PluginPathWriter.SET_SUMMARY),
                entry("RgnPluginPathSummary.size", PluginPathSummary.SIZE),
                entry("RgnPluginPathSummary.cost", PluginPathSummary.COST),
                entry("RgnPluginPathSummary.expanded_nodes", PluginPathSummary.EXPANDED_NODES),
                entry("RgnPluginPathSummary.line_of_sight_checks", PluginPathSummary.LINE_OF_SIGHT_CHECKS),
                entry("RgnPluginPathSummary.minimum_clearance", PluginPathSummary.MINIMUM_CLEARANCE),
                entry("RgnNativeApi.planner_builtin", Api.PLANNER_BUILTIN),
                entry("RgnNativeApi.planner_create", Api.PLANNER_CREATE),
                entry("RgnNativeApi.planner_destroy", Api.PLANNER_DESTROY),
                entry("RgnNativeApi.planner_find_path", Api.PLANNER_FIND_PATH),
                entry("RgnNativeApi.planner_get_algorithm", Api.PLANNER_GET_ALGORITHM),
                entry("RgnNativeApi.planner_copy_name", Api.PLANNER_COPY_NAME),
                entry("RgnNativeApi.planner_registry_create", Api.PLANNER_REGISTRY_CREATE),
                entry("RgnNativeApi.planner_registry_destroy", Api.PLANNER_REGISTRY_DESTROY),
                entry("RgnNativeApi.planner_registry_register", Api.PLANNER_REGISTRY_REGISTER),
                entry("RgnNativeApi.planner_registry_unregister", Api.PLANNER_REGISTRY_UNREGISTER),
                entry("RgnNativeApi.planner_registry_resolve", Api.PLANNER_REGISTRY_RESOLVE),
                entry("RgnNativeApi.planner_registry_contains", Api.PLANNER_REGISTRY_CONTAINS),
                entry("RgnNativeApi.planner_registry_get_count", Api.PLANNER_REGISTRY_GET_COUNT),
                entry("RgnNativeApi.planner_registry_clear", Api.PLANNER_REGISTRY_CLEAR),
                entry("RgnNavigationEvent.size", Event.SIZE),
                entry("RgnNavigationEvent.sequence", Event.SEQUENCE),
                entry("RgnNavigationEvent.timestamp_nanoseconds", Event.TIMESTAMP_NANOSECONDS),
                entry("RgnNavigationEvent.identity", Event.IDENTITY),
                entry("RgnNavigationEvent.kind", Event.KIND),
                entry("RgnNavigationEvent.phase", Event.PHASE),
                entry("RgnNavigationEvent.detail", Event.DETAIL),
                entry("RgnNavigationEventStats.size", EventStats.SIZE),
                entry("RgnNavigationEventStats.buffered", EventStats.BUFFERED),
                entry("RgnNavigationEventStats.published", EventStats.PUBLISHED),
                entry("RgnNavigationEventStats.dropped", EventStats.DROPPED),
                entry("RgnNavigationSchedulerCreateInfo.events", SchedulerConfig.EVENTS),
                entry("RgnNativeApi.events_create", Api.EVENTS_CREATE),
                entry("RgnNativeApi.events_destroy", Api.EVENTS_DESTROY),
                entry("RgnNativeApi.events_drain", Api.EVENTS_DRAIN),
                entry("RgnNativeApi.events_get_stats", Api.EVENTS_GET_STATS),
                entry("RgnNativeApi.planner_registry_create_with_events", Api.PLANNER_REGISTRY_CREATE_WITH_EVENTS),
                entry("RgnNativeApi.path_write_result", Api.PATH_WRITE_RESULT),
                entry("RgnNativeApi.query_observer_create", Api.QUERY_OBSERVER_CREATE),
                entry("RgnNativeApi.query_observer_destroy", Api.QUERY_OBSERVER_DESTROY),
                entry("RgnNativeApi.pipeline_create", Api.PIPELINE_CREATE),
                entry("RgnNativeApi.pipeline_destroy", Api.PIPELINE_DESTROY),
                entry("RgnNativeApi.pipeline_find_path", Api.PIPELINE_FIND_PATH),
                entry("RgnQueryObserverSettings.size", QueryObserverSettings.SIZE),
                entry("RgnQueryObserverSettings.user_data", QueryObserverSettings.USER_DATA),
                entry("RgnQueryObserverSettings.expanded", QueryObserverSettings.EXPANDED),
                entry("RgnQueryObserverSettings.retain", QueryObserverSettings.RETAIN),
                entry("RgnQueryObserverSettings.release", QueryObserverSettings.RELEASE),
                entry("RgnNavigationObservedPathQuery.size", ObservedPathQuery.SIZE),
                entry("RgnNavigationObservedPathQuery.observer", ObservedPathQuery.OBSERVER),
                entry("RgnNavigationObservedPathQuery.costs", ObservedPathQuery.COSTS),
                entry("RgnNavigationAsyncQuery.costs", AsyncQuery.COSTS),
                entry("RgnNavigationTraversalCosts.size", TraversalCosts.SIZE),
                entry("RgnNavigationTraversalCosts.slope_weight", TraversalCosts.SLOPE_WEIGHT),
                entry("RgnNavigationTraversalCosts.action_weight", TraversalCosts.ACTION_WEIGHT),
                entry("RgnNavigationAsyncQuery.observer", AsyncQuery.OBSERVER),
                entry("RgnNativeApi.provider_create", Api.PROVIDER_CREATE),
                entry("RgnNativeApi.provider_destroy", Api.PROVIDER_DESTROY),
                entry("RgnNativeApi.provider_find_path", Api.PROVIDER_FIND_PATH),
                entry("RgnNativeApi.engine_add_provider", Api.ENGINE_ADD_PROVIDER),
                entry("RgnAvoidanceShape.size", AvoidanceShape.SIZE),
                entry("RgnAvoidanceShape.type", AvoidanceShape.TYPE),
                entry("RgnAvoidanceShape.radius", AvoidanceShape.RADIUS),
                entry("RgnAvoidanceShape.half_height", AvoidanceShape.HALF_HEIGHT),
                entry("RgnAvoidanceShape.half_extents", AvoidanceShape.HALF_EXTENTS),
                entry("RgnAvoidanceShape.forward", AvoidanceShape.FORWARD),
                entry("RgnAvoidanceShape.up", AvoidanceShape.UP),
                entry("RgnOrcaSettings.size", OrcaSettings.SIZE),
                entry("RgnOrcaSettings.time_step", OrcaSettings.TIME_STEP),
                entry("RgnOrcaSettings.neighbour_distance", OrcaSettings.NEIGHBOUR_DISTANCE),
                entry("RgnOrcaSettings.maximum_neighbours", OrcaSettings.MAXIMUM_NEIGHBOURS),
                entry("RgnOrcaSettings.time_horizon", OrcaSettings.TIME_HORIZON),
                entry("RgnOrcaSettings.default_radius", OrcaSettings.DEFAULT_RADIUS),
                entry("RgnOrcaSettings.default_maximum_speed", OrcaSettings.DEFAULT_MAXIMUM_SPEED),
                entry("RgnOrcaAgentSettings.size", OrcaAgentSettings.SIZE),
                entry("RgnOrcaAgentSettings.shape", OrcaAgentSettings.SHAPE),
                entry("RgnOrcaAgentSettings.neighbour_distance", OrcaAgentSettings.NEIGHBOUR_DISTANCE),
                entry("RgnOrcaAgentSettings.time_horizon", OrcaAgentSettings.TIME_HORIZON),
                entry("RgnOrcaAgentSettings.maximum_speed", OrcaAgentSettings.MAXIMUM_SPEED),
                entry("RgnOrcaAgentSettings.velocity", OrcaAgentSettings.VELOCITY),
                entry("RgnOrcaAgentSettings.maximum_neighbours", OrcaAgentSettings.MAXIMUM_NEIGHBOURS),
                entry("RgnOrcaAgentSettings.velocity_plane_normal", OrcaAgentSettings.VELOCITY_PLANE_NORMAL),
                entry("RgnContextPairParameters.size", ContextPairParameters.SIZE),
                entry("RgnContextPairParameters.avoidance_weight", ContextPairParameters.AVOIDANCE_WEIGHT),
                entry("RgnContextPairParameters.repulsion_weight", ContextPairParameters.REPULSION_WEIGHT),
                entry("RgnContextPairParameters.cohesion_weight", ContextPairParameters.COHESION_WEIGHT),
                entry("RgnContextPairParameters.repulsion_distance", ContextPairParameters.REPULSION_DISTANCE),
                entry("RgnContextPairParameters.cohesion_distance", ContextPairParameters.COHESION_DISTANCE),
                entry("RgnContextPairParameters.ignore", ContextPairParameters.IGNORE),
                entry("RgnContextSteeringSettings.size", ContextSteeringSettings.SIZE),
                entry("RgnContextSteeringSettings.time_step", ContextSteeringSettings.TIME_STEP),
                entry("RgnContextSteeringSettings.prediction_time", ContextSteeringSettings.PREDICTION_TIME),
                entry("RgnContextSteeringSettings.wall_padding", ContextSteeringSettings.WALL_PADDING),
                entry("RgnContextSteeringSettings.path_weight", ContextSteeringSettings.PATH_WEIGHT),
                entry(
                        "RgnContextSteeringSettings.velocity_continuity_weight",
                        ContextSteeringSettings.VELOCITY_CONTINUITY_WEIGHT),
                entry(
                        "RgnContextSteeringSettings.stuck_speed_threshold",
                        ContextSteeringSettings.STUCK_SPEED_THRESHOLD),
                entry("RgnContextSteeringSettings.stuck_duration", ContextSteeringSettings.STUCK_DURATION),
                entry("RgnContextSteeringSettings.recovery_duration", ContextSteeringSettings.RECOVERY_DURATION),
                entry("RgnContextSteeringSettings.maximum_neighbours", ContextSteeringSettings.MAXIMUM_NEIGHBOURS),
                entry("RgnContextSteeringSettings.default_pair", ContextSteeringSettings.DEFAULT_PAIR),
                entry("RgnContextAgentSettings.size", ContextAgentSettings.SIZE),
                entry("RgnContextAgentSettings.shape", ContextAgentSettings.SHAPE),
                entry("RgnContextAgentSettings.maximum_speed", ContextAgentSettings.MAXIMUM_SPEED),
                entry("RgnContextAgentSettings.maximum_acceleration", ContextAgentSettings.MAXIMUM_ACCELERATION),
                entry("RgnContextAgentSettings.priority", ContextAgentSettings.PRIORITY),
                entry("RgnContextAgentSettings.externally_controlled", ContextAgentSettings.EXTERNALLY_CONTROLLED),
                entry("RgnContextAgentSettings.group", ContextAgentSettings.GROUP),
                entry("RgnAvoidanceAgentState.size", AvoidanceAgentState.SIZE),
                entry("RgnAvoidanceAgentState.position", AvoidanceAgentState.POSITION),
                entry("RgnAvoidanceAgentState.velocity", AvoidanceAgentState.VELOCITY),
                entry("RgnAvoidanceAgentState.preferred_velocity", AvoidanceAgentState.PREFERRED_VELOCITY),
                entry("RgnAvoidanceAgentState.stuck_time", AvoidanceAgentState.STUCK_TIME),
                entry("RgnAvoidanceAgentState.recovering", AvoidanceAgentState.RECOVERING),
                entry("RgnNativeApi.orca_create", Api.ORCA_CREATE),
                entry("RgnNativeApi.context_steering_create", Api.CONTEXT_STEERING_CREATE),
                entry("RgnNativeApi.avoidance_destroy", Api.AVOIDANCE_DESTROY),
                entry("RgnNativeApi.orca_add_agent", Api.ORCA_ADD_AGENT),
                entry("RgnNativeApi.context_steering_add_agent", Api.CONTEXT_STEERING_ADD_AGENT),
                entry("RgnNativeApi.context_steering_add_obstacle", Api.CONTEXT_STEERING_ADD_OBSTACLE),
                entry("RgnNativeApi.avoidance_remove_agent", Api.AVOIDANCE_REMOVE_AGENT),
                entry("RgnNativeApi.avoidance_get_agent_count", Api.AVOIDANCE_GET_AGENT_COUNT),
                entry("RgnNativeApi.avoidance_set_position", Api.AVOIDANCE_SET_POSITION),
                entry("RgnNativeApi.avoidance_set_preferred_velocity", Api.AVOIDANCE_SET_PREFERRED_VELOCITY),
                entry("RgnNativeApi.context_steering_set_velocity", Api.CONTEXT_STEERING_SET_VELOCITY),
                entry("RgnNativeApi.avoidance_set_shape", Api.AVOIDANCE_SET_SHAPE),
                entry("RgnNativeApi.avoidance_get_agent_state", Api.AVOIDANCE_GET_AGENT_STATE),
                entry("RgnNativeApi.avoidance_step", Api.AVOIDANCE_STEP),
                entry("RgnNativeApi.context_steering_set_pair", Api.CONTEXT_STEERING_SET_PAIR),
                entry("RgnNativeApi.context_steering_clear_pair", Api.CONTEXT_STEERING_CLEAR_PAIR),
                entry("RgnNativeApi.avoidance_set_intent", Api.AVOIDANCE_SET_INTENT),
                entry("pointer.size", POINTER_SIZE),
                entry("RgnStructureHeader.size", Size.STRUCTURE_HEADER),
                entry("RgnStructureHeader.struct_size", StructureHeader.SIZE),
                entry("RgnStructureHeader.struct_version", StructureHeader.VERSION),
                entry("RgnVec3.size", Size.VEC3),
                entry("RgnVec3.x", Vec3.X),
                entry("RgnVec3.y", Vec3.Y),
                entry("RgnVec3.z", Vec3.Z),
                entry("RgnInt3.size", Size.INT3),
                entry("RgnInt3.x", Int3.X),
                entry("RgnInt3.y", Int3.Y),
                entry("RgnInt3.z", Int3.Z),
                entry("RgnAabb.size", Size.AABB),
                entry("RgnAabb.min", Aabb.MIN),
                entry("RgnAabb.max", Aabb.MAX),
                entry("RgnTriangle.size", Size.TRIANGLE),
                entry("RgnTriangle.a", Triangle.A),
                entry("RgnTriangle.b", Triangle.B),
                entry("RgnTriangle.c", Triangle.C),
                entry("RgnPathPoint.size", Size.PATH_POINT),
                entry("RgnNativeVersionInfo.size", Size.VERSION_INFO),
                entry("RgnErrorInfo.size", Size.ERROR_INFO),
                entry("RgnNavigationVolumeCreateInfo.size", Size.VOLUME_CONFIG),
                entry("RgnNavigationVolumeCreateInfo.reserved", VolumeConfig.RESERVED),
                entry("RgnNavigationVolumeCreateInfo.obstacle_padding", VolumeConfig.OBSTACLE_PADDING),
                entry("RgnNavigationAgentProfile.size", Size.AGENT_PROFILE),
                entry("RgnNavigationPathQuery.size", Size.PATH_QUERY),
                entry("RgnNavigationPathQuery.heuristic", PathQuery.HEURISTIC),
                entry("RgnNavigationPathQuery.connectivity", PathQuery.CONNECTIVITY),
                entry("RgnNavigationPathQuery.heuristic_weight", PathQuery.HEURISTIC_WEIGHT),
                entry("RgnNavigationPathQuery.fixed_traversal_cost", PathQuery.FIXED_TRAVERSAL_COST),
                entry("RgnNavigationPathQuery.shortcut_path", PathQuery.SHORTCUT_PATH),
                entry("RgnNavigationPathQuery.post_process_cost_tolerance", PathQuery.POST_PROCESS_COST_TOLERANCE),
                entry("RgnNavigationPathQuery.corridor_sample_spacing", PathQuery.CORRIDOR_SAMPLE_SPACING),
                entry("RgnNavigationPathQuery.trajectory_maximum_speed", PathQuery.TRAJECTORY_MAXIMUM_SPEED),
                entry(
                        "RgnNavigationPathQuery.trajectory_maximum_lateral_acceleration",
                        PathQuery.TRAJECTORY_MAXIMUM_LATERAL_ACCELERATION),
                entry("RgnNavigationPathQuery.hierarchy_enabled", PathQuery.HIERARCHY_ENABLED),
                entry(
                        "RgnNavigationPathQuery.hierarchy_minimum_distance_voxels",
                        PathQuery.HIERARCHY_MINIMUM_DISTANCE_VOXELS),
                entry(
                        "RgnNavigationPathQuery.hierarchy_maximum_expanded_nodes",
                        PathQuery.HIERARCHY_MAXIMUM_EXPANDED_NODES),
                entry(
                        "RgnNavigationPathQuery.vertical_movement_cost_multiplier",
                        PathQuery.VERTICAL_MOVEMENT_COST_MULTIPLIER),
                entry("RgnNavigationPathQuery.reverse_cost_multiplier", PathQuery.REVERSE_COST_MULTIPLIER),
                entry("RgnNavigationPathQuery.require_goal_direction", PathQuery.REQUIRE_GOAL_DIRECTION),
                entry("RgnNavigationPathQuery.goal_direction", PathQuery.GOAL_DIRECTION),
                entry(
                        "RgnNavigationPathQuery.goal_direction_tolerance_radians",
                        PathQuery.GOAL_DIRECTION_TOLERANCE_RADIANS),
                entry("RgnNavigationPathQuery.maximum_corridor_cells", PathQuery.MAXIMUM_CORRIDOR_CELLS),
                entry("RgnNavigationPathPointInfo.size", Size.PATH_POINT_INFO),
                entry("RgnNavigationPathInfo.size", Size.PATH_INFO),
                entry("RgnNavigationWorldCreateInfo.size", Size.WORLD_CONFIG),
                entry("RgnNavigationSnapshotInfo.size", Size.SNAPSHOT_INFO),
                entry("RgnNavigationSchedulerCreateInfo.size", Size.SCHEDULER_CONFIG),
                entry("RgnNavigationSchedulerStats.size", Size.SCHEDULER_STATS),
                entry("RgnNavigationAsyncQuery.size", Size.ASYNC_QUERY),
                entry("RgnNavigationTrajectorySettings.size", Size.TRAJECTORY_CONFIG),
                entry("RgnNavigationTrajectoryInfo.size", Size.TRAJECTORY_INFO),
                entry("RgnNavigationTrajectorySample.size", Size.TRAJECTORY_SAMPLE),
                entry("RgnMovementControllerSettings.size", Size.CONTROLLER_CONFIG),
                entry("RgnMovementControllerSettings.arrival_tolerance", ControllerConfig.ARRIVAL_TOLERANCE),
                entry("RgnMovementControllerSettings.prediction_mode", ControllerConfig.PREDICTION_MODE),
                entry(
                        "RgnMovementControllerSettings.maximum_prediction_steps",
                        ControllerConfig.MAXIMUM_PREDICTION_STEPS),
                entry("RgnMotionPlanSettings.size", Size.MOTION_PLAN_CONFIG),
                entry("RgnSteeringIntent.mode", SteeringIntent.MODE),
                entry("RgnSteeringIntent.target", SteeringIntent.TARGET),
                entry("RgnSteeringIntent.target_velocity", SteeringIntent.TARGET_VELOCITY),
                entry("RgnSteeringIntent.up", SteeringIntent.UP),
                entry("RgnSteeringIntent.maximum_speed", SteeringIntent.MAXIMUM_SPEED),
                entry("RgnSteeringIntent.stopping_distance", SteeringIntent.STOPPING_DISTANCE),
                entry("RgnSteeringIntent.slowing_distance", SteeringIntent.SLOWING_DISTANCE),
                entry("RgnSteeringIntent.safe_distance", SteeringIntent.SAFE_DISTANCE),
                entry("RgnSteeringIntent.prediction_seconds", SteeringIntent.PREDICTION_SECONDS),
                entry("RgnSteeringIntent.orbit_radius", SteeringIntent.ORBIT_RADIUS),
                entry("RgnSteeringIntent.response_seconds", SteeringIntent.RESPONSE_SECONDS),
                entry("RgnSteeringIntent.clockwise", SteeringIntent.CLOCKWISE),
                entry("RgnSteeringIntent.size", 80),
                entry("RgnSteeringObservation.position", SteeringObservation.POSITION),
                entry("RgnSteeringObservation.velocity", SteeringObservation.VELOCITY),
                entry("RgnSteeringObservation.forward", SteeringObservation.FORWARD),
                entry("RgnSteeringObservation.size", 44),
                entry("RgnSmoothingSettings.size", 24),
                entry("RgnRoutePreferences.size", 16),
                entry("RgnMotionPlanSettings.routing", MotionPlanConfig.ROUTING),
                entry("RgnRoutePreferences.extra_clearance", RoutePreferences.EXTRA_CLEARANCE),
                entry("RgnRoutePreferences.clearance_weight", RoutePreferences.CLEARANCE_WEIGHT),
                entry("RgnRoutePreferences.slope_weight", RoutePreferences.SLOPE_WEIGHT),
                entry("RgnRoutePreferences.action_weight", RoutePreferences.ACTION_WEIGHT),
                entry("RgnMotionPlanSettings.smoothing", MotionPlanConfig.SMOOTHING),
                entry("RgnSmoothingSettings.mode", SmoothingConfig.MODE),
                entry("RgnSmoothingSettings.maximum_knot_offset", SmoothingConfig.MAXIMUM_KNOT_OFFSET),
                entry("RgnSmoothingSettings.preferred_clearance", SmoothingConfig.PREFERRED_CLEARANCE),
                entry("RgnSmoothingSettings.curvature_weight", SmoothingConfig.CURVATURE_WEIGHT),
                entry("RgnSmoothingSettings.clearance_weight", SmoothingConfig.CLEARANCE_WEIGHT),
                entry("RgnSmoothingSettings.iterations", SmoothingConfig.ITERATIONS),
                entry("RgnMotionPlanDiagnostics.size", Size.MOTION_PLAN_DIAGNOSTICS),
                entry("RgnMotionPlanSegmentInfo.size", Size.MOTION_PLAN_SEGMENT_INFO),
                entry("RgnMotionPlanSegmentInfo.provider", MotionPlanSegmentInfo.PROVIDER),
                entry("RgnMotionPlanSegmentInfo.domain", MotionPlanSegmentInfo.DOMAIN),
                entry("RgnMotionPlanSegmentInfo.first_path_point", MotionPlanSegmentInfo.FIRST_PATH_POINT),
                entry("RgnMotionPlanSegmentInfo.last_path_point", MotionPlanSegmentInfo.LAST_PATH_POINT),
                entry("RgnMotionPlanSegmentInfo.has_departure", MotionPlanSegmentInfo.HAS_DEPARTURE),
                entry("RgnMotionPlanActionInfo.size", Size.MOTION_PLAN_ACTION_INFO),
                entry("RgnMotionPlanActionInfo.transition", MotionPlanActionInfo.TRANSITION),
                entry("RgnMotionPlanActionInfo.from_provider", MotionPlanActionInfo.FROM_PROVIDER),
                entry("RgnMotionPlanActionInfo.to_provider", MotionPlanActionInfo.TO_PROVIDER),
                entry("RgnMotionPlanActionInfo.action", MotionPlanActionInfo.ACTION),
                entry("RgnMotionPlanActionInfo.user_data", MotionPlanActionInfo.USER_DATA),
                entry("RgnMotionPlanActionInfo.path_point_index", MotionPlanActionInfo.PATH_POINT_INDEX),
                entry("RgnMotionPlanActionInfo.traversal_cost", MotionPlanActionInfo.TRAVERSAL_COST),
                entry("RgnMotionPlanActionInfo.motion", MotionPlanActionInfo.MOTION),
                entry("RgnMotionPlanActionInfo.entry_direction", MotionPlanActionInfo.ENTRY_DIRECTION),
                entry("RgnMotionPlanActionInfo.exit_direction", MotionPlanActionInfo.EXIT_DIRECTION),
                entry("RgnMotionPlanActionInfo.direction_tolerance_radians", MotionPlanActionInfo.DIRECTION_TOLERANCE),
                entry("RgnMotionPlanActionInfo.minimum_speed", MotionPlanActionInfo.MINIMUM_SPEED),
                entry("RgnMotionPlanActionInfo.maximum_speed", MotionPlanActionInfo.MAXIMUM_SPEED),
                entry("RgnMotionPlanActionInfo.duration", MotionPlanActionInfo.DURATION),
                entry("RgnMotionPlanActionInfo.gravity", MotionPlanActionInfo.GRAVITY),
                entry("RgnMotionPlanActionInfo.takeoff", MotionPlanActionInfo.TAKEOFF),
                entry("RgnMotionPlanActionInfo.landing", MotionPlanActionInfo.LANDING),
                entry("RgnMotionPlanActionInfo.guide_point_count", MotionPlanActionInfo.GUIDE_POINT_COUNT),
                entry("RgnMotionPlanActionInfo.provider_domain", MotionPlanActionInfo.PROVIDER_DOMAIN),
                entry("RgnMotionPlanActionInfo.provider_source", MotionPlanActionInfo.PROVIDER_SOURCE),
                entry("RgnMotionPlanActionInfo.provider_reference", MotionPlanActionInfo.PROVIDER_REFERENCE),
                entry("RgnMotionPlanDiagnostics.fitting_status", MotionPlanDiagnostics.FITTING_STATUS),
                entry("RgnMotionPlanDiagnostics.has_constraint_stamp", MotionPlanDiagnostics.HAS_CONSTRAINT_STAMP),
                entry("RgnMotionPlanDiagnostics.constraint_domain", MotionPlanDiagnostics.CONSTRAINT_DOMAIN),
                entry("RgnMotionPlanDiagnostics.constraint_source", MotionPlanDiagnostics.CONSTRAINT_SOURCE),
                entry("RgnMotionPlanDiagnostics.constraint_revision", MotionPlanDiagnostics.CONSTRAINT_REVISION),
                entry("RgnMotionPlanSettings.fitting", MotionPlanConfig.FITTING),
                entry(
                        "RgnMotionPlanSettings.maximum_steering_refinements",
                        MotionPlanConfig.MAXIMUM_STEERING_REFINEMENTS),
                entry("RgnMotionPlanSettings.maximum_surface_deviation", MotionPlanConfig.MAXIMUM_SURFACE_DEVIATION),
                entry("RgnMotionPlanSettings.maximum_corridor_triangles", MotionPlanConfig.MAXIMUM_CORRIDOR_TRIANGLES),
                entry("RgnMovementControllerSettings.motion_plan", ControllerConfig.MOTION_PLAN),
                entry("RgnMovementProgress.size", Size.MOVEMENT_PROGRESS),
                entry("RgnMovementState.size", Size.MOVEMENT_STATE),
                entry("RgnMovementCommand.size", Size.MOVEMENT_COMMAND),
                entry("RgnGroundNavigationSettings.size", Size.GROUND_SETTINGS),
                entry(
                        "RgnGroundNavigationSettings.candidate_link_oversampling",
                        GroundSettings.CANDIDATE_LINK_OVERSAMPLING),
                entry("RgnGroundNavigationSettings.maximum_candidate_links", GroundSettings.MAXIMUM_CANDIDATE_LINKS),
                entry(
                        "RgnGroundNavigationSettings.maximum_rejected_link_diagnostics",
                        GroundSettings.MAXIMUM_REJECTED_LINK_DIAGNOSTICS),
                entry("RgnGroundNavigationSettings.region_partitioning", GroundSettings.REGION_PARTITIONING),
                entry("RgnGroundNavigationSettings.maximum_inspection_cells", GroundSettings.MAXIMUM_INSPECTION_CELLS),
                entry("RgnGroundStreamingSettings.size", Size.GROUND_STREAMING_SETTINGS),
                entry("RgnGroundStreamingSettings.tile_size", GroundStreamingSettings.TILE_SIZE),
                entry("RgnGroundStreamingSettings.maximum_tiles", GroundStreamingSettings.MAXIMUM_TILES),
                entry(
                        "RgnGroundStreamingSettings.asynchronous_refinement",
                        GroundStreamingSettings.ASYNCHRONOUS_REFINEMENT),
                entry("RgnGroundStreamingSettings.minimum_agent_radius", GroundStreamingSettings.MINIMUM_AGENT_RADIUS),
                entry("RgnGroundStreamingSettings.maximum_agent_radius", GroundStreamingSettings.MAXIMUM_AGENT_RADIUS),
                entry("RgnGroundStreamingSettings.traversal_cost_scale", GroundStreamingSettings.TRAVERSAL_COST_SCALE),
                entry("RgnGroundStreamingSettings.detail_level", GroundStreamingSettings.DETAIL_LEVEL),
                entry("RgnGroundStreamingSettings.maximum_cached_paths", GroundStreamingSettings.MAXIMUM_CACHED_PATHS),
                entry("RgnGroundStreamingUpdate.size", Size.GROUND_STREAMING_UPDATE),
                entry("RgnGroundStreamingState.size", Size.GROUND_STREAMING_STATE),
                entry("RgnGroundStreamingState.revision", GroundStreamingState.REVISION),
                entry("RgnGroundStreamingState.active_tile_count", GroundStreamingState.ACTIVE_TILE_COUNT),
                entry("RgnGroundStreamingState.coarse_tile_count", GroundStreamingState.COARSE_TILE_COUNT),
                entry(
                        "RgnGroundStreamingState.pending_refinement_count",
                        GroundStreamingState.PENDING_REFINEMENT_COUNT),
                entry("RgnGroundStreamingState.refinement_status", GroundStreamingState.REFINEMENT_STATUS),
                entry("RgnGroundStreamingUpdate.revision", GroundStreamingUpdate.REVISION),
                entry("RgnGroundStreamingUpdate.total_nanoseconds", GroundStreamingUpdate.TOTAL_NANOSECONDS),
                entry("RgnGroundNavigationInfo.size", Size.GROUND_INFO),
                entry("RgnGroundNavigationInfo.geometry_nanoseconds", GroundInfo.GEOMETRY_NANOSECONDS),
                entry("RgnGroundNavigationInfo.rasterization_nanoseconds", GroundInfo.RASTERIZATION_NANOSECONDS),
                entry("RgnGroundNavigationInfo.regions_nanoseconds", GroundInfo.REGIONS_NANOSECONDS),
                entry("RgnGroundNavigationInfo.contours_nanoseconds", GroundInfo.CONTOURS_NANOSECONDS),
                entry("RgnGroundNavigationInfo.polygon_mesh_nanoseconds", GroundInfo.POLYGON_MESH_NANOSECONDS),
                entry("RgnGroundNavigationInfo.detail_mesh_nanoseconds", GroundInfo.DETAIL_MESH_NANOSECONDS),
                entry("RgnGroundNavigationInfo.links_nanoseconds", GroundInfo.LINKS_NANOSECONDS),
                entry("RgnGroundNavigationInfo.navigation_data_nanoseconds", GroundInfo.NAVIGATION_DATA_NANOSECONDS),
                entry("RgnGroundNavigationInfo.total_nanoseconds", GroundInfo.TOTAL_NANOSECONDS),
                entry("RgnGroundDebugSnapshotInfo.size", Size.GROUND_DEBUG_INFO),
                entry("RgnGroundDebugTile.size", Size.GROUND_DEBUG_TILE),
                entry("RgnGroundDebugPolygon.size", Size.GROUND_DEBUG_POLYGON),
                entry("RgnGroundDebugLink.size", Size.GROUND_DEBUG_LINK),
                entry("RgnNavigationEngineHandle.size", Size.ENGINE_HANDLE),
                entry("RgnNavigationEngineCreateInfo.size", Size.ENGINE_CREATE_INFO),
                entry("RgnSurfaceNavigationSettings.size", Size.SURFACE_SETTINGS),
                entry("RgnNavigationEngineRegionInfo.size", Size.ENGINE_REGION_INFO),
                entry("RgnNavigationConnection.size", Size.NAVIGATION_CONNECTION),
                entry("RgnNavigationEngineStartInfo.size", Size.ENGINE_START_INFO),
                entry("RgnNavigationEngineFrame.size", Size.ENGINE_FRAME),
                entry("RgnNavigationEngineFrame.progress", EngineFrame.PROGRESS),
                entry("RgnNavigationEngineRuntimeStats.size", Size.ENGINE_RUNTIME_STATS),
                entry("RgnNavigationEngineRuntimeStats.queued_jobs", EngineRuntimeStats.QUEUED_JOBS),
                entry("RgnNavigationEngineRuntimeStats.running_jobs", EngineRuntimeStats.RUNNING_JOBS),
                entry("RgnNavigationEngineRuntimeStats.submitted_jobs", EngineRuntimeStats.SUBMITTED_JOBS),
                entry("RgnNavigationEngineRuntimeStats.completed_jobs", EngineRuntimeStats.COMPLETED_JOBS),
                entry("RgnNavigationEngineRuntimeStats.cancelled_jobs", EngineRuntimeStats.CANCELLED_JOBS),
                entry("RgnNavigationEngineRuntimeStats.automatic_repaths", EngineRuntimeStats.AUTOMATIC_REPATHS),
                entry("RgnNavigationEngineRuntimeStats.local_invalidations", EngineRuntimeStats.LOCAL_INVALIDATIONS),
                entry("RgnNavigationEngineRuntimeStats.cached_paths", EngineRuntimeStats.CACHED_PATHS),
                entry("RgnNavigationEngineRuntimeStats.cache_retained_bytes", EngineRuntimeStats.CACHE_RETAINED_BYTES),
                entry(
                        "RgnNavigationEngineRuntimeStats.retained_payload_bytes",
                        EngineRuntimeStats.RETAINED_PAYLOAD_BYTES),
                entry("RgnNavigationEngineRuntimeStats.cache_hits", EngineRuntimeStats.CACHE_HITS),
                entry("RgnNavigationEngineRuntimeStats.cache_misses", EngineRuntimeStats.CACHE_MISSES),
                entry("RgnNavigationEngineRuntimeStats.cache_evictions", EngineRuntimeStats.CACHE_EVICTIONS),
                entry("RgnNavigationEngineRuntimeStats.cache_invalidations", EngineRuntimeStats.CACHE_INVALIDATIONS),
                entry("RgnNavigationTemporaryObstacleObservation.size", Size.TEMPORARY_OBSTACLE_OBSERVATION),
                entry("RgnNavigationTemporaryObstacleObservation.id", TemporaryObstacleObservation.ID),
                entry("RgnNavigationTemporaryObstacleObservation.bounds", TemporaryObstacleObservation.BOUNDS),
                entry("RgnNavigationTemporaryObstacleObservation.speed", TemporaryObstacleObservation.SPEED),
                entry(
                        "RgnNavigationTemporaryObstacleObservation.delta_seconds",
                        TemporaryObstacleObservation.DELTA_SECONDS),
                entry("RgnNavigationTemporaryObstacleObservation.enabled", TemporaryObstacleObservation.ENABLED),
                entry("RgnInspectionSettings.maximum_work_items", InspectionSettings.MAXIMUM_WORK_ITEMS),
                entry("RgnInspectionSettings.maximum_scratch_bytes", InspectionSettings.MAXIMUM_SCRATCH_BYTES),
                entry("RgnInspectionSettings.size", InspectionSettings.SIZE),
                entry("RgnInspectionSettings.layers", InspectionSettings.LAYERS),
                entry("RgnInspectionSettings.reserved", InspectionSettings.RESERVED),
                entry("RgnInspectionSettings.maximum_primitives", InspectionSettings.MAXIMUM_PRIMITIVES),
                entry("RgnQueryCapabilities.size", QueryCapabilities.SIZE),
                entry("RgnQueryCapabilities.native_algorithms", QueryCapabilities.NATIVE_ALGORITHMS),
                entry("RgnQueryCapabilities.adapted_algorithms", QueryCapabilities.ADAPTED_ALGORITHMS),
                entry("RgnQueryCapabilities.supported_features", QueryCapabilities.SUPPORTED_FEATURES),
                entry("RgnQueryCapabilities.adapted_features", QueryCapabilities.ADAPTED_FEATURES),
                entry("RgnQueryCapabilities.unavailable_features", QueryCapabilities.UNAVAILABLE_FEATURES),
                entry("RgnSmoothingContext.size", SmoothingContext.SIZE),
                entry("RgnSmoothingContext.domain", SmoothingContext.DOMAIN),
                entry("RgnSmoothingContext.source", SmoothingContext.SOURCE),
                entry("RgnSmoothingContext.revision", SmoothingContext.REVISION),
                entry("RgnSmoothingContext.agent_radius", SmoothingContext.AGENT_RADIUS),
                entry("RgnSmoothingContext.settings", SmoothingContext.SETTINGS),
                entry("RgnSmoothingContext.source_knots", SmoothingContext.SOURCE_KNOTS),
                entry("RgnSmoothingContext.knot_count", SmoothingContext.KNOT_COUNT),
                entry("RgnSmoothingStrategySettings.size", SmoothingStrategySettings.SIZE),
                entry("RgnSmoothingStrategySettings.user_data", SmoothingStrategySettings.USER_DATA),
                entry("RgnSmoothingStrategySettings.propose", SmoothingStrategySettings.PROPOSE),
                entry("RgnSmoothingStrategySettings.retain", SmoothingStrategySettings.RETAIN),
                entry("RgnSmoothingStrategySettings.release", SmoothingStrategySettings.RELEASE),
                entry("RgnMovementControllerSettings.custom_smoothing", ControllerConfig.CUSTOM_SMOOTHING),
                entry("RgnMotionState.size", MotionState.SIZE),
                entry("RgnMotionState.transform", MotionState.TRANSFORM),
                entry("RgnMotionState.linear_velocity", MotionState.LINEAR_VELOCITY),
                entry("RgnMotionState.angular_velocity", MotionState.ANGULAR_VELOCITY),
                entry("RgnMotionState.engine_speed_radians", MotionState.ENGINE_SPEED_RADIANS),
                entry("RgnMotionState.gear", MotionState.GEAR),
                entry("RgnMotionControl.size", MotionControl.SIZE),
                entry("RgnMotionControl.throttle", MotionControl.THROTTLE),
                entry("RgnMotionControl.brake", MotionControl.BRAKE),
                entry("RgnMotionControl.steering", MotionControl.STEERING),
                entry("RgnMotionControl.pitch", MotionControl.PITCH),
                entry("RgnMotionControl.yaw", MotionControl.YAW),
                entry("RgnMotionControl.roll", MotionControl.ROLL),
                entry("RgnMotionControl.lift", MotionControl.LIFT),
                entry("RgnMotionEnvironment.size", MotionEnvironment.SIZE),
                entry("RgnMotionEnvironment.gravity", MotionEnvironment.GRAVITY),
                entry("RgnMotionEnvironment.surface_normal", MotionEnvironment.SURFACE_NORMAL),
                entry("RgnMotionEnvironment.surface_friction", MotionEnvironment.SURFACE_FRICTION),
                entry("RgnMotionEnvironment.fluid_density", MotionEnvironment.FLUID_DENSITY),
                entry("RgnMotionEnvironment.grounded", MotionEnvironment.GROUNDED),
                entry("RgnMotionStep.size", MotionStep.SIZE),
                entry("RgnMotionStep.state", MotionStep.STATE),
                entry("RgnMotionStep.linear_acceleration", MotionStep.LINEAR_ACCELERATION),
                entry("RgnMotionStep.angular_acceleration", MotionStep.ANGULAR_ACCELERATION),
                entry("RgnMotionStep.traction_usage", MotionStep.TRACTION_USAGE),
                entry("RgnMotionStep.rollover_risk", MotionStep.ROLLOVER_RISK),
                entry("RgnMotionStep.stalled", MotionStep.STALLED),
                entry("RgnMotionModelSettings.size", MotionModelSettings.SIZE),
                entry("RgnMotionModelSettings.name", MotionModelSettings.NAME),
                entry("RgnMotionModelSettings.name_size", MotionModelSettings.NAME_SIZE),
                entry("RgnMotionModelSettings.user_data", MotionModelSettings.USER_DATA),
                entry("RgnMotionModelSettings.step", MotionModelSettings.STEP),
                entry("RgnMotionModelSettings.retain", MotionModelSettings.RETAIN),
                entry("RgnMotionModelSettings.release", MotionModelSettings.RELEASE),
                entry("RgnGroundVehicleMotionSettings.size", GroundVehicleMotionSettings.SIZE),
                entry("RgnGroundVehicleMotionSettings.mass", GroundVehicleMotionSettings.MASS),
                entry("RgnGroundVehicleMotionSettings.wheel_base", GroundVehicleMotionSettings.WHEEL_BASE),
                entry("RgnGroundVehicleMotionSettings.track_width", GroundVehicleMotionSettings.TRACK_WIDTH),
                entry(
                        "RgnGroundVehicleMotionSettings.center_of_mass_height",
                        GroundVehicleMotionSettings.CENTER_OF_MASS_HEIGHT),
                entry("RgnGroundVehicleMotionSettings.wheel_radius", GroundVehicleMotionSettings.WHEEL_RADIUS),
                entry(
                        "RgnGroundVehicleMotionSettings.maximum_engine_force",
                        GroundVehicleMotionSettings.MAXIMUM_ENGINE_FORCE),
                entry(
                        "RgnGroundVehicleMotionSettings.maximum_brake_force",
                        GroundVehicleMotionSettings.MAXIMUM_BRAKE_FORCE),
                entry("RgnGroundVehicleMotionSettings.aerodynamic_drag", GroundVehicleMotionSettings.AERODYNAMIC_DRAG),
                entry(
                        "RgnGroundVehicleMotionSettings.rolling_resistance",
                        GroundVehicleMotionSettings.ROLLING_RESISTANCE),
                entry(
                        "RgnGroundVehicleMotionSettings.maximum_steering_radians",
                        GroundVehicleMotionSettings.MAXIMUM_STEERING_RADIANS),
                entry(
                        "RgnGroundVehicleMotionSettings.final_drive_ratio",
                        GroundVehicleMotionSettings.FINAL_DRIVE_RATIO),
                entry(
                        "RgnGroundVehicleMotionSettings.idle_engine_speed",
                        GroundVehicleMotionSettings.IDLE_ENGINE_SPEED),
                entry(
                        "RgnGroundVehicleMotionSettings.redline_engine_speed",
                        GroundVehicleMotionSettings.REDLINE_ENGINE_SPEED),
                entry("RgnGroundVehicleMotionSettings.gear_ratios", GroundVehicleMotionSettings.GEAR_RATIOS),
                entry("RgnGroundVehicleMotionSettings.gear_count", GroundVehicleMotionSettings.GEAR_COUNT),
                entry("RgnSixDofMotionSettings.size", SixDofMotionSettings.SIZE),
                entry("RgnSixDofMotionSettings.mass", SixDofMotionSettings.MASS),
                entry("RgnSixDofMotionSettings.inertia", SixDofMotionSettings.INERTIA),
                entry("RgnSixDofMotionSettings.maximum_thrust", SixDofMotionSettings.MAXIMUM_THRUST),
                entry("RgnSixDofMotionSettings.maximum_lift", SixDofMotionSettings.MAXIMUM_LIFT),
                entry("RgnSixDofMotionSettings.wing_area", SixDofMotionSettings.WING_AREA),
                entry("RgnSixDofMotionSettings.lift_coefficient", SixDofMotionSettings.LIFT_COEFFICIENT),
                entry("RgnSixDofMotionSettings.drag_coefficient", SixDofMotionSettings.DRAG_COEFFICIENT),
                entry("RgnSixDofMotionSettings.maximum_control_torque", SixDofMotionSettings.MAXIMUM_CONTROL_TORQUE),
                entry("RgnSixDofMotionSettings.stall_speed", SixDofMotionSettings.STALL_SPEED),
                entry("RgnSixDofMotionSettings.gravity_scale", SixDofMotionSettings.GRAVITY_SCALE),
                entry("RgnNativeApi.motion_model_ground_vehicle", Api.MOTION_MODEL_GROUND_VEHICLE),
                entry("RgnNativeApi.motion_model_six_dof", Api.MOTION_MODEL_SIX_DOF),
                entry("RgnNativeApi.motion_model_custom", Api.MOTION_MODEL_CUSTOM),
                entry("RgnNativeApi.motion_model_destroy", Api.MOTION_MODEL_DESTROY),
                entry("RgnNativeApi.motion_model_step", Api.MOTION_MODEL_STEP),
                entry("RgnNativeApi.motion_model_drive", Api.MOTION_MODEL_DRIVE),
                entry("RgnDrivenSettings.size", DrivenSettings.SIZE),
                entry("RgnDrivenSettings.driver", DrivenSettings.DRIVER),
                entry("RgnDrivenSettings.environment", DrivenSettings.ENVIRONMENT),
                entry("RgnDrivenSettings.parking_enabled", DrivenSettings.PARKING_ENABLED),
                entry("RgnDrivenSettings.parking_speed", DrivenSettings.PARKING_SPEED),
                entry("RgnDrivenSettings.parking_angular_speed", DrivenSettings.PARKING_ANGULAR_SPEED),
                entry("RgnDrivenSettings.action_prediction", DrivenSettings.ACTION_PREDICTION),
                entry("RgnDrivenSettings.action_context", DrivenSettings.ACTION_CONTEXT),
                entry("RgnDrivenState.size", DrivenState.SIZE),
                entry("RgnDrivenState.motion", DrivenState.MOTION),
                entry("RgnDrivenState.control", DrivenState.CONTROL),
                entry("RgnDrivenState.observed_acceleration", DrivenState.OBSERVED_ACCELERATION),
                entry("RgnDrivenState.support", DrivenState.SUPPORT),
                entry("RgnReservationModelObservation.size", ReservationModelObservation.SIZE),
                entry("RgnReservationModelObservation.base", ReservationModelObservation.BASE),
                entry("RgnReservationModelObservation.dynamics", ReservationModelObservation.DYNAMICS),
                entry("RgnNativeApi.engine_model_recover_reservations", Api.ENGINE_MODEL_RECOVER_RESERVATIONS),
                entry("RgnNativeApi.engine_model_replan_reservations", Api.ENGINE_MODEL_REPLAN_RESERVATIONS),
                entry("RgnNativeApi.engine_model_navigate_reservations", Api.ENGINE_MODEL_NAVIGATE_RESERVATIONS),
                entry("RgnNativeApi.engine_model_navigate_formation", Api.ENGINE_MODEL_NAVIGATE_FORMATION),
                entry("RgnNativeApi.engine_model_reconsider_reservations", Api.ENGINE_MODEL_RECONSIDER_RESERVATIONS),
                entry("RgnNativeApi.engine_driven_step", Api.ENGINE_DRIVEN_STEP),
                entry("RgnNativeApi.engine_driven_schedule", Api.ENGINE_DRIVEN_SCHEDULE),
                entry("RgnNativeApi.action_trajectory_create", Api.ACTION_TRAJECTORY_CREATE),
                entry("RgnNativeApi.action_trajectory_destroy", Api.ACTION_TRAJECTORY_DESTROY),
                entry("RgnNativeApi.action_trajectory_sample", Api.ACTION_TRAJECTORY_SAMPLE),
                entry("RgnNativeApi.action_trajectory_custom", Api.ACTION_TRAJECTORY_CUSTOM),
                entry("RgnNativeApi.engine_capture_playback", Api.ENGINE_CAPTURE_PLAYBACK),
                entry("RgnNativeApi.playback_destroy", Api.PLAYBACK_DESTROY),
                entry("RgnNativeApi.playback_update", Api.PLAYBACK_UPDATE),
                entry("RgnNativeApi.playback_status", Api.PLAYBACK_STATUS),
                entry("RgnNativeApi.playback_capture_action", Api.PLAYBACK_CAPTURE_ACTION),
                entry("RgnNativeApi.playback_complete_action", Api.PLAYBACK_COMPLETE_ACTION),
                entry("RgnNativeApi.playback_motion_plan", Api.PLAYBACK_MOTION_PLAN),
                entry("RgnNativeApi.action_trajectory_reserved_step", Api.ACTION_TRAJECTORY_RESERVED_STEP),
                entry("RgnNativeApi.action_trajectory_advance", Api.ACTION_TRAJECTORY_ADVANCE),
                entry("RgnNativeApi.action_trajectory_schedule", Api.ACTION_TRAJECTORY_SCHEDULE),
                entry("RgnActionTrajectoryCallbacks.size", ActionTrajectoryCallbacks.SIZE),
                entry("RgnActionTrajectoryCallbacks.duration", ActionTrajectoryCallbacks.DURATION),
                entry("RgnActionTrajectoryCallbacks.user_data", ActionTrajectoryCallbacks.USER_DATA),
                entry("RgnActionTrajectoryCallbacks.sample", ActionTrajectoryCallbacks.SAMPLE),
                entry("RgnActionTrajectoryCallbacks.retain", ActionTrajectoryCallbacks.RETAIN),
                entry("RgnActionTrajectoryCallbacks.release", ActionTrajectoryCallbacks.RELEASE),
                entry("RgnDrivenInput.size", DrivenInput.SIZE),
                entry("RgnDrivenInput.controller", DrivenInput.CONTROLLER),
                entry("RgnDrivenInput.model", DrivenInput.MODEL),
                entry("RgnDrivenInput.settings", DrivenInput.SETTINGS),
                entry("RgnDrivenInput.observed", DrivenInput.OBSERVED),
                entry("RgnDrivenMovement.size", DrivenMovement.SIZE),
                entry("RgnDrivenMovement.status", DrivenMovement.STATUS),
                entry("RgnDrivenMovement.next", DrivenMovement.NEXT),
                entry("RgnDrivenMovement.movement", DrivenMovement.MOVEMENT),
                entry("RgnDrivenMovement.model_steps", DrivenMovement.MODEL_STEPS),
                entry("RgnDrivenScheduleInfo.size", DrivenScheduleInfo.SIZE),
                entry("RgnDrivenScheduleInfo.path_status", DrivenScheduleInfo.PATH_STATUS),
                entry("RgnDrivenScheduleInfo.steps", DrivenScheduleInfo.STEPS),
                entry("RgnDrivenScheduleInfo.model_steps", DrivenScheduleInfo.MODEL_STEPS),
                entry("RgnDrivenScheduleInfo.point_count", DrivenScheduleInfo.POINT_COUNT),
                entry("RgnDrivenScheduleInfo.terminal", DrivenScheduleInfo.TERMINAL),
                entry("RgnPreparedTrafficAgent.size", PreparedTrafficAgent.SIZE),
                entry("RgnPreparedTrafficAgent.current", PreparedTrafficAgent.CURRENT),
                entry("RgnPreparedTrafficAgent.candidate", PreparedTrafficAgent.CANDIDATE),
                entry("RgnPreparedTrafficAgent.current_stamps", PreparedTrafficAgent.CURRENT_STAMPS),
                entry("RgnPreparedTrafficAgent.current_stamp_count", PreparedTrafficAgent.CURRENT_STAMP_COUNT),
                entry("RgnPreparedTrafficAgent.candidate_stamps", PreparedTrafficAgent.CANDIDATE_STAMPS),
                entry("RgnPreparedTrafficAgent.candidate_stamp_count", PreparedTrafficAgent.CANDIDATE_STAMP_COUNT),
                entry("RgnPreparedTrafficAgent.maximum_speed", PreparedTrafficAgent.MAXIMUM_SPEED),
                entry("RgnPreparedTrafficAgent.reserved", PreparedTrafficAgent.RESERVED),
                entry("RgnPreparedTrafficAgent.current_destination", PreparedTrafficAgent.CURRENT_DESTINATION),
                entry("RgnPreparedTrafficAgent.candidate_destination", PreparedTrafficAgent.CANDIDATE_DESTINATION),
                entry("RgnPreparedReservation.size", PreparedReservation.SIZE),
                entry("RgnPreparedReservation.body", PreparedReservation.BODY),
                entry("RgnPreparedReservation.observed", PreparedReservation.OBSERVED),
                entry("RgnPreparedReservation.schedule", PreparedReservation.SCHEDULE),
                entry("RgnPreparedReservation.points", PreparedReservation.POINTS),
                entry("RgnPreparedReservation.point_count", PreparedReservation.POINT_COUNT),
                entry("RgnPreparedReservation.can_wait", PreparedReservation.CAN_WAIT),
                entry("RgnPreparedReservation.reserved", PreparedReservation.RESERVED),
                entry("RgnNativeApi.reservations_publish_prepared", Api.RESERVATIONS_PUBLISH_PREPARED),
                entry("RgnDrivenReservationBody.size", DrivenReservationBody.SIZE),
                entry("RgnDrivenReservationBody.revision", DrivenReservationBody.REVISION),
                entry("RgnDrivenReservationBody.identity", DrivenReservationBody.IDENTITY),
                entry("RgnDrivenReservationBody.radius", DrivenReservationBody.RADIUS),
                entry("RgnDrivenReservationBody.center_offset", DrivenReservationBody.CENTER_OFFSET),
                entry("RgnReservedDrivenMovement.size", ReservedDrivenMovement.SIZE),
                entry("RgnReservedDrivenMovement.driven", ReservedDrivenMovement.DRIVEN),
                entry("RgnReservedDrivenMovement.reservation", ReservedDrivenMovement.RESERVATION),
                entry("RgnReservedDrivenMovement.waiting", ReservedDrivenMovement.WAITING),
                entry("RgnDrivenReservationAgent.size", DrivenReservationAgent.SIZE),
                entry("RgnDrivenReservationAgent.input", DrivenReservationAgent.INPUT),
                entry("RgnDrivenReservationAgent.body", DrivenReservationAgent.BODY),
                entry("RgnNativeApi.driven_step", Api.DRIVEN_STEP),
                entry("RgnNativeApi.driven_schedule", Api.DRIVEN_SCHEDULE),
                entry("RgnNativeApi.driven_reserved_step", Api.DRIVEN_RESERVED_STEP),
                entry("RgnNativeApi.driven_recover", Api.DRIVEN_RECOVER),
                entry("RgnMotionDriverSettings.size", MotionDriverSettings.SIZE),
                entry("RgnMotionDriverSettings.horizon", MotionDriverSettings.HORIZON),
                entry("RgnMotionDriverSettings.prediction_steps", MotionDriverSettings.PREDICTION_STEPS),
                entry("RgnMotionDriverSettings.sweeps", MotionDriverSettings.SWEEPS),
                entry("RgnMotionDriverSettings.orientation_weight", MotionDriverSettings.ORIENTATION_WEIGHT),
                entry("RgnMotionDriverSettings.angular_velocity_weight", MotionDriverSettings.ANGULAR_VELOCITY_WEIGHT),
                entry("RgnMotionDriverResult.size", MotionDriverResult.SIZE),
                entry("RgnMotionDriverResult.motion", MotionDriverResult.MOTION),
                entry("RgnMotionDriverResult.control", MotionDriverResult.CONTROL),
                entry("RgnMotionDriverResult.model_steps", MotionDriverResult.MODEL_STEPS),
                entry("RgnNativeApi.motion_model_registry_create", Api.MOTION_MODEL_REGISTRY_CREATE),
                entry("RgnNativeApi.motion_model_registry_destroy", Api.MOTION_MODEL_REGISTRY_DESTROY),
                entry("RgnNativeApi.motion_model_registry_register", Api.MOTION_MODEL_REGISTRY_REGISTER),
                entry("RgnNativeApi.motion_model_registry_unregister", Api.MOTION_MODEL_REGISTRY_UNREGISTER),
                entry("RgnNativeApi.motion_model_registry_resolve", Api.MOTION_MODEL_REGISTRY_RESOLVE),
                entry("RgnNativeApi.motion_model_registry_copy_ids", Api.MOTION_MODEL_REGISTRY_COPY_IDS),
                entry("RgnNativeApi.motion_model_copy_name", Api.MOTION_MODEL_COPY_NAME),
                entry("RgnNativeApi.motion_model_registry_clear", Api.MOTION_MODEL_REGISTRY_CLEAR),
                entry("RgnNativeApi.smoothing_strategy_create", Api.SMOOTHING_STRATEGY_CREATE),
                entry("RgnNativeApi.smoothing_strategy_destroy", Api.SMOOTHING_STRATEGY_DESTROY),
                entry("RgnNativeApi.trajectory_create_custom", Api.TRAJECTORY_CREATE_CUSTOM),
                entry("RgnNativeApi.movement_set_trajectory_custom", Api.MOVEMENT_SET_TRAJECTORY_CUSTOM),
                entry("RgnQueryPolicyContext.size", QueryPolicyContext.SIZE),
                entry("RgnQueryPolicyContext.domain", QueryPolicyContext.DOMAIN),
                entry("RgnQueryPolicyContext.source", QueryPolicyContext.SOURCE),
                entry("RgnQueryPolicyContext.revision", QueryPolicyContext.REVISION),
                entry("RgnQueryPolicyContext.reference_frame", QueryPolicyContext.REFERENCE_FRAME),
                entry("RgnQueryPolicyContext.frame_revision", QueryPolicyContext.FRAME_REVISION),
                entry("RgnQueryPolicyContext.from", QueryPolicyContext.FROM),
                entry("RgnQueryPolicyContext.to", QueryPolicyContext.TO),
                entry("RgnQueryPolicyContext.from_reference", QueryPolicyContext.FROM_REFERENCE),
                entry("RgnQueryPolicyContext.to_reference", QueryPolicyContext.TO_REFERENCE),
                entry("RgnQueryPolicyContext.operation", QueryPolicyContext.OPERATION),
                entry("RgnQueryPolicyContext.default_value", QueryPolicyContext.DEFAULT_VALUE),
                entry("RgnQueryPolicySettings.size", QueryPolicySettings.SIZE),
                entry("RgnQueryPolicySettings.operations", QueryPolicySettings.OPERATIONS),
                entry("RgnQueryPolicySettings.reserved", QueryPolicySettings.RESERVED),
                entry("RgnQueryPolicySettings.user_data", QueryPolicySettings.USER_DATA),
                entry("RgnQueryPolicySettings.evaluate", QueryPolicySettings.EVALUATE),
                entry("RgnQueryPolicySettings.retain", QueryPolicySettings.RETAIN),
                entry("RgnQueryPolicySettings.release", QueryPolicySettings.RELEASE),
                entry("RgnNavigationPathQuery.custom_policy", PathQuery.CUSTOM_POLICY),
                entry("RgnNativeApi.query_policy_create", Api.QUERY_POLICY_CREATE),
                entry("RgnNativeApi.query_policy_destroy", Api.QUERY_POLICY_DESTROY),
                entry("RgnNativeApi.query_capabilities", Api.QUERY_CAPABILITIES),
                entry("RgnNativeApi.engine_query_capabilities", Api.ENGINE_QUERY_CAPABILITIES),
                entry("RgnInspectionInfo.work_items", InspectionInfo.WORK_ITEMS),
                entry("RgnInspectionInfo.size", InspectionInfo.SIZE),
                entry("RgnInspectionInfo.status", InspectionInfo.STATUS),
                entry("RgnInspectionInfo.supported_layers", InspectionInfo.SUPPORTED_LAYERS),
                entry("RgnInspectionInfo.available_layers", InspectionInfo.AVAILABLE_LAYERS),
                entry("RgnInspectionInfo.truncated_layers", InspectionInfo.TRUNCATED_LAYERS),
                entry("RgnInspectionInfo.domain", InspectionInfo.DOMAIN),
                entry("RgnInspectionInfo.source", InspectionInfo.SOURCE),
                entry("RgnInspectionInfo.revision", InspectionInfo.REVISION),
                entry("RgnInspectionInfo.reference_frame", InspectionInfo.REFERENCE_FRAME),
                entry("RgnInspectionInfo.frame_revision", InspectionInfo.FRAME_REVISION),
                entry("RgnInspectionInfo.primitive_count", InspectionInfo.PRIMITIVE_COUNT),
                entry("RgnInspectionPrimitive.size", InspectionPrimitive.SIZE),
                entry("RgnInspectionPrimitive.kind", InspectionPrimitive.KIND),
                entry("RgnInspectionPrimitive.layer", InspectionPrimitive.LAYER),
                entry("RgnInspectionPrimitive.reference", InspectionPrimitive.REFERENCE),
                entry("RgnInspectionPrimitive.source", InspectionPrimitive.SOURCE),
                entry("RgnInspectionPrimitive.region", InspectionPrimitive.REGION),
                entry("RgnInspectionPrimitive.reserved", InspectionPrimitive.RESERVED),
                entry("RgnInspectionPrimitive.points", InspectionPrimitive.POINTS),
                entry("RgnNativeApi.volume_inspect", Api.VOLUME_INSPECT),
                entry("RgnNativeApi.ground_inspect", Api.GROUND_INSPECT),
                entry("RgnNativeApi.engine_inspect", Api.ENGINE_INSPECT),
                entry("RgnNativeApi.inspection_destroy", Api.INSPECTION_DESTROY),
                entry("RgnNativeApi.inspection_get_info", Api.INSPECTION_GET_INFO),
                entry("RgnNativeApi.inspection_get_primitive", Api.INSPECTION_GET_PRIMITIVE),
                entry("RgnNativeApi.streaming_residency", Api.STREAMING_RESIDENCY),
                entry("RgnNativeApi.streaming_residency_hint", Api.STREAMING_RESIDENCY_HINT),
                entry("RgnNativeApi.streaming_invoker_velocity", Api.STREAMING_INVOKER_VELOCITY),
                entry("RgnNativeApi.surface_streaming_residency", Api.SURFACE_STREAMING_RESIDENCY),
                entry("RgnNativeApi.surface_streaming_residency_hint", Api.SURFACE_STREAMING_RESIDENCY_HINT),
                entry("RgnNativeApi.surface_streaming_invoker_velocity", Api.SURFACE_STREAMING_INVOKER_VELOCITY),
                entry("RgnNavigationResidencySettings.size", NavigationResidencySettings.SIZE),
                entry(
                        "RgnNavigationResidencySettings.prediction_seconds",
                        NavigationResidencySettings.PREDICTION_SECONDS),
                entry(
                        "RgnNavigationResidencySettings.retention_distance",
                        NavigationResidencySettings.RETENTION_DISTANCE),
                entry(
                        "RgnNavigationResidencySettings.rebuild_cost_weight",
                        NavigationResidencySettings.REBUILD_COST_WEIGHT),
                entry(
                        "RgnNavigationResidencySettings.evict_under_pressure",
                        NavigationResidencySettings.EVICT_UNDER_PRESSURE),
                entry("RgnNavigationResidencyHint.size", NavigationResidencyHint.SIZE),
                entry("RgnNavigationResidencyHint.rebuild_cost_ms", NavigationResidencyHint.REBUILD_COST_MS),
                entry("RgnNavigationResidencyHint.pinned", NavigationResidencyHint.PINNED),
                entry("RgnNativeApi.reservations_preview_catalog", Api.RESERVATIONS_PREVIEW_CATALOG),
                entry("RgnNativeApi.reservations_publish_catalog", Api.RESERVATIONS_PUBLISH_CATALOG),
                entry("RgnNativeApi.engine_replan_catalog", Api.ENGINE_REPLAN_CATALOG),
                entry("RgnNativeApi.engine_navigate_catalog", Api.ENGINE_NAVIGATE_CATALOG),
                entry("RgnPreparedReservationCatalog.size", PreparedReservationCatalog.SIZE),
                entry("RgnPreparedReservationCatalog.routes", PreparedReservationCatalog.ROUTES),
                entry("RgnPreparedReservationCatalog.route_count", PreparedReservationCatalog.ROUTE_COUNT),
                entry("RgnPreparedReservationCatalog.destination", PreparedReservationCatalog.DESTINATION),
                entry("RgnReservationCatalogDestination.size", ReservationCatalogDestination.SIZE),
                entry("RgnReservationCatalogDestination.position", ReservationCatalogDestination.POSITION),
                entry("RgnReservationCatalogDestination.tolerance", ReservationCatalogDestination.TOLERANCE),
                entry("RgnReservationRouteCatalogSettings.size", ReservationRouteCatalogSettings.SIZE),
                entry("RgnReservationRouteCatalogSettings.struct_size", ReservationRouteCatalogSettings.STRUCT_SIZE),
                entry(
                        "RgnReservationRouteCatalogSettings.struct_version",
                        ReservationRouteCatalogSettings.STRUCT_VERSION),
                entry("RgnReservationRouteCatalogSettings.algorithm", ReservationRouteCatalogSettings.ALGORITHM),
                entry(
                        "RgnReservationRouteCatalogSettings.exclusion_radius",
                        ReservationRouteCatalogSettings.EXCLUSION_RADIUS),
                entry(
                        "RgnReservationRouteCatalogSettings.maximum_routes",
                        ReservationRouteCatalogSettings.MAXIMUM_ROUTES),
                entry(
                        "RgnReservationRouteCatalogSettings.maximum_bytes",
                        ReservationRouteCatalogSettings.MAXIMUM_BYTES),
                entry("RgnReservationCatalogBuffer.size", ReservationCatalogBuffer.SIZE),
                entry("RgnReservationCatalogBuffer.struct_size", ReservationCatalogBuffer.STRUCT_SIZE),
                entry("RgnReservationCatalogBuffer.struct_version", ReservationCatalogBuffer.STRUCT_VERSION),
                entry("RgnReservationCatalogBuffer.recovery", ReservationCatalogBuffer.RECOVERY),
                entry("RgnReservationCatalogBuffer.selected_routes", ReservationCatalogBuffer.SELECTED_ROUTES),
                entry("RgnReservationCatalogBuffer.selected_capacity", ReservationCatalogBuffer.SELECTED_CAPACITY),
                entry("RgnReservationCatalogBuffer.selected_count", ReservationCatalogBuffer.SELECTED_COUNT),
                entry(
                        "RgnReservationCatalogBuffer.high_level_admissions",
                        ReservationCatalogBuffer.HIGH_LEVEL_ADMISSIONS),
                entry("RgnReservationCatalogBuffer.expansions", ReservationCatalogBuffer.EXPANSIONS),
                entry("RgnReservationCatalogBuffer.conflict_witnesses", ReservationCatalogBuffer.CONFLICT_WITNESSES),
                entry("RgnReservationCatalogBuffer.peak_admitted_bytes", ReservationCatalogBuffer.PEAK_ADMITTED_BYTES),
                entry(
                        "RgnReservationCatalogBuffer.total_arrival_seconds",
                        ReservationCatalogBuffer.TOTAL_ARRIVAL_SECONDS),
                entry("RgnReservationCatalogBuffer.fine_queries", ReservationCatalogBuffer.FINE_QUERIES),
                entry("RgnReservationCatalogBuffer.prepared_routes", ReservationCatalogBuffer.PREPARED_ROUTES),
                entry("RgnReservationCatalogBuffer.prepared_agents", ReservationCatalogBuffer.PREPARED_AGENTS),
                entry("RgnReservationCatalogBuffer.supplied_points", ReservationCatalogBuffer.SUPPLIED_POINTS),
                entry("RgnReservationCatalogBuffer.point_limited", ReservationCatalogBuffer.POINT_LIMITED),
                entry(
                        "RgnReservationCatalogBuffer.peak_retained_preparation_bytes",
                        ReservationCatalogBuffer.PEAK_RETAINED_PREPARATION_BYTES),
                entry("RgnNativeApi.size", Size.NATIVE_API),
                entry("RgnNativeApi.abi_major", Api.ABI_MAJOR),
                entry("RgnNativeApi.abi_minor", Api.ABI_MINOR),
                entry("RgnNativeApi.api_version", Api.API_VERSION),
                entry("RgnNativeApi.get_version", Api.GET_VERSION),
                entry("RgnNativeApi.get_last_error", Api.GET_LAST_ERROR),
                entry("RgnNativeApi.volume_create", Api.VOLUME_CREATE),
                entry("RgnNativeApi.volume_destroy", Api.VOLUME_DESTROY),
                entry("RgnNativeApi.volume_id", Api.VOLUME_ID),
                entry("RgnNativeApi.volume_set_occupied", Api.VOLUME_SET_OCCUPIED),
                entry("RgnNativeApi.path_find", Api.PATH_FIND),
                entry("RgnNativeApi.path_destroy", Api.PATH_DESTROY),
                entry("RgnNativeApi.path_get_count", Api.PATH_GET_COUNT),
                entry("RgnNativeApi.path_get_point", Api.PATH_GET_POINT),
                entry("RgnNativeApi.path_get_info", Api.PATH_GET_INFO),
                entry("RgnNativeApi.world_create", Api.WORLD_CREATE),
                entry("RgnNativeApi.world_destroy", Api.WORLD_DESTROY),
                entry("RgnNativeApi.world_add_volume", Api.WORLD_ADD_VOLUME),
                entry("RgnNativeApi.world_remove_volume", Api.WORLD_REMOVE_VOLUME),
                entry("RgnNativeApi.world_capture_snapshot", Api.WORLD_CAPTURE_SNAPSHOT),
                entry("RgnNativeApi.snapshot_destroy", Api.SNAPSHOT_DESTROY),
                entry("RgnNativeApi.snapshot_get_info", Api.SNAPSHOT_GET_INFO),
                entry("RgnNativeApi.snapshot_find_path", Api.SNAPSHOT_FIND_PATH),
                entry("RgnNativeApi.scheduler_create", Api.SCHEDULER_CREATE),
                entry("RgnNativeApi.scheduler_destroy", Api.SCHEDULER_DESTROY),
                entry("RgnNativeApi.scheduler_submit", Api.SCHEDULER_SUBMIT),
                entry("RgnNativeApi.scheduler_get_stats", Api.SCHEDULER_GET_STATS),
                entry("RgnNativeApi.query_destroy", Api.QUERY_DESTROY),
                entry("RgnNativeApi.query_id", Api.QUERY_ID),
                entry("RgnNativeApi.query_state", Api.QUERY_STATE),
                entry("RgnNativeApi.query_cancel", Api.QUERY_CANCEL),
                entry("RgnNativeApi.query_wait", Api.QUERY_WAIT),
                entry("RgnNativeApi.query_get_result", Api.QUERY_GET_RESULT),
                entry("RgnNativeApi.trajectory_create", Api.TRAJECTORY_CREATE),
                entry("RgnNativeApi.trajectory_destroy", Api.TRAJECTORY_DESTROY),
                entry("RgnNativeApi.trajectory_get_info", Api.TRAJECTORY_GET_INFO),
                entry("RgnNativeApi.trajectory_sample", Api.TRAJECTORY_SAMPLE),
                entry("RgnNativeApi.movement_create", Api.MOVEMENT_CREATE),
                entry("RgnNativeApi.movement_destroy", Api.MOVEMENT_DESTROY),
                entry("RgnNativeApi.movement_set_path", Api.MOVEMENT_SET_PATH),
                entry("RgnNativeApi.movement_set_trajectory", Api.MOVEMENT_SET_TRAJECTORY),
                entry("RgnNativeApi.movement_update", Api.MOVEMENT_UPDATE),
                entry("RgnNativeApi.movement_clear", Api.MOVEMENT_CLEAR),
                entry("RgnNativeApi.volume_replace_occupied", Api.VOLUME_REPLACE_OCCUPIED),
                entry("RgnNativeApi.ground_create", Api.GROUND_CREATE),
                entry("RgnNativeApi.ground_destroy", Api.GROUND_DESTROY),
                entry("RgnNativeApi.ground_get_info", Api.GROUND_GET_INFO),
                entry("RgnNativeApi.ground_find_path", Api.GROUND_FIND_PATH),
                entry("RgnNativeApi.ground_capture_debug", Api.GROUND_CAPTURE_DEBUG),
                entry("RgnNativeApi.ground_debug_destroy", Api.GROUND_DEBUG_DESTROY),
                entry("RgnNativeApi.ground_debug_get_info", Api.GROUND_DEBUG_GET_INFO),
                entry("RgnNativeApi.ground_debug_get_tile", Api.GROUND_DEBUG_GET_TILE),
                entry("RgnNativeApi.ground_debug_get_polygon", Api.GROUND_DEBUG_GET_POLYGON),
                entry("RgnNativeApi.ground_debug_get_link", Api.GROUND_DEBUG_GET_LINK),
                entry("RgnNativeApi.engine_create", Api.ENGINE_CREATE),
                entry("RgnNativeApi.engine_destroy", Api.ENGINE_DESTROY),
                entry("RgnNativeApi.engine_add_volume", Api.ENGINE_ADD_VOLUME),
                entry("RgnNativeApi.engine_build_surface", Api.ENGINE_BUILD_SURFACE),
                entry("RgnNativeApi.engine_build_ground", Api.ENGINE_BUILD_GROUND),
                entry("RgnNativeApi.engine_remove_region", Api.ENGINE_REMOVE_REGION),
                entry("RgnNativeApi.engine_agent_create", Api.ENGINE_AGENT_CREATE),
                entry("RgnNativeApi.engine_agent_destroy", Api.ENGINE_AGENT_DESTROY),
                entry("RgnNativeApi.engine_navigate", Api.ENGINE_NAVIGATE),
                entry("RgnNativeApi.engine_cancel", Api.ENGINE_CANCEL),
                entry("RgnNativeApi.engine_update", Api.ENGINE_UPDATE),
                entry("RgnNativeApi.engine_update_action", Api.ENGINE_UPDATE_ACTION),
                entry("RgnNativeApi.reservations_compare_prepared", Api.RESERVATIONS_COMPARE_PREPARED),
                entry("RgnNativeApi.engine_set_braking", Api.ENGINE_SET_BRAKING),
                entry("RgnNativeApi.provider_routes_create", Api.PROVIDER_ROUTES_CREATE),
                entry("RgnNativeApi.provider_routes_destroy", Api.PROVIDER_ROUTES_DESTROY),
                entry("RgnNativeApi.provider_routes_find", Api.PROVIDER_ROUTES_FIND),
                entry("RgnNativeApi.provider_routes_field", Api.PROVIDER_ROUTES_FIELD),
                entry("RgnNativeApi.provider_routes_info", Api.PROVIDER_ROUTES_INFO),
                entry("RgnNativeApi.provider_routes_clear", Api.PROVIDER_ROUTES_CLEAR),
                entry("RgnNativeApi.domain_routes_provider_info", Api.DOMAIN_ROUTES_PROVIDER_INFO),
                entry("RgnNativeApi.provider_routes_source", Api.PROVIDER_ROUTES_SOURCE),
                entry("RgnNativeApi.provider_routes_copy", Api.PROVIDER_ROUTES_COPY),
                entry("RgnNativeApi.flow_copy_positions", Api.FLOW_COPY_POSITIONS),
                entry("RgnNativeApi.formation_next", Api.FORMATION_NEXT),
                entry("RgnNativeApi.engine_traffic_playback", Api.ENGINE_TRAFFIC_PLAYBACK),
                entry("RgnNativeApi.engine_formation_playback", Api.ENGINE_FORMATION_PLAYBACK),
                entry("RgnNativeApi.engine_replan_playback", Api.ENGINE_REPLAN_PLAYBACK),
                entry("RgnNativeApi.engine_recover_playback", Api.ENGINE_RECOVER_PLAYBACK),
                entry("RgnNativeApi.playback_schedule", Api.PLAYBACK_SCHEDULE),
                entry("RgnNativeApi.domain_routes_create", Api.DOMAIN_ROUTES_CREATE),
                entry("RgnNativeApi.domain_routes_destroy", Api.DOMAIN_ROUTES_DESTROY),
                entry("RgnNativeApi.domain_routes_clear", Api.DOMAIN_ROUTES_CLEAR),
                entry("RgnNativeApi.domain_routes_info", Api.DOMAIN_ROUTES_INFO),
                entry("RgnNativeApi.engine_set_domain_routes", Api.ENGINE_SET_DOMAIN_ROUTES),
                entry("RgnNativeApi.engine_get_status", Api.ENGINE_GET_STATUS),
                entry("RgnNativeApi.engine_get_route", Api.ENGINE_GET_ROUTE),
                entry("RgnNativeApi.engine_capture_ground_debug", Api.ENGINE_CAPTURE_GROUND_DEBUG),
                entry("RgnNativeApi.engine_get_ground_info", Api.ENGINE_GET_GROUND_INFO),
                entry("RgnNativeApi.engine_navigate_query", Api.ENGINE_NAVIGATE_QUERY),
                entry("RgnNativeApi.engine_build_volume", Api.ENGINE_BUILD_VOLUME),
                entry("RgnNativeApi.engine_connect_regions", Api.ENGINE_CONNECT_REGIONS),
                entry("RgnNativeApi.engine_build_ground_stream", Api.ENGINE_BUILD_GROUND_STREAM),
                entry("RgnNativeApi.engine_synchronize_ground_stream", Api.ENGINE_SYNCHRONIZE_GROUND_STREAM),
                entry("RgnNativeApi.movement_get_progress", Api.MOVEMENT_GET_PROGRESS),
                entry("RgnNativeApi.engine_navigate_async", Api.ENGINE_NAVIGATE_ASYNC),
                entry("RgnNativeApi.engine_navigate_through", Api.ENGINE_NAVIGATE_THROUGH),
                entry("RgnNativeApi.engine_append_destination", Api.ENGINE_APPEND_DESTINATION),
                entry("RgnNativeApi.engine_request_destroy", Api.ENGINE_REQUEST_DESTROY),
                entry("RgnNativeApi.engine_request_id", Api.ENGINE_REQUEST_ID),
                entry("RgnNativeApi.engine_request_state", Api.ENGINE_REQUEST_STATE),
                entry("RgnNativeApi.engine_request_cancel", Api.ENGINE_REQUEST_CANCEL),
                entry("RgnNativeApi.engine_request_wait", Api.ENGINE_REQUEST_WAIT),
                entry("RgnNativeApi.engine_request_get_result", Api.ENGINE_REQUEST_GET_RESULT),
                entry("RgnNativeApi.engine_notify_changed", Api.ENGINE_NOTIFY_CHANGED),
                entry("RgnNativeApi.engine_get_runtime_stats", Api.ENGINE_GET_RUNTIME_STATS),
                entry("RgnNativeApi.engine_observe_temporary_obstacle", Api.ENGINE_OBSERVE_TEMPORARY_OBSTACLE),
                entry("RgnNativeApi.engine_remove_temporary_obstacle", Api.ENGINE_REMOVE_TEMPORARY_OBSTACLE),
                entry("RgnNativeApi.engine_get_motion_plan", Api.ENGINE_GET_MOTION_PLAN),
                entry("RgnNativeApi.motion_plan_destroy", Api.MOTION_PLAN_DESTROY),
                entry("RgnNativeApi.motion_plan_get_info", Api.MOTION_PLAN_GET_INFO),
                entry("RgnNativeApi.motion_plan_sample", Api.MOTION_PLAN_SAMPLE),
                entry("RgnNativeApi.motion_plan_get_path", Api.MOTION_PLAN_GET_PATH),
                entry("RgnNativeApi.motion_plan_get_diagnostics", Api.MOTION_PLAN_GET_DIAGNOSTICS),
                entry("RgnNativeApi.motion_plan_get_segment_count", Api.MOTION_PLAN_GET_SEGMENT_COUNT),
                entry("RgnNativeApi.motion_plan_get_segment", Api.MOTION_PLAN_GET_SEGMENT),
                entry("RgnNativeApi.motion_plan_get_departure", Api.MOTION_PLAN_GET_DEPARTURE),
                entry("RgnNativeApi.motion_plan_get_departure_guide_point", Api.MOTION_PLAN_GET_DEPARTURE_GUIDE_POINT),
                entry("RgnNativeApi.path_get_corridor_count", Api.PATH_GET_CORRIDOR_COUNT),
                entry("RgnNativeApi.path_capture_corridor", Api.PATH_CAPTURE_CORRIDOR),
                entry("RgnNativeApi.corridor_destroy", Api.CORRIDOR_DESTROY),
                entry("RgnNativeApi.corridor_get_info", Api.CORRIDOR_GET_INFO),
                entry("RgnNativeApi.corridor_copy_vertices", Api.CORRIDOR_COPY_VERTICES),
                entry("RgnNativeApi.corridor_copy_triangles", Api.CORRIDOR_COPY_TRIANGLES),
                entry("RgnNativeApi.corridor_copy_cells", Api.CORRIDOR_COPY_CELLS),
                entry("RgnNativeApi.engine_register_external_action", Api.ENGINE_REGISTER_EXTERNAL_ACTION),
                entry("RgnNativeApi.engine_unregister_external_action", Api.ENGINE_UNREGISTER_EXTERNAL_ACTION),
                entry("RgnNativeApi.engine_capture_pending_action", Api.ENGINE_CAPTURE_PENDING_ACTION),
                entry("RgnNativeApi.action_destroy", Api.ACTION_DESTROY),
                entry("RgnNativeApi.action_get_info", Api.ACTION_GET_INFO),
                entry("RgnNativeApi.action_copy_guide_points", Api.ACTION_COPY_GUIDE_POINTS),
                entry("RgnNativeApi.engine_complete_action", Api.ENGINE_COMPLETE_ACTION),
                entry("RgnNativeApi.engine_get_ground_stream_state", Api.ENGINE_GET_GROUND_STREAM_STATE),
                entry("RgnNativeApi.engine_connect_guided_regions", Api.ENGINE_CONNECT_GUIDED_REGIONS),
                entry("RgnNativeApi.engine_build_ground_lod", Api.ENGINE_BUILD_GROUND_LOD),
                entry("RgnNativeApi.steering_evaluate", Api.STEERING_EVALUATE),
                entry("RgnNativeApi.trajectory_create_configured", Api.TRAJECTORY_CREATE_CONFIGURED),
                entry("RgnNativeApi.movement_set_trajectory_configured", Api.MOVEMENT_SET_TRAJECTORY_CONFIGURED),
                entry("RgnGroundLodLevelRequest.size", Size.GROUND_LOD_LEVEL_REQUEST),
                entry("RgnGroundLodLevelRequest.ground", GroundLodLevelRequest.GROUND),
                entry("RgnGroundLodLevelRequest.streaming", GroundLodLevelRequest.STREAMING),
                entry("RgnGroundLodLevelRequest.output_region", GroundLodLevelRequest.OUTPUT_REGION),
                entry("RgnGroundLodLevelRequest.output_update", GroundLodLevelRequest.OUTPUT_UPDATE),
                entry("RgnGroundLodResultInfo.size", Size.GROUND_LOD_RESULT_INFO),
                entry("RgnGroundLodResultInfo.stage", GroundLodResultInfo.STAGE),
                entry("RgnGroundLodResultInfo.reserved", GroundLodResultInfo.RESERVED),
                entry("RgnGroundLodResultInfo.failed_level", GroundLodResultInfo.FAILED_LEVEL),
                entry("RgnGroundLodResultInfo.attempted_level_count", GroundLodResultInfo.ATTEMPTED_LEVEL_COUNT),
                entry("RgnGroundLodResultInfo.input_triangle_count", GroundLodResultInfo.INPUT_TRIANGLE_COUNT),
                entry("RgnTrajectoryConstraintStamp.size", Size.TRAJECTORY_CONSTRAINT_STAMP),
                entry("RgnTrajectoryConstraintStamp.domain", CollisionStamp.DOMAIN),
                entry("RgnTrajectoryConstraintStamp.source", CollisionStamp.SOURCE),
                entry("RgnTrajectoryConstraintStamp.revision", CollisionStamp.REVISION),
                entry("RgnTrajectoryConstraint.preferred_room", Collision.PREFERRED_ROOM),
                entry("RgnTrajectoryConstraint.classify_segment", Collision.CLASSIFY_SEGMENT),
                entry("RgnNavigationProviderSettings.inspect", ProviderSettings.INSPECT),
                entry("RgnNavigationProviderSettings.capture_constraint", ProviderSettings.CAPTURE_CONSTRAINT),
                entry("RgnTrajectoryConstraint.size", Size.TRAJECTORY_CONSTRAINT),
                entry("RgnTrajectoryConstraint.user_data", Collision.USER_DATA),
                entry("RgnTrajectoryConstraint.stamp", Collision.STAMP),
                entry("RgnTrajectoryConstraint.contains", Collision.CONTAINS),
                entry("RgnTrajectoryConstraint.permits_segment", Collision.PERMITS_SEGMENT),
                entry("RgnNavigationActionPolicy.size", Size.ACTION_POLICY),
                entry("RgnNavigationActionPolicy.capacity", ActionPolicy.CAPACITY),
                entry("RgnNavigationActionPolicy.timeout_seconds", ActionPolicy.TIMEOUT_SECONDS),
                entry("RgnNavigationActionPolicy.reserved", ActionPolicy.RESERVED),
                entry("RgnNavigationActionPolicy.require_landing_support", ActionPolicy.REQUIRE_LANDING_SUPPORT),
                entry("RgnNavigationActionInfo.size", Size.ACTION_INFO),
                entry("RgnNavigationActionInfo.execution_id", ActionInfo.EXECUTION_ID),
                entry("RgnNavigationActionInfo.request_id", ActionInfo.REQUEST_ID),
                entry("RgnNavigationActionInfo.elapsed_seconds", ActionInfo.ELAPSED_SECONDS),
                entry("RgnNavigationActionInfo.timeout_seconds", ActionInfo.TIMEOUT_SECONDS),
                entry("RgnNavigationActionInfo.segment_index", ActionInfo.SEGMENT_INDEX),
                entry("RgnNavigationActionInfo.require_landing_support", ActionInfo.REQUIRE_LANDING_SUPPORT),
                entry("RgnNavigationActionInfo.braking_requested", ActionInfo.BRAKING_REQUESTED),
                entry("RgnNavigationCorridorInfo.size", Size.CORRIDOR_INFO),
                entry("RgnNavigationCorridorInfo.domain", CorridorInfo.DOMAIN),
                entry("RgnNavigationCorridorInfo.source", CorridorInfo.SOURCE),
                entry("RgnNavigationCorridorInfo.first_path_point", CorridorInfo.FIRST_PATH_POINT),
                entry("RgnNavigationCorridorInfo.last_path_point", CorridorInfo.LAST_PATH_POINT),
                entry("RgnNavigationCorridorInfo.vertex_count", CorridorInfo.VERTEX_COUNT),
                entry("RgnNavigationCorridorInfo.triangle_count", CorridorInfo.TRIANGLE_COUNT),
                entry("RgnNavigationCorridorInfo.cell_count", CorridorInfo.CELL_COUNT),
                entry("RgnNavigationCorridorInfo.storage_bytes", CorridorInfo.STORAGE_BYTES),
                entry("RgnNavigationCorridorInfo.baked_agent_radius", CorridorInfo.BAKED_AGENT_RADIUS),
                entry("RgnNavigationCorridorInfo.baked_agent_height", CorridorInfo.BAKED_AGENT_HEIGHT),
                entry("RgnNavigationCorridorInfo.baked_vertical_resolution", CorridorInfo.BAKED_VERTICAL_RESOLUTION),
                entry("RgnNavigationCorridorInfo.geometry", CorridorInfo.GEOMETRY),
                entry("RgnNavigationCorridorInfo.revision", CorridorInfo.REVISION),
                entry("RgnNavigationCorridorInfo.reference_frame", CorridorInfo.REFERENCE_FRAME),
                entry("RgnNavigationCorridorInfo.frame_revision", CorridorInfo.FRAME_REVISION),
                entry("RgnNavigationCorridorCell.size", Size.CORRIDOR_CELL),
                entry("RgnNavigationCorridorCell.reference", CorridorCell.REFERENCE),
                entry("RgnNavigationCorridorCell.first_vertex", CorridorCell.FIRST_VERTEX),
                entry("RgnNavigationCorridorCell.boundary_vertex_count", CorridorCell.BOUNDARY_VERTEX_COUNT),
                entry("RgnNavigationCorridorCell.vertex_count", CorridorCell.VERTEX_COUNT),
                entry("RgnNavigationCorridorCell.first_triangle", CorridorCell.FIRST_TRIANGLE),
                entry("RgnNavigationCorridorCell.triangle_count", CorridorCell.TRIANGLE_COUNT),
                entry("RgnNavigationCorridorCell.transition", CorridorCell.TRANSITION),
                entry("RgnNavigationCorridorTriangle.size", Size.CORRIDOR_TRIANGLE),
                entry("RgnNavigationCorridorTriangle.vertices", CorridorTriangle.VERTICES),
                entry("RgnNavigationEngineHandle.index", EngineHandle.INDEX),
                entry("RgnNavigationEngineHandle.generation", EngineHandle.GENERATION),
                entry(
                        "RgnNavigationEngineCreateInfo.maximum_diagnostic_records",
                        EngineCreateInfo.MAXIMUM_DIAGNOSTIC_RECORDS),
                entry("RgnNavigationEngineCreateInfo.worker_count", EngineCreateInfo.WORKER_COUNT),
                entry("RgnNavigationEngineCreateInfo.maximum_queued_jobs", EngineCreateInfo.MAXIMUM_QUEUED_JOBS),
                entry("RgnNavigationEngineCreateInfo.maximum_cached_paths", EngineCreateInfo.MAXIMUM_CACHED_PATHS),
                entry(
                        "RgnNavigationEngineCreateInfo.maximum_cached_path_bytes",
                        EngineCreateInfo.MAXIMUM_CACHED_PATH_BYTES),
                entry("RgnNavigationEngineCreateInfo.maximum_retained_bytes", EngineCreateInfo.MAXIMUM_RETAINED_BYTES),
                entry("RgnNavigationEngineCreateInfo.local_rebuild_priority", EngineCreateInfo.LOCAL_REBUILD_PRIORITY),
                entry(
                        "RgnNavigationEngineCreateInfo.near_agent_priority_boost",
                        EngineCreateInfo.NEAR_AGENT_PRIORITY_BOOST),
                entry("RgnNavigationEngineCreateInfo.near_agent_distance", EngineCreateInfo.NEAR_AGENT_DISTANCE),
                entry(
                        "RgnNavigationEngineCreateInfo.stationary_obstacle_speed",
                        EngineCreateInfo.STATIONARY_OBSTACLE_SPEED),
                entry(
                        "RgnNavigationEngineCreateInfo.stationary_obstacle_seconds",
                        EngineCreateInfo.STATIONARY_OBSTACLE_SECONDS),
                entry(
                        "RgnNavigationEngineCreateInfo.temporary_obstacle_padding",
                        EngineCreateInfo.TEMPORARY_OBSTACLE_PADDING),
                entry(
                        "RgnSurfaceNavigationSettings.maximum_projection_distance",
                        SurfaceSettings.MAXIMUM_PROJECTION_DISTANCE),
                entry("RgnSurfaceNavigationSettings.maximum_triangles", SurfaceSettings.MAXIMUM_TRIANGLES),
                entry("RgnSurfaceNavigationSettings.maximum_edges", SurfaceSettings.MAXIMUM_EDGES),
                entry("RgnNavigationEngineRegionInfo.handle", EngineRegionInfo.HANDLE),
                entry("RgnNavigationEngineRegionInfo.domain", EngineRegionInfo.DOMAIN),
                entry("RgnNavigationEngineRegionInfo.bounds", EngineRegionInfo.BOUNDS),
                entry("RgnNavigationConnection.from_region", NavigationConnection.FROM_REGION),
                entry("RgnNavigationConnection.to_region", NavigationConnection.TO_REGION),
                entry("RgnNavigationConnection.entry", NavigationConnection.ENTRY),
                entry("RgnNavigationConnection.exit", NavigationConnection.EXIT),
                entry("RgnNavigationConnection.action", NavigationConnection.ACTION),
                entry("RgnNavigationConnection.user_data", NavigationConnection.USER_DATA),
                entry("RgnNavigationConnection.traversal_cost", NavigationConnection.TRAVERSAL_COST),
                entry("RgnNavigationConnection.bidirectional", NavigationConnection.BIDIRECTIONAL),
                entry("RgnNavigationConnection.enabled", NavigationConnection.ENABLED),
                entry("RgnNavigationConnection.motion", NavigationConnection.MOTION),
                entry("RgnNavigationConnection.entry_direction", NavigationConnection.ENTRY_DIRECTION),
                entry("RgnNavigationConnection.exit_direction", NavigationConnection.EXIT_DIRECTION),
                entry(
                        "RgnNavigationConnection.direction_tolerance_radians",
                        NavigationConnection.DIRECTION_TOLERANCE_RADIANS),
                entry("RgnNavigationConnection.minimum_speed", NavigationConnection.MINIMUM_SPEED),
                entry("RgnNavigationConnection.maximum_speed", NavigationConnection.MAXIMUM_SPEED),
                entry("RgnNavigationConnection.duration", NavigationConnection.DURATION),
                entry("RgnNavigationConnection.gravity", NavigationConnection.GRAVITY),
                entry("RgnNavigationConnection.guide_points", NavigationConnection.GUIDE_POINTS),
                entry("RgnNavigationConnection.guide_point_count", NavigationConnection.GUIDE_POINT_COUNT),
                entry("RgnNavigationEngineStartInfo.request_id", EngineStartInfo.REQUEST_ID),
                entry("RgnNavigationEngineStartInfo.path_status", EngineStartInfo.PATH_STATUS),
                entry("RgnNavigationEngineFrame.agent", EngineFrame.AGENT),
                entry("RgnNavigationEngineFrame.request_id", EngineFrame.REQUEST_ID),
                entry("RgnNavigationEngineFrame.state", EngineFrame.STATE),
                entry("RgnNavigationEngineFrame.path_status", EngineFrame.PATH_STATUS),
                entry("RgnNavigationEngineFrame.movement", EngineFrame.MOVEMENT),
                entry("RgnNavigationEngineFrame.destination", EngineFrame.DESTINATION),
                entry("RgnNavigationEngineFrame.segment_index", EngineFrame.SEGMENT_INDEX),
                entry("RgnNavigationEngineFrame.segment_count", EngineFrame.SEGMENT_COUNT),
                entry("RgnNavigationEngineFrame.has_transition", EngineFrame.HAS_TRANSITION),
                entry("RgnNativeVersionInfo.api_major", VersionInfo.API_MAJOR),
                entry("RgnNativeVersionInfo.api_minor", VersionInfo.API_MINOR),
                entry("RgnNativeVersionInfo.api_patch", VersionInfo.API_PATCH),
                entry("RgnNativeVersionInfo.capabilities", VersionInfo.CAPABILITIES),
                entry("RgnNativeVersionInfo.product_major", VersionInfo.PRODUCT_MAJOR),
                entry("RgnNativeVersionInfo.product_minor", VersionInfo.PRODUCT_MINOR),
                entry("RgnNativeVersionInfo.product_patch", VersionInfo.PRODUCT_PATCH),
                entry("RgnErrorInfo.status", ErrorInfo.STATUS),
                entry("RgnErrorInfo.message", ErrorInfo.MESSAGE),
                entry("RgnNavigationVolumeCreateInfo.bounds", VolumeConfig.BOUNDS),
                entry("RgnNavigationVolumeCreateInfo.voxel_size", VolumeConfig.VOXEL_SIZE),
                entry("RgnNavigationVolumeCreateInfo.maximum_voxels", VolumeConfig.MAXIMUM_VOXELS),
                entry(
                        "RgnNavigationVolumeCreateInfo.maximum_distance_field_voxels",
                        VolumeConfig.MAXIMUM_DISTANCE_FIELD_VOXELS),
                entry(
                        "RgnNavigationVolumeCreateInfo.maximum_propagated_distance",
                        VolumeConfig.MAXIMUM_PROPAGATED_DISTANCE),
                entry("RgnNavigationAgentProfile.domains", AgentProfile.DOMAINS),
                entry("RgnNavigationAgentProfile.domain_count", AgentProfile.DOMAIN_COUNT),
                entry("RgnNavigationAgentProfile.actions", AgentProfile.ACTIONS),
                entry("RgnNavigationAgentProfile.action_count", AgentProfile.ACTION_COUNT),
                entry("RgnNavigationAgentProfile.radius", AgentProfile.RADIUS),
                entry("RgnNavigationAgentProfile.height", AgentProfile.HEIGHT),
                entry("RgnNavigationAgentProfile.maximum_speed", AgentProfile.MAXIMUM_SPEED),
                entry("RgnNavigationAgentProfile.maximum_acceleration", AgentProfile.MAXIMUM_ACCELERATION),
                entry("RgnNavigationAgentProfile.maximum_deceleration", AgentProfile.MAXIMUM_DECELERATION),
                entry("RgnNavigationAgentProfile.maximum_jerk", AgentProfile.MAXIMUM_JERK),
                entry("RgnNavigationAgentProfile.maximum_turn_rate_radians", AgentProfile.MAXIMUM_TURN_RATE),
                entry("RgnNavigationAgentProfile.move_only_in_facing_direction", AgentProfile.MOVE_ONLY_FORWARD),
                entry("RgnNavigationPathQuery.start", PathQuery.START),
                entry("RgnNavigationPathQuery.goal", PathQuery.GOAL),
                entry("RgnNavigationPathQuery.agent_radius", PathQuery.AGENT_RADIUS),
                entry("RgnNavigationPathQuery.algorithm", PathQuery.ALGORITHM),
                entry("RgnNavigationPathQuery.maximum_expanded_nodes", PathQuery.MAXIMUM_EXPANDED_NODES),
                entry("RgnNavigationPathQuery.preferred_clearance", PathQuery.PREFERRED_CLEARANCE),
                entry("RgnNavigationPathQuery.clearance_weight", PathQuery.CLEARANCE_WEIGHT),
                entry("RgnNavigationPathQuery.maximum_inter_volume_gap", PathQuery.MAXIMUM_INTER_VOLUME_GAP),
                entry("RgnNavigationPathQuery.allow_partial", PathQuery.ALLOW_PARTIAL),
                entry("RgnNavigationPathQuery.smoothing_subdivisions", PathQuery.SMOOTHING_SUBDIVISIONS),
                entry("RgnNavigationPathQuery.initial_direction", PathQuery.INITIAL_DIRECTION),
                entry("RgnNavigationPathQuery.minimum_turning_radius", PathQuery.MINIMUM_TURNING_RADIUS),
                entry("RgnNavigationPathQuery.maximum_turn_radians_per_step", PathQuery.MAXIMUM_TURN_PER_STEP),
                entry("RgnNavigationPathQuery.maximum_pitch_radians", PathQuery.MAXIMUM_PITCH),
                entry("RgnNavigationPathQuery.allow_reverse", PathQuery.ALLOW_REVERSE),
                entry("RgnNavigationPathPointInfo.point", PathPointInfo.POINT),
                entry("RgnPathPoint.position", PathPoint.POSITION),
                entry("RgnPathPoint.direction", PathPoint.DIRECTION),
                entry("RgnPathPoint.facing_direction", PathPoint.FACING_DIRECTION),
                entry("RgnPathPoint.clearance", PathPoint.CLEARANCE),
                entry("RgnPathPoint.recommended_speed", PathPoint.RECOMMENDED_SPEED),
                entry("RgnNavigationPathInfo.point_count", PathInfo.POINT_COUNT),
                entry("RgnNavigationPathInfo.cost", PathInfo.COST),
                entry("RgnNavigationPathInfo.length", PathInfo.LENGTH),
                entry("RgnNavigationPathInfo.minimum_clearance", PathInfo.MINIMUM_CLEARANCE),
                entry("RgnNavigationPathInfo.expanded_nodes", PathInfo.EXPANDED_NODES),
                entry("RgnNavigationPathInfo.line_of_sight_checks", PathInfo.LINE_OF_SIGHT_CHECKS),
                entry("RgnNavigationSnapshotInfo.generation", SnapshotInfo.GENERATION),
                entry("RgnNavigationSnapshotInfo.volume_count", SnapshotInfo.VOLUME_COUNT),
                entry("RgnNavigationSchedulerCreateInfo.worker_count", SchedulerConfig.WORKER_COUNT),
                entry(
                        "RgnNavigationSchedulerCreateInfo.maximum_queued_queries",
                        SchedulerConfig.MAXIMUM_QUEUED_QUERIES),
                entry("RgnNavigationSchedulerStats.queued", SchedulerStats.QUEUED),
                entry("RgnNavigationSchedulerStats.running", SchedulerStats.RUNNING),
                entry("RgnNavigationSchedulerStats.submitted", SchedulerStats.SUBMITTED),
                entry("RgnNavigationSchedulerStats.completed", SchedulerStats.COMPLETED),
                entry("RgnNavigationSchedulerStats.cancelled", SchedulerStats.CANCELLED),
                entry("RgnNavigationSchedulerStats.timed_out", SchedulerStats.TIMED_OUT),
                entry("RgnNavigationSchedulerStats.rejected", SchedulerStats.REJECTED),
                entry("RgnNavigationSchedulerStats.queue_high_watermark", SchedulerStats.QUEUE_HIGH_WATERMARK),
                entry(
                        "RgnNavigationSchedulerStats.total_queue_wait_nanoseconds",
                        SchedulerStats.TOTAL_QUEUE_WAIT_NANOSECONDS),
                entry(
                        "RgnNavigationSchedulerStats.total_execution_nanoseconds",
                        SchedulerStats.TOTAL_EXECUTION_NANOSECONDS),
                entry("RgnNavigationAsyncQuery.path", AsyncQuery.PATH),
                entry("RgnNavigationAsyncQuery.priority", AsyncQuery.PRIORITY),
                entry("RgnNavigationAsyncQuery.maximum_queue_wait_milliseconds", AsyncQuery.MAXIMUM_QUEUE_WAIT),
                entry("RgnNavigationAsyncQuery.maximum_runtime_milliseconds", AsyncQuery.MAXIMUM_RUNTIME),
                entry("RgnNavigationTrajectorySettings.agent_radius", TrajectoryConfig.AGENT_RADIUS),
                entry("RgnNavigationTrajectorySettings.tangent_scale", TrajectoryConfig.TANGENT_SCALE),
                entry("RgnNavigationTrajectorySettings.maximum_chord_length", TrajectoryConfig.MAXIMUM_CHORD_LENGTH),
                entry(
                        "RgnNavigationTrajectorySettings.maximum_curve_deviation",
                        TrajectoryConfig.MAXIMUM_CURVE_DEVIATION),
                entry("RgnNavigationTrajectorySettings.maximum_samples", TrajectoryConfig.MAXIMUM_SAMPLES),
                entry(
                        "RgnNavigationTrajectorySettings.maximum_repair_iterations",
                        TrajectoryConfig.MAXIMUM_REPAIR_ITERATIONS),
                entry("RgnNavigationTrajectoryInfo.length", TrajectoryInfo.LENGTH),
                entry("RgnNavigationTrajectoryInfo.segment_count", TrajectoryInfo.SEGMENT_COUNT),
                entry("RgnNavigationTrajectoryInfo.sample_count", TrajectoryInfo.SAMPLE_COUNT),
                entry("RgnNavigationTrajectoryInfo.volume_revision", TrajectoryInfo.VOLUME_REVISION),
                entry("RgnNavigationTrajectorySample.position", TrajectorySample.POSITION),
                entry("RgnNavigationTrajectorySample.tangent", TrajectorySample.TANGENT),
                entry("RgnNavigationTrajectorySample.facing", TrajectorySample.FACING),
                entry("RgnNavigationTrajectorySample.distance", TrajectorySample.DISTANCE),
                entry("RgnNavigationTrajectorySample.normalized_distance", TrajectorySample.NORMALIZED_DISTANCE),
                entry("RgnNavigationTrajectorySample.curvature", TrajectorySample.CURVATURE),
                entry("RgnNavigationTrajectorySample.segment", TrajectorySample.SEGMENT),
                entry("RgnMovementControllerSettings.waypoint_tolerance", ControllerConfig.WAYPOINT_TOLERANCE),
                entry("RgnMovementControllerSettings.look_ahead_distance", ControllerConfig.LOOK_AHEAD_DISTANCE),
                entry("RgnMovementControllerSettings.slowdown_distance", ControllerConfig.SLOWDOWN_DISTANCE),
                entry(
                        "RgnMovementControllerSettings.minimum_progress_distance",
                        ControllerConfig.MINIMUM_PROGRESS_DISTANCE),
                entry("RgnMovementControllerSettings.stall_timeout_seconds", ControllerConfig.STALL_TIMEOUT_SECONDS),
                entry(
                        "RgnMovementControllerSettings.maximum_progress_sample_seconds",
                        ControllerConfig.MAXIMUM_PROGRESS_SAMPLE_SECONDS),
                entry("RgnMovementProgress.path_point_index", MovementProgress.PATH_POINT_INDEX),
                entry("RgnMovementProgress.seconds_without_progress", MovementProgress.SECONDS_WITHOUT_PROGRESS),
                entry(
                        "RgnMovementProgress.reference_remaining_distance",
                        MovementProgress.REFERENCE_REMAINING_DISTANCE),
                entry("RgnMovementProgress.status", MovementProgress.STATUS),
                entry("RgnMovementState.position", MovementState.POSITION),
                entry("RgnMovementState.velocity", MovementState.VELOCITY),
                entry("RgnMovementState.acceleration", MovementState.ACCELERATION),
                entry("RgnMovementState.forward", MovementState.FORWARD),
                entry("RgnMovementState.up", MovementState.UP),
                entry("RgnMovementState.support", MovementState.SUPPORT),
                entry("RgnMovementCommand.desired_direction", MovementCommand.DESIRED_DIRECTION),
                entry("RgnMovementCommand.desired_velocity", MovementCommand.DESIRED_VELOCITY),
                entry("RgnMovementCommand.desired_acceleration", MovementCommand.DESIRED_ACCELERATION),
                entry("RgnMovementCommand.desired_jerk", MovementCommand.DESIRED_JERK),
                entry("RgnMovementCommand.desired_forward", MovementCommand.DESIRED_FORWARD),
                entry("RgnMovementCommand.desired_up", MovementCommand.DESIRED_UP),
                entry("RgnMovementCommand.target", MovementCommand.TARGET),
                entry("RgnMovementCommand.desired_speed", MovementCommand.DESIRED_SPEED),
                entry("RgnMovementCommand.remaining_distance", MovementCommand.REMAINING_DISTANCE),
                entry("RgnMovementCommand.path_point_index", MovementCommand.PATH_POINT_INDEX),
                entry("RgnMovementCommand.reached_path_end", MovementCommand.REACHED_PATH_END),
                entry("RgnMovementCommand.valid", MovementCommand.VALID),
                entry("RgnGroundNavigationSettings.cell_size", GroundSettings.CELL_SIZE),
                entry(
                        "RgnGroundNavigationSettings.maximum_straight_path_points",
                        GroundSettings.MAXIMUM_STRAIGHT_PATH_POINTS),
                entry("RgnGroundNavigationSettings.maximum_jump_rise", GroundSettings.MAXIMUM_JUMP_RISE),
                entry("RgnGroundNavigationSettings.maximum_generated_links", GroundSettings.MAXIMUM_GENERATED_LINKS),
                entry("RgnGroundNavigationSettings.maximum_fall_distance", GroundSettings.MAXIMUM_FALL_DISTANCE),
                entry("RgnGroundNavigationInfo.bounds", GroundInfo.BOUNDS),
                entry("RgnGroundNavigationInfo.width", GroundInfo.WIDTH),
                entry("RgnGroundNavigationInfo.polygon_count", GroundInfo.POLYGON_COUNT),
                entry("RgnGroundNavigationInfo.generated_link_count", GroundInfo.GENERATED_LINK_COUNT),
                entry("RgnGroundDebugSnapshotInfo.query_state", GroundDebugInfo.QUERY_STATE),
                entry("RgnGroundDebugSnapshotInfo.extraction_failure", GroundDebugInfo.EXTRACTION_FAILURE),
                entry("RgnGroundDebugSnapshotInfo.query_start", GroundDebugInfo.QUERY_START),
                entry("RgnGroundDebugSnapshotInfo.tile_count", GroundDebugInfo.TILE_COUNT),
                entry("RgnGroundDebugSnapshotInfo.corridor_polygon_count", GroundDebugInfo.CORRIDOR_POLYGON_COUNT),
                entry("RgnGroundDebugTile.bounds", GroundDebugTile.BOUNDS),
                entry("RgnGroundDebugTile.first_polygon", GroundDebugTile.FIRST_POLYGON),
                entry("RgnGroundDebugPolygon.vertices", GroundDebugPolygon.VERTICES),
                entry("RgnGroundDebugPolygon.reference", GroundDebugPolygon.REFERENCE),
                entry("RgnGroundDebugPolygon.flags", GroundDebugPolygon.FLAGS),
                entry("RgnGroundDebugLink.start", GroundDebugLink.START),
                entry("RgnGroundDebugLink.radius", GroundDebugLink.RADIUS),
                entry("RgnGroundDebugLink.flags", GroundDebugLink.FLAGS));
    }

    private static Map.Entry<String, Long> entry(String name, long value) {
        return Map.entry(name, value);
    }
}
