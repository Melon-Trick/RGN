# Steering recipes and host intents

Use the [built-in modes](modes.md) as the building blocks for these 126 intents. **Native** entries have a kernel service or primitive. **Recipe** entries combine services. **Host intent** entries use application decisions and movement declarations before a request reaches the kernel. The uppercase labels identify intents rather than registry keys.

For circle strafing, combine `radial(steeringAlgorithms::maintainRange)`, `tangential(steeringAlgorithms::strafe)` and `facing(steeringAlgorithms::faceTarget)` in one recipe. Give each role coherent target observations. When following an offset, resolve it in the current target frame before selecting rendezvous. For seek with avoidance, provide the population during physical phase preparation.

Use bounded, versioned data for each recipe. Validate the whole trajectory and apply only commands issued by the current movement authority.

## Translation and regulation

| Intent | Kind | How to implement it |
| --- | --- | --- |
| `STOP` | Native | Prefer zero velocity within the acceleration bound. Confirm physical stopping through the execution receipt. |
| `SEEK` | Native | Steer toward a point at the permitted speed. Use a guide or margin constraint for an obstacle-filled approach. |
| `ARRIVE` | Native | Slow within the configured approach radius and settle in the arrival region. |
| `FLEE` | Native | Move away from a point at the requested safety distance. Handle coincidence without inventing a direction. |
| `MATCH_VELOCITY` | Native | Track the target velocity. Add a distance mode if the agent must stay within a band. |
| `MAINTAIN_RANGE` | Native | Correct toward a preferred distance using the configured response time. |
| `MAINTAIN_BAND` | Native | Correct outside a minimum/maximum distance band. Inside it, follow the target without distance correction. |
| `HOLD_RADIUS` | Recipe | Use a distance band from zero to the desired radius and validate the resulting hold or return. |
| `AVOID_POINT` | Recipe | Use radial FLEE around a fixed point. Define a fallback if the observed positions coincide. |
| `SEEK_REGION` | Recipe | Resolve a qualifying point in the region, then use SEEK or ARRIVE and validate the approach. |
| `DESCEND` | Recipe | Select a negative normal velocity relative to a host-defined upward axis. |
| `ASCEND` | Recipe | Select a positive normal velocity relative to a host-defined upward axis. |
| `MAINTAIN_ALTITUDE` | Recipe | Use MAINTAIN_PLANE with an altitude datum and upward normal. |
| `MAINTAIN_DEPTH` | Recipe | Use MAINTAIN_PLANE with a depth datum and downward normal. |
| `MAINTAIN_PLANE` | Native | Correct signed distance to the declared plane using the observed state and response settings. |
| `HOVER` | Recipe | Maintain a band around a fixed point. Validate the body and its ability to hold there. |
| `BRAKE` | Native | Reduce the observed speed according to the requested target and admissible braking limit. |
| `COAST` | Native | Use a passive drive preference when the role and model allow it. |
| `ACCELERATE` | Native | Request bounded acceleration along the selected direction. |
| `MOVE_DIRECTION` | Native | Request movement in a given direction at the configured speed. |
| `MOVE_VELOCITY` | Native | Request an explicit velocity vector under controller limits. |
| `MATCH_ACCELERATION` | Native | Request a target acceleration vector and enforce the profile's bounds. |
| `LIMIT_SPEED` | Recipe | Set the composition's terminal speed limit and retain the body model's tighter constraints. |

## Predicted targets, offsets and relationships

| Intent | Kind | How to implement it |
| --- | --- | --- |
| `PURSUE` | Native | Aim at a predicted moving target under bounded observation and prediction horizons. |
| `EVADE` | Native | Move away from the predicted position of a moving target. Still validate the resulting motion and neighbors. |
| `ORBIT` | Native | Combine tangential progression with radial correction in a declared plane. |
| `INTERCEPT` | Native | Resolve a bounded interception point and time for a fixed or linearly moving target. |
| `LEAD_TARGET` | Native | Aim ahead using target motion and a bounded prediction. Supply acceleration estimates for accelerated lead. |
| `RENDEZVOUS` | Native | Reduce relative position and velocity error. Match the moving reference before attempting a handoff. |
| `FOLLOW` | Recipe | Use MAINTAIN_RANGE relative to a current target observation. |
| `FOLLOW_OFFSET` | Recipe | Resolve an offset in the observed target frame and use RENDEZVOUS to follow it. |
| `TRAIL` | Recipe | Read the host's timestamped trail under quota and use RENDEZVOUS toward the selected point. |
| `LEAD` | Recipe | Choose a positive offset along the observed frame's forward direction and use RENDEZVOUS. |
| `ESCORT` | Recipe | Choose a lateral offset and follow it with RENDEZVOUS. The host chooses the side and spacing. |
| `GUARD` | Recipe | Use MAINTAIN_BAND with zero lower bound to remain near the observed reference. |
| `ANCHOR` | Recipe | Use ARRIVE on a fixed point and validate an actual resting state. |
| `LEASH` | Native | Apply a world-bound anchor boundary or equivalent host validation to the entire trajectory. Provide a safe fallback at the boundary. |
| `RETURN_HOME` | Recipe | Store the home state in the host and use it as the next planning goal after settling any active authority. |
| `ORBIT_POINT` | Recipe | Use ORBIT with a fixed center and radius. |
| `ORBIT_TARGET` | Recipe | Use ORBIT with a moving center taken from the current target observation. |
| `SPIRAL_IN` | Recipe | Use ORBIT with a bounded decreasing radius program. Avoid collapsing to a radius the body cannot realize. |
| `SPIRAL_OUT` | Recipe | Use ORBIT with a bounded increasing radius program and validate clearance throughout the expansion. |
| `ELLIPTIC_ORBIT` | Native | Track an ellipse in an observed frame with configured axes and dimensions. |
| `RELATIVE_ORBIT` | Recipe | Move the orbit frame with the observed reference. Reevaluate the circle or ellipse under the fresh frame. |
| `MOVE_TO_OFFSET` | Recipe | Resolve a local offset in a host frame and use MAINTAIN_RANGE with zero target distance. |
| `MAINTAIN_RELATIVE_POSE` | Recipe | Resolve the position offset and desired attitude, then combine distance correction and match-attitude. |
| `SPRING` | Native | Use restoring acceleration and damping. Tune response relative to the interval and saturated limits. |
| `ELASTIC_FOLLOW` | Native | Use damped radial correction to follow the changing separation from a reference. |

## Translation with facing

| Intent | Kind | How to implement it |
| --- | --- | --- |
| `STRAFE` | Native | Move tangentially in the declared plane. Add a facing role if the body should keep looking at the target. |
| `CIRCLE_STRAFE` | Recipe | Compose MAINTAIN_RANGE, STRAFE and FACE_TARGET. Sample the target and frame together. |
| `BACKPEDAL` | Recipe | Use MOVE_DIRECTION along the observed backward axis and FACE_TARGET for gaze. Require a model that supports reversing. |
| `APPROACH_FACING` | Recipe | Compose ARRIVE with FACE_TARGET. Use shared, revision-qualified observations for the two roles. |
| `RETREAT_FACING` | Recipe | Compose FLEE and FACE_TARGET to retreat while maintaining gaze. |
| `SEEK_WHILE_AVOIDING` | Recipe | Use SEEK, apply bounded ORCA-style correction and admit the actual phase. |
| `FOLLOW_WHILE_FACING` | Recipe | Follow a guide while choosing an independent FACE_TARGET observation. Add avoidance if the profile allows it. |
| `ORBIT_WHILE_FACING` | Recipe | Combine radial and tangential roles while pointing at an independent facing target. |

## Orientation

| Intent | Kind | How to implement it |
| --- | --- | --- |
| `KEEP_FACING` | Recipe | Combine independent translation with FACE_TARGET. Validate orientation and the swept body. |
| `ALIGN_ORIENTATION` | Native | Align the body with the target frame under angular constraints. |
| `FACE_TARGET` | Native | Orient toward the observed facing target. |
| `FACE_VELOCITY` | Native | Orient toward observed velocity. Provide a solution for a stationary body whose velocity has no direction. |
| `LOOK_AHEAD` | Native | Orient toward a forward point supplied by the guide or observation. |
| `MATCH_ORIENTATION` | Native | Use match-attitude to approach the attitude of an observed target. |
| `MATCH_ANGULAR_VELOCITY` | Native | Track the angular velocity of the target in its declared frame. |

## Paths, regions, fields and exploration

| Intent | Kind | How to implement it |
| --- | --- | --- |
| `AVOID_REGION` | Recipe | Choose a valid exit from the region or plan a detour using the host's geometric exclusions. |
| `WANDER` | Recipe | Generate a bounded heading from the previous heading and a seed, then select MOVE_DIRECTION. |
| `ROAM` | Recipe | Combine WANDER with a confinement check on the whole candidate, then choose a fallback if needed. |
| `PATROL` | Recipe | Cycle through host-defined waypoints and confirm each arrival before selecting the next goal. |
| `PING_PONG` | Recipe | Traverse ordered waypoints forward and backward. Change direction after the end waypoint has been observed. |
| `RANDOM_POINT` | Recipe | Sample from a versioned, bounded list of destinations using the host's seed, then plan to the selected point. |
| `LANE_FOLLOW` | Recipe | Target an upcoming point on the observed lane and use ARRIVE. |
| `LANE_CENTER` | Recipe | Combine the longitudinal lane target with MAINTAIN_PLANE to correct lateral position. |
| `KEEP_SIDE` | Recipe | Apply the selected signed offset to the observed guide and maintain the resulting plane. |
| `PATH_FOLLOW` | Recipe | Prepare bounded guide-following phases and advance them through the movement authority. |
| `CORRIDOR_FOLLOW` | Recipe | Use a host-supplied look-ahead inside the declared corridor, then ARRIVE under body and boundary limits. |
| `FLOW_FIELD` | Recipe | Read a reverse Dijkstra destination field and request MOVE_VELOCITY from its valid local preference. |
| `VECTOR_FIELD` | Recipe | Read a dated host vector field sample and request a bounded velocity. |
| `SURFACE_FLOW` | Recipe | Project a field onto the surface tangent, then use MOVE_VELOCITY. |
| `CLIMB_DIRECTION` | Recipe | Project a direction along an eligible climb surface. The host must authorize the climb and confirm support. |
| `FOLLOW_SURFACE` | Recipe | Use a current tangent plane as the reference for MAINTAIN_PLANE. |
| `TERRAIN_FOLLOW` | Recipe | Convert desired terrain clearance into an offset from the observed local plane. |
| `RESUME_PATH` | Recipe | Start from the observed state and prepare a physically validated bridge to the retained guide. |

## Neighbors and coordination

| Intent | Kind | How to implement it |
| --- | --- | --- |
| `SEPARATE` | Recipe | Calculate a bounded repulsion preference from nearby agents and request MOVE_VELOCITY. |
| `COHERE` | Recipe | Average toward the observed group under its membership constraints and request MOVE_VELOCITY. |
| `ALIGN` | Recipe | Average observed group velocities and request MOVE_VELOCITY under the body's limits. |
| `FLOCK` | Recipe | Blend separation, cohesion and alignment. Use physical admission and avoidance for collision safety. |
| `QUEUE` | Recipe | Follow the current predecessor or order. Cap speed using the observed gap and validate the waiting state. |
| `SLOT_FOLLOW` | Recipe | Resolve a versioned assignment to a slot and follow it with MAINTAIN_RANGE. |
| `FORMATION_CENTER` | Recipe | Resolve the center and velocity of the declared group, then use MAINTAIN_RANGE. |
| `FORMATION_SLOT` | Recipe | Transform a slot offset into the current formation frame and follow the result. |
| `YIELD` | Recipe | Approach an approved waiting point and hold while another agent uses the interaction. |
| `GIVE_WAY` | Recipe | Move to an explicitly declared refuge on a validated approach, then hold. |
| `PASS_LEFT` | Recipe | Resolve a leftward offset given the guide and body envelopes. Apply the corresponding plane preference. |
| `PASS_RIGHT` | Recipe | Resolve a rightward offset given the guide and body envelopes. Apply the corresponding plane preference. |
| `OVERTAKE` | Recipe | Check speed advantage, opening and body envelopes, then shift, pass and return to the lane. |
| `MERGE` | Recipe | Compute a feasible speed between the observed front and rear neighbors, then join the lane when the opening remains valid. |
| `SURROUND` | Recipe | Assign each agent a valid free formation slot and coordinate its admission. |
| `ENCIRCLE` | Recipe | Distribute formation assignments around a reference and admit group movements with separation checks. |
| `YIELD_UNTIL_CLEAR` | Recipe | Hold at a validated point until the interaction is released and a fresh observation checks that the zone has cleared. |

## Host maneuvers

| Intent | Kind | How to implement it |
| --- | --- | --- |
| `DOCK` | Host intent | Choose a docking port and pose in the host. Plan an approach and validate docking as a declared final action. |
| `LAND` | Host intent | Choose a valid support and declare an air-to-ground link. Confirm touchdown from the observed receipt. |
| `TAKEOFF` | Host intent | Choose a supported departure and a free Volume endpoint. Declare and validate the takeoff trajectory. |

## Tactical and timed decisions

| Intent | Kind | How to implement it |
| --- | --- | --- |
| `TAKE_COVER` | Host intent | In a game, rank candidate hiding positions supplied by the host and plan the selected route. |
| `PEEK` | Host intent | In a game, authorize a short lateral step from a waiting position and declare its return motion. |
| `HIDE` | Host intent | Choose a goal from the simulated visibility information and plan a valid route to it. |
| `BREAK_LINE_OF_SIGHT` | Host intent | Filter simulation goals by occlusion before ranking their routes. |
| `GAIN_LINE_OF_SIGHT` | Host intent | Rank observable positions and confirm the desired visibility from the actual arrival state. |
| `MAINTAIN_LINE_OF_SIGHT` | Host intent | Evaluate simulated visibility as a mission guard and update the goal under the planning quota. |
| `FLANK` | Host intent | In a game, choose a lateral offset from an observed reference and plan to an admissible position. |
| `BEHIND_TARGET` | Host intent | Transform a rearward offset from the target frame and plan or follow toward it. |
| `FRONT_TARGET` | Host intent | Transform a forward offset and select a physically reachable position. |
| `KITE` | Host intent | In a game, switch between distance-band control and retreat through an observed condition. |
| `CHASE` | Host intent | Plan toward a predicted target, follow the guide and define a mission condition for ending the pursuit. |
| `DISENGAGE` | Host intent | Request a change of action, settle interruption and open the next route from the observed stop. |
| `PANIC` | Host intent | Use a host guard to select a fallback mission. Retain normal resource and collision checks. |
| `DODGE` | Host intent | Choose a short evasive trajectory in the host and declare its eligibility, duration and completion conditions. |
| `SIDESTEP` | Host intent | Declare a supported short lateral action, for example to clear a passing lane. |
| `JUKE` | Host intent | Select short directional changes through a host program. Recheck the state and body before each phase. |
| `BLOCK` | Host intent | Choose a game-space position and evaluate whether the agent can enter and hold it. |
| `SCREEN` | Host intent | In a game, choose a formation slot between observed references and validate its physical access. |
| `BODYGUARD` | Host intent | Use a versioned escort offset, spacing policy and group admission for a game character. |
| `CUT_OFF` | Host intent | In a simulation, rank a predicted meeting position as a navigation goal. |
| `HERD` | Host intent | Coordinate simulated agents with group preferences, host-defined limits and observed progress. |
| `CORRAL` | Host intent | Define a simulation region and guides, then choose positions or slots through the host's group logic. |
| `PUSH` | Host intent | Describe the contact and force interaction in your simulation and provide a model that can be validated. |
| `RETREAT_TO` | Host intent | Choose a specific safe fallback goal and begin it after settling the previous authority. |
| `WAIT` | Host intent | Wait for a declared observation or timer. Use a physically validated hold when the body must stay in place. |
