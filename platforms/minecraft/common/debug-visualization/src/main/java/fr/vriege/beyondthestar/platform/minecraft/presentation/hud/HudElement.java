package fr.vriege.beyondthestar.platform.minecraft.presentation.hud;

/** Immutable element accepted by the compact HUD layout engine. */
public sealed interface HudElement permits HudProgress, HudText {}
