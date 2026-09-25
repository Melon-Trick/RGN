package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.models.DrivenConfig;
import fr.vriege.beyondthestar.navigation.models.DrivenSetup;
import fr.vriege.beyondthestar.navigation.models.DrivenState;
import fr.vriege.beyondthestar.navigation.models.MotionModel;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import java.util.Objects;
import java.util.function.Consumer;

/** Coherent observed group member, optionally using a pure physical model.
 * @param agent owned Engine agent
 * @param observed controller state; derived from dynamics when supplied
 * @param model optional retained physical model
 * @param dynamics complete physical observation, required with model
 * @param config physical actuator/environment/parking settings, required with model */
public record NavigationReservationObservation(
        NavigationEngineAgent agent,
        MovementState observed,
        MotionModel model,
        DrivenState dynamics,
        DrivenConfig config) {
    /** Validates the model observation as one complete bundle. */
    public NavigationReservationObservation {
        Objects.requireNonNull(agent);
        if (model != null) {
            Objects.requireNonNull(dynamics);
            Objects.requireNonNull(config);
            observed = dynamics.movementState();
        } else if (dynamics != null || config != null) {
            throw new IllegalArgumentException("physical observation requires a model");
        }
        Objects.requireNonNull(observed);
    }
    /** Creates a kinematic observation.
     * @param agent owned agent
     * @param observed actual state */
    public NavigationReservationObservation(NavigationEngineAgent agent, MovementState observed) {
        this(agent, observed, null, null, null);
    }
    /** Creates a physical observation.
     * @param agent owned agent
     * @param model retained model
     * @param dynamics complete actual state
     * @param config physical settings */
    public NavigationReservationObservation(
            NavigationEngineAgent agent, MotionModel model, DrivenState dynamics, DrivenConfig config) {
        this(agent, null, Objects.requireNonNull(model), dynamics, config);
    }
    /** Creates a physical observation with fluent configuration.
     * @param agent owned agent
     * @param model retained model
     * @param dynamics complete actual state
     * @param configure physical settings */
    public NavigationReservationObservation(
            NavigationEngineAgent agent, MotionModel model, DrivenState dynamics, Consumer<DrivenSetup> configure) {
        this(agent, model, dynamics, DrivenConfig.configure(configure));
    }
}
