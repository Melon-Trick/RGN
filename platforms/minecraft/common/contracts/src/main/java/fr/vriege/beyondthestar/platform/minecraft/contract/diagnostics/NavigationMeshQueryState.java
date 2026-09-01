package fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics;

/** Observable stage reached by the last native ground query. */
public enum NavigationMeshQueryState {
    NONE,
    START_PROJECTION_FAILED,
    GOAL_PROJECTION_FAILED,
    CORRIDOR_FAILED,
    CORRIDOR_PARTIAL,
    BUDGET_EXCEEDED,
    PATH_EXTRACTION_FAILED,
    SUCCESS
}
