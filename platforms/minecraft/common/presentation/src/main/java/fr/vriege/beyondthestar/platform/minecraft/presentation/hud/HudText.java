package fr.vriege.beyondthestar.platform.minecraft.presentation.hud;

import java.util.Objects;

/** One single-line, width-constrained HUD label. */
public record HudText(String value, int color) implements HudElement {
    public HudText {
        Objects.requireNonNull(value, "value");
    }
}
