package fr.vriege.beyondthestar.platform.minecraft.fabric.render.hud;

import static org.junit.jupiter.api.Assertions.assertEquals;

import org.junit.jupiter.api.Test;

final class HudTextFitterTest {
    @Test
    void preservesLabelsThatFit() {
        assertEquals("ready", HudTextFitter.fit("ready", 5, String::length));
    }

    @Test
    void ellipsizesWithoutExceedingTheBudget() {
        assertEquals("nav…", HudTextFitter.fit("navigation", 4, String::length));
    }

    @Test
    void neverSplitsUnicodeCodePoints() {
        assertEquals("🚀…", HudTextFitter.fit("🚀route", 2, value -> value.codePointCount(0, value.length())));
    }
}
