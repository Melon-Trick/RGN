package fr.vriege.rgn.navigation.navigator;
/** Request identity and lifecycle.
 * @param state current lifecycle
 * @param request move identity, zero after reset */
public record NavigatorInfo(NavigationMoveState state, long request) {}
