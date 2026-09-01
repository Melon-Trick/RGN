package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;

public record NavigationCompletedEvent(long sequence) implements PlatformEvent {}
