package fr.vriege.beyondthestar.navigation.coordination;

/** One synchronized observation of the reservation table.
 * @param revision current world/frame generation
 * @param seconds current simulation clock
 * @param agents reserved agents
 * @param points retained waypoints */
public record ReservationInfo(long revision, double seconds, long agents, long points) {}
