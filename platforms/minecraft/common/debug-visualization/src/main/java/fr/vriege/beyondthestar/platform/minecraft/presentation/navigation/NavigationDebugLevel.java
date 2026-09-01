package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

/** Controls how much HUD and world-space navigation evidence is rendered. */
public enum NavigationDebugLevel {
    NONE,
    LOW,
    MEDIUM,
    HIGH;

    public boolean includes(NavigationDebugLevel required) {
        return ordinal() >= required.ordinal();
    }
}
