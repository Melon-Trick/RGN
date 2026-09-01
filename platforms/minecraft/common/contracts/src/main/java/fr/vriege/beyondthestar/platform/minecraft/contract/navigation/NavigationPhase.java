package fr.vriege.beyondthestar.platform.minecraft.contract.navigation;

public enum NavigationPhase {
    IDLE,
    CAPTURING_WORLD,
    BUILDING_NAVIGATION,
    FINDING_PATH,
    FOLLOWING_PATH,
    COMPLETED,
    CANCELLED,
    FAILED
}
