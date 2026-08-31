package fr.vriege.beyondthestar.platform.minecraft.fabric.render.hud;

/** Visual metrics and colors shared by every BeyondTheStars HUD panel. */
public record HudTheme(
        int backgroundColor,
        int contentColor,
        int mutedColor,
        int trackColor,
        int padding,
        int rowHeight,
        int progressHeight,
        int accentWidth,
        boolean textShadow) {
    public HudTheme {
        if (padding < 0 || rowHeight <= 0 || progressHeight <= 0 || accentWidth <= 0) {
            throw new IllegalArgumentException("HUD dimensions must be positive");
        }
    }

    /** Returns the dark, high-contrast theme used by navigation diagnostics. */
    public static HudTheme navigation() {
        return new HudTheme(0xE6121C28, 0xFFF4F7FA, 0xFF8FA3B0, 0xFF293946, 10, 14, 3, 3, false);
    }
}
