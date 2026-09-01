package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;

public record NavigationStopEvent(long sequence) implements PlatformEvent {}
