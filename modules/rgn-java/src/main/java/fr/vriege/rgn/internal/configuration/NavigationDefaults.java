package fr.vriege.rgn.internal.configuration;

/** Generated cross-language navigation defaults. Do not edit directly. */
public final class NavigationDefaults {
    public static final int SCHEMA_VERSION = 3;

    private NavigationDefaults() {}

    public static final class Runtime {
        private Runtime() {}

        public static final class StudioReservedExecution {
            public static final boolean ENABLED = false;
            public static final long MAXIMUM_WORKSPACE_BYTES = 0L;
            public static final double MAXIMUM_SECONDS = 0.0;

            private StudioReservedExecution() {}
        }

        public static final class StudioPublication {
            public static final long MAXIMUM_WORKSPACE_BYTES = 0L;

            private StudioPublication() {}
        }

        public static final class StudioRecording {
            public static final long MAXIMUM_TRAIL_POINTS = 10_000L;

            private StudioRecording() {}
        }

        public static final class ArrivalPlacement {
            public static final boolean ENABLED = false;
            public static final boolean ALLOW_RESTED_RETARGET = false;
            public static final boolean ALLOW_STATIONARY_GUIDANCE = false;
            public static final long GUIDANCE_PAIR_CHECKS = 100_000L;
            public static final int ALGORITHM = 0;
            public static final long OPTION = 1L;
            public static final long MAXIMUM_OPTIONS = 4L;
            public static final float MARGIN = 0.05F;
            public static final long MAXIMUM_AGENTS = 64L;
            public static final long MAXIMUM_PREPARATION_BYTES = 2_097_152L;

            private ArrivalPlacement() {}
        }

        public static final class ReservationRouteCatalog {
            public static final int ALGORITHM = 0;
            public static final long MAXIMUM_ROUTES = 4L;
            public static final float EXCLUSION_RADIUS = 1.0F;
            public static final long MAXIMUM_BYTES = 67_108_864L;

            private ReservationRouteCatalog() {}
        }

        public static final class ReservationCbs {
            public static final int SEARCH_ALGORITHM = 0;
            public static final double MAXIMUM_OBJECTIVE_FACTOR = 1.0;
            public static final long MAXIMUM_NODES = 4_096L;
            public static final long MAXIMUM_EXPANSIONS = 1_000_000L;
            public static final long MAXIMUM_BYTES = 67_108_864L;
            public static final int BUDGET_MODE = 0;
            public static final double MAXIMUM_SECONDS = 1.0;

            private ReservationCbs() {}
        }

        public static final class ReservationRecovery {
            public static final int ALGORITHM = 0;
            public static final long MAXIMUM_PRIORITY_ORDERS = 1L;
            public static final boolean DELAY_DEPARTURE = false;
            public static final float TRACKING_MARGIN = 0.05F;
            public static final long MAXIMUM_AGENTS = 64L;
            public static final long MAXIMUM_POINTS = 65_536L;

            private ReservationRecovery() {}
        }

        public static final class Traffic {
            public static final boolean ENABLED = false;
            public static final double INTERVAL_SECONDS = 2.0;
            public static final double COOLDOWN_SECONDS = 5.0;
            public static final double MINIMUM_GAIN_SECONDS = 0.5;
            public static final double MINIMUM_GAIN_RATIO = 0.1;
            public static final float FORECAST_TIME_STEP = 0.05F;
            public static final long MAXIMUM_FORECAST_STEPS = 4_096L;

            private Traffic() {}
        }

        public static final class Residency {
            public static final float PREDICTION_SECONDS = 0.0F;
            public static final float RETENTION_DISTANCE = 0.0F;
            public static final float REBUILD_COST_WEIGHT = 0.0F;
            public static final boolean EVICT_UNDER_PRESSURE = false;

            private Residency() {}
        }

        public static final class Navigator {
            public static final float MAXIMUM_INTER_VOLUME_GAP = 0.0F;
            public static final float ARRIVAL_DISTANCE = 0.25F;
            public static final float TRACKED_TARGET_REPATH_DISTANCE = 1.0F;
            public static final float REPLAN_CHECK_INTERVAL = 0.25F;
            public static final long MAXIMUM_REPLANS = 32L;
            public static final int QUERY_PRIORITY = 0;
            public static final long MAXIMUM_QUERY_RUNTIME = 50L;

            private Navigator() {}
        }

        public static final class MotionSchedule {
            public static final boolean BRAKING = false;
            public static final float TIME_STEP = 0.016666667F;
            public static final long MAXIMUM_STEPS = 16_384L;
            public static final double GOAL_HOLD_SECONDS = 1.0;

            private MotionSchedule() {}
        }

        public static final class Agent {
            public static final float HEIGHT = 1.8F;
            public static final float MAXIMUM_SPEED = 2.0F;
            public static final float MAXIMUM_ACCELERATION = 8.0F;
            public static final float MAXIMUM_DECELERATION = 12.0F;
            public static final float MAXIMUM_JERK = 64.0F;
            public static final float MAXIMUM_TURN_RATE_RADIANS = 3.14159274F;

            private Agent() {}
        }

        public static final class Controller {
            public static final long MAXIMUM_PREDICTION_STEPS = 32L;
            public static final int PREDICTION_MODE = 0;
            public static final float WAYPOINT_TOLERANCE = 0.25F;
            public static final float ARRIVAL_TOLERANCE = 0.0F;
            public static final float LOOK_AHEAD_DISTANCE = 2.0F;
            public static final float SLOWDOWN_DISTANCE = 2.0F;
            public static final float MINIMUM_PROGRESS_DISTANCE = 0.1F;
            public static final float STALL_TIMEOUT_SECONDS = 1.25F;
            public static final float MAXIMUM_PROGRESS_SAMPLE_SECONDS = 0.25F;

            private Controller() {}
        }

        public static final class StudioActions {
            public static final float TIMEOUT_SECONDS = 600.0F;
            public static final float GRAVITY_ACCELERATION = 9.80665F;
            public static final float SAMPLE_SECONDS = 0.00833333333F;
            public static final long MAXIMUM_ACTION_POINTS = 14_401L;
            public static final long MAXIMUM_PLAN_POINTS = 64_000L;
            public static final float UPPER_EDGE_CLEARANCE = 0.1F;
            public static final float ACCESS_PROJECTION_CELLS = 2.0F;

            private StudioActions() {}
        }

        public static final class StudioCapabilities {
            public static final float JUMP_RISE = 2.0F;
            public static final float JUMP_DISTANCE = 4.0F;
            public static final float FALL_DISTANCE = 4.0F;
            public static final float JUMP_SPEED = 6.0F;
            public static final float CLIMB_HEIGHT = 4.0F;
            public static final float CLIMB_SPEED = 1.5F;
            public static final float LADDER_SPEED = 2.0F;

            private StudioCapabilities() {}
        }

        public static final class Action {
            public static final float TIMEOUT_SECONDS = 10.0F;

            private Action() {}
        }

        public static final class Scheduler {
            public static final long WORKER_COUNT = 2L;
            public static final long MAXIMUM_QUEUED_QUERIES = 1_024L;

            private Scheduler() {}
        }

        public static final class Engine {
            public static final long MAXIMUM_DIAGNOSTIC_RECORDS = 4_096L;
            public static final long MAXIMUM_CACHED_PATHS = 256L;
            public static final long MAXIMUM_CACHED_PATH_BYTES = 8_388_608L;
            public static final long MAXIMUM_RETAINED_BYTES = 536_870_912L;
            public static final int LOCAL_REBUILD_PRIORITY = 100;
            public static final int NEAR_AGENT_PRIORITY_BOOST = 100;
            public static final float NEAR_AGENT_DISTANCE = 32.0F;
            public static final float STATIONARY_OBSTACLE_SPEED = 0.05F;
            public static final float STATIONARY_OBSTACLE_SECONDS = 0.75F;
            public static final float TEMPORARY_OBSTACLE_PADDING = 0.05F;

            private Engine() {}
        }

        public static final class Transition {
            public static final float MAXIMUM_GAP = 0.0F;
            public static final float ENDPOINT_INSET = 0.05F;
            public static final float COST_PER_UNIT = 1.0F;
            public static final long MAXIMUM_PROVIDER_PAIRS = 4_096L;
            public static final long MAXIMUM_GENERATED_TRANSITIONS = 4_096L;

            private Transition() {}
        }

        public static final class LabPhysics {
            public static final float GRAVITY_X = 0.0F;
            public static final float GRAVITY_Y = 0.0F;
            public static final float GRAVITY_Z = -9.81F;
            public static final float LINEAR_DAMPING = 0.2F;
            public static final float MAXIMUM_LINEAR_VELOCITY = 500.0F;

            private LabPhysics() {}
        }
    }

    public static final class Avoidance {
        private Avoidance() {}

        public static final class Intent {
            public static final long RETRY_STEPS = 60L;
            public static final long MAXIMUM_AGENTS = 64L;
            public static final long MAXIMUM_FORECAST_STEPS = 8_192L;
            public static final long MAXIMUM_PAIR_CHECKS = 100_000L;
            public static final long MAXIMUM_BYTES = 2_097_152L;

            private Intent() {}
        }

        public static final class Motion {
            public static final int ALGORITHM = 0;
            public static final long MAXIMUM_ITERATIONS = 512L;

            private Motion() {}
        }

        public static final class Orca {
            public static final float TIME_STEP = 0.1F;
            public static final float NEIGHBOUR_DISTANCE = 15.0F;
            public static final long MAXIMUM_NEIGHBOURS = 16L;
            public static final float TIME_HORIZON = 5.0F;
            public static final float DEFAULT_RADIUS = 0.5F;
            public static final float DEFAULT_MAXIMUM_SPEED = 2.0F;

            private Orca() {}
        }

        public static final class OrcaAgent {
            public static final float NEIGHBOUR_DISTANCE = 15.0F;
            public static final long MAXIMUM_NEIGHBOURS = 16L;
            public static final float TIME_HORIZON = 5.0F;
            public static final float RADIUS = 0.5F;
            public static final float MAXIMUM_SPEED = 2.0F;

            private OrcaAgent() {}
        }

        public static final class Context {
            public static final float TIME_STEP = 0.05F;
            public static final float PREDICTION_TIME = 1.5F;
            public static final float WALL_PADDING = 0.1F;
            public static final float PATH_WEIGHT = 2.0F;
            public static final float VELOCITY_CONTINUITY_WEIGHT = 0.15F;
            public static final float STUCK_SPEED_THRESHOLD = 0.05F;
            public static final float STUCK_DURATION = 0.75F;
            public static final float RECOVERY_DURATION = 1.0F;
            public static final long MAXIMUM_NEIGHBOURS = 64L;

            private Context() {}
        }

        public static final class ContextAgent {
            public static final float RADIUS = 0.5F;
            public static final float MAXIMUM_SPEED = 2.0F;
            public static final float MAXIMUM_ACCELERATION = 8.0F;
            public static final float PRIORITY = 1.0F;

            private ContextAgent() {}
        }

        public static final class Pair {
            public static final float AVOIDANCE_WEIGHT = 8.0F;
            public static final float REPULSION_WEIGHT = 1.0F;
            public static final float COHESION_WEIGHT = 0.0F;
            public static final float REPULSION_DISTANCE = 2.0F;
            public static final float COHESION_DISTANCE = 6.0F;

            private Pair() {}
        }
    }

    public static final class Motion {
        private Motion() {}

        public static final class MovingFormation {
            public static final int EXECUTION_MODE = 1;
            public static final long MAXIMUM_RETIMING_PASSES = 8L;
            public static final float RETIMING_SCALE = 0.65F;
            public static final int MODE = 1;
            public static final float MAXIMUM_PROBE_DISTANCE = 16.0F;
            public static final float PROBE_RESOLUTION = 0.05F;
            public static final float LOOK_AHEAD_DISTANCE = 4.0F;
            public static final long MAXIMUM_FRAMES = 1_024L;
            public static final long MAXIMUM_CHECKS = 1_000_000L;

            private MovingFormation() {}
        }

        public static final class Driven {
            public static final boolean PARKING_ENABLED = false;
            public static final float PARKING_SPEED = 0.001F;
            public static final float PARKING_ANGULAR_SPEED = 0.001F;

            private Driven() {}
        }

        public static final class Driver {
            public static final float HORIZON = 0.25F;
            public static final int PREDICTION_STEPS = 4;
            public static final int SWEEPS = 2;
            public static final double ORIENTATION_WEIGHT = 0.1;
            public static final double ANGULAR_VELOCITY_WEIGHT = 0.02;

            private Driver() {}
        }

        public static final class GroundVehicle {
            public static final float MASS = 1400.0F;
            public static final float WHEEL_BASE = 2.7F;
            public static final float TRACK_WIDTH = 1.6F;
            public static final float CENTER_OF_MASS_HEIGHT = 0.55F;
            public static final float WHEEL_RADIUS = 0.32F;
            public static final float MAXIMUM_ENGINE_FORCE = 9000.0F;
            public static final float MAXIMUM_BRAKE_FORCE = 14000.0F;
            public static final float AERODYNAMIC_DRAG = 0.42F;
            public static final float ROLLING_RESISTANCE = 180.0F;
            public static final float MAXIMUM_STEERING_RADIANS = 0.6F;
            public static final float FINAL_DRIVE_RATIO = 3.42F;
            public static final float IDLE_ENGINE_SPEED = 83.7758F;
            public static final float REDLINE_ENGINE_SPEED = 733.038F;
            public static final float GEAR_RATIO1 = 3.2F;
            public static final float GEAR_RATIO2 = 2.1F;
            public static final float GEAR_RATIO3 = 1.5F;
            public static final float GEAR_RATIO4 = 1.15F;
            public static final float GEAR_RATIO5 = 0.92F;
            public static final float GEAR_RATIO6 = 0.75F;

            private GroundVehicle() {}
        }

        public static final class SixDof {
            public static final float MASS = 1000.0F;
            public static final float MAXIMUM_THRUST = 20000.0F;
            public static final float MAXIMUM_LIFT = 18000.0F;
            public static final float WING_AREA = 16.0F;
            public static final float LIFT_COEFFICIENT = 0.8F;
            public static final float DRAG_COEFFICIENT = 0.04F;
            public static final float STALL_SPEED = 18.0F;
            public static final float GRAVITY_SCALE = 1.0F;
            public static final float INERTIA_X = 2000.0F;
            public static final float INERTIA_Y = 3000.0F;
            public static final float INERTIA_Z = 4000.0F;
            public static final float MAXIMUM_CONTROL_TORQUE_X = 8000.0F;
            public static final float MAXIMUM_CONTROL_TORQUE_Y = 8000.0F;
            public static final float MAXIMUM_CONTROL_TORQUE_Z = 6000.0F;

            private SixDof() {}
        }

        public static final class Environment {
            public static final float SURFACE_FRICTION = 1.0F;
            public static final float FLUID_DENSITY = 1.225F;
            public static final float GRAVITY_X = 0.0F;
            public static final float GRAVITY_Y = 0.0F;
            public static final float GRAVITY_Z = -9.80665F;

            private Environment() {}
        }
    }

    public static final class Trajectory {
        private Trajectory() {}

        public static final class Tracking {
            public static final float MAXIMUM_DEVIATION = 1.0F;
            public static final float TARGET_MOVEMENT_THRESHOLD = 0.25F;
            public static final float PROJECTION_SPACING = 0.25F;
            public static final long MAXIMUM_PROJECTION_SAMPLES = 4_096L;

            private Tracking() {}
        }

        public static final class Smoothing {
            public static final int MODE = 1;
            public static final float MAXIMUM_KNOT_OFFSET = 1.5F;
            public static final float PREFERRED_CLEARANCE = 0.5F;
            public static final float CURVATURE_WEIGHT = 2.0F;
            public static final float CLEARANCE_WEIGHT = 1.0F;
            public static final long ITERATIONS = 8L;

            private Smoothing() {}
        }

        public static final class Ground {
            public static final long MAXIMUM_STEERING_REFINEMENTS = 8L;
            public static final float MAXIMUM_SURFACE_DEVIATION = 0.1F;
            public static final long MAXIMUM_CORRIDOR_TRIANGLES = 65_536L;

            private Ground() {}
        }

        public static final class Fitting {
            public static final float AGENT_RADIUS = 0.0F;
            public static final float TANGENT_SCALE = 1.0F;
            public static final float MAXIMUM_CHORD_LENGTH = 0.5F;
            public static final float MAXIMUM_CURVE_DEVIATION = 0.025F;
            public static final long MAXIMUM_SAMPLES = 65_536L;
            public static final long MAXIMUM_REPAIR_ITERATIONS = 12L;

            private Fitting() {}
        }
    }

    public static final class Planning {
        private Planning() {}

        public static final class Tactical {
            public static final long MAXIMUM_ENUMERATED_VOXELS = 2_000_000L;
            public static final long MAXIMUM_REGIONS = 10_000L;
            public static final long MAXIMUM_VISIBILITY_PAIRS = 2_000_000L;
            public static final boolean BUILD_VISIBILITY = true;

            private Tactical() {}
        }

        public static final class TacticalQuery {
            public static final int VISIBILITY = 2;
            public static final float DISTANCE_WEIGHT = 1.0F;
            public static final float VISIBILITY_WEIGHT = 1.0F;
            public static final float SPACE_WEIGHT = 0.25F;
            public static final long MAXIMUM_RESULTS = 8L;

            private TacticalQuery() {}
        }

        public static final class Repair {
            public static final long MAXIMUM_VALIDATED_SEGMENTS = 64L;
            public static final long MAXIMUM_REPAIR_CANDIDATES = 16L;
            public static final boolean ENABLE_PARTIAL_REPLAN = true;

            private Repair() {}
        }
    }

    public static final class Surface {
        private Surface() {}

        public static final class Streaming {
            public static final long MAXIMUM_LOADED_TILES = 256L;
            public static final long MEMORY_BUDGET_BYTES = 268_435_456L;

            private Streaming() {}
        }
    }

    public static final class Inspection {
        private Inspection() {}

        public static final class Capture {
            public static final long MAXIMUM_PRIMITIVES = 100_000L;
            public static final long MAXIMUM_WORK_ITEMS = 1_000_000L;
            public static final long MAXIMUM_SCRATCH_BYTES = 67_108_864L;

            private Capture() {}
        }
    }

    public static final class Pathfinding {
        private Pathfinding() {}

        public static final class Reservations {
            public static final long MAXIMUM_AGENTS = 1_024L;
            public static final long MAXIMUM_POINTS = 65_536L;
            public static final double DELAY_STEP_SECONDS = 0.05;
            public static final long MAXIMUM_DELAY_STEPS = 100L;

            private Reservations() {}
        }

        public static final class Congestion {
            public static final int SCOPE = 0;
            public static final long MAXIMUM_OBSERVATIONS = 4_096L;
            public static final double HALF_LIFE_SECONDS = 2.0;
            public static final double EXPIRY_SECONDS = 10.0;
            public static final float BLEND_FACTOR = 0.25F;
            public static final float DEADBAND = 0.05F;
            public static final float MAXIMUM_PENALTY = 16.0F;

            private Congestion() {}
        }

        public static final class Batch {
            public static final long MAXIMUM_QUERIES = 256L;
            public static final long MAXIMUM_RESULT_BYTES = 16_777_216L;
            public static final long WORKER_COUNT = 1L;

            private Batch() {}
        }

        public static final class Search {
            public static final int ALGORITHM = 3;
            public static final int HEURISTIC = 1;
            public static final float HEURISTIC_WEIGHT = 1.0F;
            public static final int CONNECTIVITY = 26;
            public static final long MAXIMUM_EXPANDED_NODES = 250_000L;
            public static final boolean ALLOW_PARTIAL = false;

            private Search() {}
        }

        public static final class Traversal {
            public static final float AGENT_RADIUS = 0.0F;
            public static final float PREFERRED_CLEARANCE = 0.0F;
            public static final float CLEARANCE_WEIGHT = 0.0F;
            public static final float FIXED_TRAVERSAL_COST = 0.0F;

            private Traversal() {}
        }

        public static final class Routing {
            public static final float MAXIMUM_INTER_VOLUME_GAP = 0.0F;

            private Routing() {}
        }

        public static final class PostProcess {
            public static final boolean SHORTCUT_PATH = true;
            public static final int SMOOTHING_SUBDIVISIONS = 0;
            public static final float COST_TOLERANCE = 0.05F;
            public static final float CORRIDOR_SAMPLE_SPACING = 0.0F;
            public static final long MAXIMUM_CORRIDOR_CELLS = 0L;

            private PostProcess() {}
        }

        public static final class Trajectory {
            public static final float MAXIMUM_SPEED = 1.0F;
            public static final float MAXIMUM_LATERAL_ACCELERATION = 1.0F;

            private Trajectory() {}
        }

        public static final class Hierarchy {
            public static final boolean ENABLED = true;
            public static final long MINIMUM_DISTANCE_VOXELS = 32L;
            public static final long MAXIMUM_EXPANDED_NODES = 50_000L;

            private Hierarchy() {}
        }

        public static final class Kinematic {
            public static final float MINIMUM_TURNING_RADIUS = 0.0F;
            public static final float MAXIMUM_TURN_RADIANS_PER_STEP = 3.14159274F;
            public static final float MAXIMUM_PITCH_RADIANS = 1.57079637F;
            public static final float VERTICAL_MOVEMENT_COST_MULTIPLIER = 1.0F;
            public static final boolean ALLOW_REVERSE = false;
            public static final float REVERSE_COST_MULTIPLIER = 2.0F;
            public static final boolean REQUIRE_GOAL_DIRECTION = false;
            public static final float GOAL_DIRECTION_TOLERANCE_RADIANS = 0.174532925F;

            private Kinematic() {}
        }

        public static final class StationaryGround {
            public static final int VISIBILITY_POLICY = 0;

            private StationaryGround() {}
        }

        public static final class Incremental {
            public static final long MAXIMUM_NODES = 65_536L;
            public static final long MAXIMUM_PORTALS = 262_144L;
            public static final boolean FINE_GRAPH = false;
            public static final int COMPUTE_BACKEND = 0;
            public static final int ALGORITHM = 0;
            public static final long MAXIMUM_EXPANSIONS = 65_536L;

            private Incremental() {}
        }

        public static final class Mapf {
            public static final long MAXIMUM_AGENTS = 32L;
            public static final long MAXIMUM_NODES = 65_536L;
            public static final long MAXIMUM_PORTALS = 262_144L;
            public static final long MAXIMUM_TIME_STEPS = 256L;
            public static final long MAXIMUM_HIGH_LEVEL_NODES = 1_024L;
            public static final long MAXIMUM_LOW_LEVEL_STATES = 65_536L;
            public static final long MAXIMUM_EXPANSIONS = 262_144L;
            public static final long MAXIMUM_RETAINED_STEPS = 262_144L;
            public static final double TIME_STEP_SECONDS = 0.25;

            private Mapf() {}
        }

        public static final class Formation {
            public static final long MAXIMUM_AGENTS = 128L;
            public static final long MAXIMUM_SLOTS = 256L;
            public static final long MAXIMUM_EVALUATIONS = 1_048_576L;
            public static final int SHAPE = 2;
            public static final long COLUMNS = 4L;
            public static final float SPACING = 1.5F;
            public static final float CORRIDOR_WIDTH = 0.0F;
            public static final float CLEARANCE_MARGIN = 0.05F;
            public static final double SWITCH_PENALTY = 0.25;
            public static final long MAXIMUM_ASSIGNMENTS = 32L;

            private Formation() {}
        }
    }

    public static final class Ground {
        private Ground() {}

        public static final class Raster {
            public static final float CELL_SIZE = 0.3F;
            public static final float CELL_HEIGHT = 0.2F;
            public static final float MAXIMUM_WALKABLE_SLOPE_DEGREES = 45.0F;
            public static final int SPAN_MERGE_THRESHOLD = 1;

            private Raster() {}
        }

        public static final class Agent {
            public static final float HEIGHT = 2.0F;
            public static final float RADIUS = 0.5F;

            private Agent() {}
        }

        public static final class Traversal {
            public static final float MAXIMUM_CLIMB = 0.5F;
            public static final float MAXIMUM_JUMP_RISE = 0.5F;
            public static final float MAXIMUM_JUMP_DISTANCE = 1.5F;
            public static final float MAXIMUM_FALL_DISTANCE = 0.5F;

            private Traversal() {}
        }

        public static final class Polygonization {
            public static final float MAXIMUM_EDGE_LENGTH = 12.0F;
            public static final float MAXIMUM_EDGE_ERROR = 1.3F;
            public static final int MINIMUM_REGION_SIZE = 8;
            public static final int MERGED_REGION_SIZE = 20;
            public static final int MAXIMUM_VERTICES_PER_POLYGON = 6;

            private Polygonization() {}
        }

        public static final class Detail {
            public static final float SAMPLE_DISTANCE = 6.0F;
            public static final float SAMPLE_MAXIMUM_ERROR = 1.0F;

            private Detail() {}
        }

        public static final class Budget {
            public static final long MAXIMUM_TRIANGLES = 5_000_000L;
            public static final long MAXIMUM_CELL_COUNT = 16_777_216L;
            public static final long MAXIMUM_PATH_POLYGONS = 2_048L;
            public static final long MAXIMUM_STRAIGHT_PATH_POINTS = 512L;
            public static final long MAXIMUM_GENERATED_LINKS = 0L;
            public static final long CANDIDATE_OVERSAMPLING = 8L;
            public static final long MAXIMUM_CANDIDATE_LINKS = 262_144L;

            private Budget() {}
        }

        public static final class Diagnostics {
            public static final long MAXIMUM_REJECTED_LINKS = 2_048L;

            private Diagnostics() {}
        }

        public static final class Streaming {
            public static final float TILE_SIZE = 16.0F;
            public static final float TILE_BORDER = 2.0F;
            public static final float COARSE_CELL_SCALE = 2.0F;
            public static final long MAXIMUM_TILES = 256L;
            public static final long MAXIMUM_INPUT_TRIANGLES = 1_000_000L;
            public static final long MAXIMUM_TRIANGLE_REFERENCES = 4_000_000L;

            private Streaming() {}
        }
    }

    public static final class Volume {
        private Volume() {}

        public static final class Build {
            public static final float VOXEL_SIZE = 1.0F;
            public static final float OBSTACLE_PADDING = 0.0F;
            public static final long MAXIMUM_VOXEL_COUNT = 16_777_216L;
            public static final long MAXIMUM_DISTANCE_FIELD_VOXEL_COUNT = 1_048_576L;
            public static final float MAXIMUM_PROPAGATED_DISTANCE = 8.0F;

            private Build() {}
        }

        public static final class Archive {
            public static final long MAXIMUM_VOXEL_COUNT = 67_108_864L;
            public static final long MAXIMUM_OCCUPIED_VOXEL_COUNT = 16_777_216L;

            private Archive() {}
        }

        public static final class Partition {
            public static final long MAXIMUM_REGIONS = 10_000L;
            public static final float MAXIMUM_VOLUME_SIZE = 250000.0F;
            public static final long MAXIMUM_SUB_VOLUMES_PER_AXIS = 8L;
            public static final long MAXIMUM_PARALLEL_BUILDS = 4L;

            private Partition() {}
        }

        public static final class Query {
            public static final long MAXIMUM_VISITED_VOXELS = 100_000L;
            public static final long MAXIMUM_ENUMERATED_VOXELS = 10_000_000L;
            public static final float MAXIMUM_PROJECTION_DISTANCE = 10.0F;
            public static final long RANDOM_SEED = 4_779_536_700_115_669_333L;
            public static final long RANDOM_ATTEMPT_BUDGET = 4_096L;
            public static final float CONE_LENGTH = 1.0F;
            public static final float CONE_HALF_ANGLE_RADIANS = 0.5F;
            public static final long MAXIMUM_CONE_RESULTS = 100_000L;

            private Query() {}
        }

        public static final class Streaming {
            public static final long MAXIMUM_LOADED_CHUNKS = 256L;
            public static final long MEMORY_BUDGET_BYTES = 536_870_912L;
            public static final float MAXIMUM_CONNECTION_GAP = 0.0F;

            private Streaming() {}
        }

        public static final class ChunkArchive {
            public static final long MAXIMUM_VOLUMES = 1_024L;
            public static final long MAXIMUM_BOUNDARY_VOXELS = 1_000_000L;
            public static final long MAXIMUM_ADJACENCY_ENTRIES = 4_000_000L;

            private ChunkArchive() {}
        }

        public static final class WorldArchive {
            public static final long MAXIMUM_ARCHIVE_BYTES = 2_147_483_648L;
            public static final long MAXIMUM_CHUNKS = 65_536L;
            public static final long MAXIMUM_DELTAS = 1_000_000L;
            public static final long MAXIMUM_DELTA_VOXELS = 16_000_000L;

            private WorldArchive() {}
        }

        public static final class ChunkBuild {
            public static final float MAXIMUM_CONNECTION_GAP = 0.001F;
            public static final long MAXIMUM_BOUNDARY_VOXELS_PER_CHUNK = 1_000_000L;
            public static final long MAXIMUM_NEIGHBOURS_PER_VOXEL = 3L;
            public static final long WORKER_COUNT = 0L;

            private ChunkBuild() {}
        }

        public static final class Resolution {
            public static final long MAXIMUM_REGIONS = 1_024L;
            public static final float MAXIMUM_CONNECTION_GAP = 0.001F;

            private Resolution() {}
        }
    }

    public static final class Observability {
        private Observability() {}

        public static final class Debug {
            public static final long MAXIMUM_RECORDED_NODES = 100_000L;
            public static final long MAXIMUM_PRIMITIVES = 250_000L;

            private Debug() {}
        }
    }

    public static final class Engine {
        private Engine() {}

        public static final class Body {
            public static final float RADIUS = 0.35F;
            public static final float HEIGHT = 1.8F;

            private Body() {}
        }

        public static final class Motion {
            public static final float MAXIMUM_SPEED = 4.0F;
            public static final float MAXIMUM_ACCELERATION = 12.0F;
            public static final float MAXIMUM_DECELERATION = 16.0F;
            public static final float MAXIMUM_JERK = 96.0F;

            private Motion() {}
        }

        public static final class Traversal {
            public static final float MAXIMUM_CLIMB = 0.6F;
            public static final float MAXIMUM_JUMP_RISE = 1.25F;
            public static final float MAXIMUM_JUMP_DISTANCE = 2.0F;
            public static final float MAXIMUM_FALL_DISTANCE = 3.0F;
            public static final long MAXIMUM_GENERATED_LINKS = 8_192L;

            private Traversal() {}
        }

        public static final class Ground {
            public static final float CELL_SIZE = 0.25F;
            public static final float CELL_HEIGHT = 0.1F;
            public static final float MAXIMUM_WALKABLE_SLOPE_DEGREES = 50.0F;
            public static final long MAXIMUM_TRIANGLES = 4_000_000L;
            public static final long MAXIMUM_CELL_COUNT = 12_000_000L;
            public static final long MAXIMUM_PATH_POLYGONS = 2_048L;
            public static final long MAXIMUM_STRAIGHT_PATH_POINTS = 8_192L;

            private Ground() {}
        }
    }

    public static final class Steering {
        private Steering() {}

        public static final class Intent {
            public static final float MAXIMUM_SPEED = 2.0F;
            public static final float STOPPING_DISTANCE = 0.1F;
            public static final float SLOWING_DISTANCE = 2.0F;
            public static final float SAFE_DISTANCE = 8.0F;
            public static final float PREDICTION_SECONDS = 1.0F;
            public static final float ORBIT_RADIUS = 4.0F;
            public static final float RESPONSE_SECONDS = 1.0F;

            private Intent() {}
        }
    }
}
