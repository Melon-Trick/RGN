package fr.vriege.beyondthestar.platform.minecraft.fabric.render.hud;

/** Immutable element accepted by the compact HUD layout engine. */
public sealed interface HudElement permits HudProgress, HudText {}
