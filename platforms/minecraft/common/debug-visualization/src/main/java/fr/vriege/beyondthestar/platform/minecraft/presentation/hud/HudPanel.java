package fr.vriege.beyondthestar.platform.minecraft.presentation.hud;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

/** Immutable panel model accepted by a platform-specific HUD renderer. */
public record HudPanel(String title, int accentColor, List<HudElement> elements) {
    public HudPanel {
        Objects.requireNonNull(title, "title");
        elements = List.copyOf(elements);
    }

    /** Starts a fluent panel description without coupling callers to Minecraft rendering APIs. */
    public static Builder builder(String title, int accentColor) {
        return new Builder(title, accentColor);
    }

    /** Mutable construction helper whose result is always an immutable panel. */
    public static final class Builder {
        private final String title;
        private final int accentColor;
        private final List<HudElement> elements = new ArrayList<>();

        private Builder(String title, int accentColor) {
            this.title = Objects.requireNonNull(title, "title");
            this.accentColor = accentColor;
        }

        public Builder text(String value, int color) {
            elements.add(new HudText(value, color));
            return this;
        }

        public Builder progress(double value, int color) {
            elements.add(new HudProgress(value, color));
            return this;
        }

        public HudPanel build() {
            return new HudPanel(title, accentColor, elements);
        }
    }
}
