package fr.vriege.beyondthestar.platform.minecraft.contract;

/** Result of projecting a ground-path query onto the generated navigation mesh. */
public enum NavigationProjectionOutcome {
    SUCCESS,
    START_REJECTED,
    GOAL_REJECTED,
    QUERY_FAILED
}
