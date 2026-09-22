package fr.vriege.beyondthestar.navigation.coordination;
/** Scheduled coarse transition in the captured graph; portalIndex -1 denotes a wait.
 *
 * @param from source node
 * @param to destination node
 * @param portalIndex directed graph portal index
 *
 * @param beginSeconds departure
 * @param endSeconds arrival */
public record MapfStep(long from, long to, long portalIndex, double beginSeconds, double endSeconds) {}
