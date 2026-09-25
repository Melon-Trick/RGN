package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.coordination.ReservationExecution;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.trajectory.RoutePreferences;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import fr.vriege.beyondthestar.navigation.world.DomainRoutes;
import fr.vriege.beyondthestar.navigation.world.IncrementalConfig;
import fr.vriege.beyondthestar.navigation.world.IncrementalSetup;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.function.Consumer;

/** Callback-local configuration. The owning API validates and publishes after the callback returns. */
public final class NavigationAgentSetup {
    private DomainRoutes retainedRoutes;
    private IncrementalConfig incrementalConfig;
    private boolean flow;
    /** Attaches a shared native goal context.
     * @param value context
     * @return this setup */
    public NavigationAgentSetup incremental(DomainRoutes value) {
        retainedRoutes = Objects.requireNonNull(value);
        incrementalConfig = null;
        return this;
    }
    /** Configures private retained fine routing.
     * @param configure limits and strategy
     * @return this setup */
    public NavigationAgentSetup incremental(Consumer<IncrementalSetup> configure) {
        incrementalConfig = IncrementalConfig.configure(configure);
        retainedRoutes = null;
        flow = false;
        return this;
    }
    /** Configures full-field shared-goal repair.
     * @param configure limits and strategy
     * @return this setup */
    public NavigationAgentSetup flowField(Consumer<IncrementalSetup> configure) {
        incremental(configure);
        flow = true;
        return this;
    }

    void attachRouting(NavigationEngineAgent agent) {
        if (retainedRoutes != null) agent.incremental(retainedRoutes);
        else if (incrementalConfig != null) {
            if (flow) agent.flowField(incrementalConfig);
            else agent.incremental(incrementalConfig);
        }
    }

    private TrafficConfig traffic = TrafficConfig.defaults();

    TrafficConfig traffic() {
        return traffic;
    }
    /** Configure automatic traffic reconsideration.
     * @param config arbitration limits
     * @return this */
    public NavigationAgentSetup traffic(TrafficConfig config) {
        traffic = Objects.requireNonNull(config);
        return this;
    }
    /** Configure traffic reconsideration through a chain.
     * @param configure settings
     * @return this */
    public NavigationAgentSetup traffic(Consumer<TrafficSetup> configure) {
        return traffic(TrafficConfig.configure(configure));
    }

    private ReservationExecution reservationExecution;
    /** Attaches a reservation execution gate after native agent creation.
     * @param value complete binding
     * @return this configuration
     */
    public NavigationAgentSetup reservations(ReservationExecution value) {
        reservationExecution = Objects.requireNonNull(value);
        return this;
    }

    ReservationExecution reservationExecution() {
        return reservationExecution;
    }

    private List<Long> domains;
    private List<Long> actions;
    private float radius;
    private float height;
    private float maximumSpeed;
    private float maximumAcceleration;
    private float maximumDeceleration;
    private float maximumJerk;
    private float maximumTurnRateRadians;
    private boolean moveOnlyInFacingDirection;
    private MovementControllerConfig movement = MovementControllerConfig.defaults();

    private NavigationObservationConfig observation = NavigationObservationConfig.defaults();
    /** Observes the host without movement commands or action calls. Enables deviation replanning.
     * @return this configuration */
    public NavigationAgentSetup noLocomotion() {
        return noLocomotion(true);
    }
    /** Sets observation-only mode and its default deviation recovery.
     * @param value whether locomotion is disabled
     * @return this configuration */
    public NavigationAgentSetup noLocomotion(boolean value) {
        observation = new NavigationObservationConfig(
                value, value, observation.maximumDeviation(), observation.replanIntervalSeconds());
        return this;
    }
    /** Replaces the complete observation policy.
     * @param value validated policy
     * @return this configuration */
    public NavigationAgentSetup observation(NavigationObservationConfig value) {
        observation = Objects.requireNonNull(value);
        return this;
    }
    /** Configures deviation recovery.
     * @param distance maximum tolerated distance from the remaining path
     * @param intervalSeconds minimum observation interval before replanning
     * @return this configuration */
    public NavigationAgentSetup replanOnDeviation(float distance, float intervalSeconds) {
        observation = new NavigationObservationConfig(observation.noLocomotion(), true, distance, intervalSeconds);
        return this;
    }
    /** Enables or disables deviation recovery.
     * @param value enabled state
     * @return this configuration */
    public NavigationAgentSetup replanOnDeviation(boolean value) {
        observation = new NavigationObservationConfig(
                observation.noLocomotion(), value, observation.maximumDeviation(), observation.replanIntervalSeconds());
        return this;
    }

    NavigationObservationConfig observation() {
        return observation;
    }

    NavigationAgentSetup() {
        settings(AgentProfile.defaults());
    }

    /** Starts from a complete existing policy; subsequent setters override only selected fields.
     * @param value existing validated policy
     * @return this configuration
     */
    public NavigationAgentSetup settings(AgentProfile value) {
        Objects.requireNonNull(value, "value");
        domains = value.domains();
        actions = value.actions();
        radius = value.radius();
        height = value.height();
        maximumSpeed = value.maximumSpeed();
        maximumAcceleration = value.maximumAcceleration();
        maximumDeceleration = value.maximumDeceleration();
        maximumJerk = value.maximumJerk();
        maximumTurnRateRadians = value.maximumTurnRateRadians();
        moveOnlyInFacingDirection = value.moveOnlyInFacingDirection();
        return this;
    }

    /** Sets domains; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationAgentSetup domains(List<Long> value) {
        domains = List.copyOf(value);
        return this;
    }

    /** Allows volumetric flight alongside existing domains, without creating world data or
     * takeoff/landing links. Use {@link #domains(List)} to replace or revoke permissions.
     * @return this configuration
     */
    public NavigationAgentSetup flight() {
        if (!domains.contains(NavigationDomains.VOLUME)) {
            var permitted = new ArrayList<>(domains);
            permitted.add(NavigationDomains.VOLUME);
            domains = List.copyOf(permitted);
        }
        return this;
    }

    /** Sets actions; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationAgentSetup actions(List<Long> value) {
        actions = List.copyOf(value);
        return this;
    }

    /** Sets radius; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationAgentSetup radius(float value) {
        radius = value;
        return this;
    }

    /** Sets height; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationAgentSetup height(float value) {
        height = value;
        return this;
    }

    /** Sets maximumSpeed; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationAgentSetup speed(float value) {
        maximumSpeed = value;
        return this;
    }

    /** Sets maximumAcceleration; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationAgentSetup acceleration(float value) {
        maximumAcceleration = value;
        return this;
    }

    /** Sets maximumDeceleration; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationAgentSetup deceleration(float value) {
        maximumDeceleration = value;
        return this;
    }

    /** Sets maximumJerk; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationAgentSetup jerk(float value) {
        maximumJerk = value;
        return this;
    }

    /** Sets maximumTurnRateRadians; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationAgentSetup turnRate(float value) {
        maximumTurnRateRadians = value;
        return this;
    }

    /** Sets moveOnlyInFacingDirection; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationAgentSetup facingOnly(boolean value) {
        moveOnlyInFacingDirection = value;
        return this;
    }

    /** Sets the movement policy.
     * @param value complete policy
     * @return this configuration
     */
    public NavigationAgentSetup movement(MovementControllerConfig value) {
        movement = Objects.requireNonNull(value, "value");
        return this;
    }

    /** Sets all smoothing preferences.
     * @param value complete policy
     * @return this configuration
     */
    public NavigationAgentSetup smoothing(SmoothingConfig value) {
        movement = movement.withMotionPlan(movement.motionPlan().withSmoothing(value));
        return this;
    }
    /** Configures smoothing without a terminal build call.
     * @param configure synchronous configuration callback
     * @return this configuration
     */
    public NavigationAgentSetup smoothing(Consumer<SmoothingSetup> configure) {
        var setup = new SmoothingSetup(movement.motionPlan().smoothing());
        Objects.requireNonNull(configure, "configure").accept(setup);
        return smoothing(setup.snapshot());
    }
    /** Sets curve certification and sampling limits.
     * @param value fitting policy
     * @return this configuration
     */
    public NavigationAgentSetup trajectory(TrajectoryConfig value) {
        movement = movement.withMotionPlan(movement.motionPlan().withFitting(value));
        return this;
    }
    /** Sets soft route preferences.
     * @param value complete preferences
     * @return this configuration
     */
    public NavigationAgentSetup routing(RoutePreferences value) {
        movement = movement.withMotionPlan(movement.motionPlan().withRouting(value));
        return this;
    }
    /** Configures route preferences without a terminal build call.
     * @param configure synchronous callback
     * @return this configuration
     */
    public NavigationAgentSetup routing(Consumer<RoutePreferencesSetup> configure) {
        var setup = new RoutePreferencesSetup(movement.motionPlan().routing());
        Objects.requireNonNull(configure, "configure").accept(setup);
        return routing(setup.snapshot());
    }

    MovementControllerConfig movement() {
        return movement;
    }

    AgentProfile snapshot() {
        return new AgentProfile(
                domains,
                actions,
                radius,
                height,
                maximumSpeed,
                maximumAcceleration,
                maximumDeceleration,
                maximumJerk,
                maximumTurnRateRadians,
                moveOnlyInFacingDirection);
    }
}
